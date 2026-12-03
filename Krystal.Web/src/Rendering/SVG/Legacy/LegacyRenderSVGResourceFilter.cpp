#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceFilter.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContextSwitcher.hpp"
#include "Krystal.Web/Graphics/Filters/ResolvedFilter.hpp"
#include "Krystal.Web/Rendering/SVG/SVGRenderingContext.hpp"
#include "Krystal.Web/Svg/Elements/SVGFilterElement.hpp"
#include "Krystal.Web/Svg/Graphics/Filters/SVGFilterPrimitives.hpp"
#include "Krystal.Web/Svg/SVGLengthContext.hpp"

namespace krys::web
{
  /// @brief A client's filter and source image, kept between paints.
  struct LegacyRenderSVGResourceFilter::ClientFilter
  {
    UniquePtr<GraphicsContextSwitcher> Switcher;
    /// @brief The part of the client the source image holds.
    RectF SourceRect;
    /// @brief The context the result is drawn into, while the client is being drawn.
    GraphicsContext *DestinationContext {nullptr};
    /// @brief Whether the client is being drawn, from applying the filter to drawing its result.
    bool IsDrawing {false};
    /// @brief How many times the filter is being applied to the client within its own drawing, as when an
    /// `feImage` shows it; these draw nothing.
    uint32 NestedApplications {0};
    /// @brief Whether the source image holds the client, so later paints only draw the result.
    bool HasSource {false};
    /// @brief Whether the client was dropped while it was being drawn, to be removed once its drawing ends.
    bool IsDiscarded {false};
  };

  LegacyRenderSVGResourceFilter::LegacyRenderSVGResourceFilter(SVGFilterElement &element,
                                                               RenderStyle &&style) noexcept
      : LegacyRenderSVGResourceContainer(Type::LegacySVGResourceFilter, element, krys::move(style))
  {
  }

  LegacyRenderSVGResourceFilter::~LegacyRenderSVGResourceFilter() noexcept = default;

  SVGFilterElement &LegacyRenderSVGResourceFilter::FilterElement() const noexcept
  {
    return Downcast<SVGFilterElement>(LegacyRenderSVGResourceContainer::GetElement());
  }

  SVGUnitTypes::SVGUnitType LegacyRenderSVGResourceFilter::FilterUnits() const noexcept
  {
    return FilterElement().FilterUnits();
  }

  SVGUnitTypes::SVGUnitType LegacyRenderSVGResourceFilter::PrimitiveUnits() const noexcept
  {
    return FilterElement().PrimitiveUnits();
  }

  bool LegacyRenderSVGResourceFilter::IsIdentity() const noexcept
  {
    return IsIdentityFilter(FilterElement());
  }

  auto LegacyRenderSVGResourceFilter::ApplyResource(
    RenderElement &client, const RenderStyle &, GraphicsContext *&context,
    KRYS_MAYBE_UNUSED EnumSet<RenderSVGResourceMode> mode) noexcept -> EnumSet<ApplyResult>
  {
    krys_debug_assert(context && mode.empty());

    ClientFilter *clientFilter;
    if (auto it = _clients.find(&client); it != _clients.end())
    {
      clientFilter = it->second.get();
      if (clientFilter->IsDrawing)
      {
        // Applied within the client's own drawing: drawing it again would never end.
        ++clientFilter->NestedApplications;
        return {};
      }
      clientFilter->IsDrawing = true;
    }
    else
    {
      // The entry comes first, so that building the filter (which draws what an feImage shows) finds the
      // client being drawn.
      auto created = CreateUnique<ClientFilter>();
      clientFilter = created.get();
      clientFilter->IsDrawing = true;
      _clients.insert_or_assign(&client, krys::move(created));
      if (!BuildClientFilter(*clientFilter, client, *context))
      {
        _clients.erase(&client);
        return {};
      }
    }

    clientFilter->DestinationContext = context;
    // A kept source is drawn as it is; an empty one has nothing to draw, though its result (a flood, say) is
    // still drawn.
    if (clientFilter->HasSource || clientFilter->SourceRect.IsEmpty())
    {
      return {};
    }
    clientFilter->Switcher->BeginDrawSourceImage(*context);
    context = clientFilter->Switcher->DrawingContext(*context);
    return {ApplyResult::ResourceApplied};
  }

  bool LegacyRenderSVGResourceFilter::BuildClientFilter(ClientFilter &clientFilter, RenderElement &client,
                                                        GraphicsContext &context) const noexcept
  {
    auto &filterElement = FilterElement();
    const auto *contextElement = DynamicDowncast<SVGElement>(client.GetElement());
    const auto referenceBox = client.ObjectBoundingBox();
    const auto filterRegion = SVGLengthContext::ResolveRectangle(contextElement, filterElement,
                                                                 filterElement.FilterUnits(), referenceBox);
    if (filterRegion.IsEmpty())
    {
      return false;
    }

    // The source is drawn at the scale it's shown at, without shear, so feTile's tiles aren't sheared.
    const auto toRoot = SVGRenderingContext::CalculateTransformationToOutermostCoordinateSystem(client);
    if (!toRoot.IsInvertible())
    {
      return false;
    }
    const SizeF scale(static_cast<float>(toRoot.XScale()), static_cast<float>(toRoot.YScale()));

    auto graph = BuildFilterPrimitiveGraph(contextElement, filterElement, referenceBox, context);
    if (!graph)
    {
      return false;
    }

    clientFilter.SourceRect = Intersection(client.StrokeBoundingBox(), filterRegion);
    clientFilter.Switcher = GraphicsContextSwitcher::Create(
      context, clientFilter.SourceRect,
      FilterChain {.Steps = {krys::move(*graph)},
                   .Geometry = ClampedFilterGeometry(
                     {.ReferenceBox = referenceBox, .FilterRegion = filterRegion, .Scale = scale})});
    return static_cast<bool>(clientFilter.Switcher);
  }

  void LegacyRenderSVGResourceFilter::PostApplyResource(RenderElement &client, GraphicsContext *&context,
                                                        KRYS_MAYBE_UNUSED EnumSet<RenderSVGResourceMode> mode,
                                                        const Path *, const RenderElement *) noexcept
  {
    krys_debug_assert(context && mode.empty());

    auto it = _clients.find(&client);
    if (it == _clients.end())
    {
      return;
    }
    auto &clientFilter = *it->second;
    if (clientFilter.NestedApplications)
    {
      --clientFilter.NestedApplications;
      return;
    }
    if (!clientFilter.IsDrawing)
    {
      return;
    }

    context = clientFilter.DestinationContext;
    clientFilter.DestinationContext = nullptr;
    clientFilter.IsDrawing = false;
    clientFilter.HasSource = clientFilter.Switcher->HasSourceImage();
    clientFilter.Switcher->EndDrawSourceImage(*context);
    if (clientFilter.IsDiscarded)
    {
      _clients.erase(it);
    }
  }

  RectF LegacyRenderSVGResourceFilter::ResourceBoundingBox(const RenderObject &object,
                                                           RepaintRectCalculation) noexcept
  {
    // A renderer's lengths resolve against its element; anything else's against the filter's.
    auto &filterElement = FilterElement();
    const SVGElement *contextElement = &filterElement;
    if (const auto *renderer = DynamicDowncast<RenderElement>(object))
    {
      contextElement = DynamicDowncast<SVGElement>(renderer->GetElement());
    }
    return SVGLengthContext::ResolveRectangle(contextElement, filterElement, filterElement.FilterUnits(),
                                              object.ObjectBoundingBox());
  }

  RectF LegacyRenderSVGResourceFilter::DrawingRegion(RenderObject &client) const noexcept
  {
    auto it = _clients.find(&client);
    return it != _clients.end() ? it->second->SourceRect : RectF();
  }

  void LegacyRenderSVGResourceFilter::DiscardClient(
    HashMap<const RenderObject *, UniquePtr<ClientFilter>>::iterator client) noexcept
  {
    if (client->second->IsDrawing)
    {
      client->second->IsDiscarded = true;
      return;
    }
    _clients.erase(client);
  }

  void LegacyRenderSVGResourceFilter::RemoveAllClientsFromCache() noexcept
  {
    // Clients being drawn stay until their drawing ends.
    std::erase_if(_clients,
                  [](auto &entry)
                  {
                    entry.second->IsDiscarded = true;
                    return !entry.second->IsDrawing;
                  });
  }

  void LegacyRenderSVGResourceFilter::RemoveClientFromCache(RenderElement &client) noexcept
  {
    if (auto it = _clients.find(&client); it != _clients.end())
    {
      DiscardClient(it);
    }
  }

  void LegacyRenderSVGResourceFilter::MarkFilterForRebuild() noexcept
  {
    RemoveAllClientsFromCacheAndMarkForInvalidation();
  }
}
