#include "Krystal.Web/Rendering/Painting/CSSFilterChain.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/Graphics/Filters/FilterFunctions.hpp"
#include "Krystal.Web/Rendering/ReferencedSVGResources.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFilterElement.hpp"
#include "Krystal.Web/SVG/Graphics/Filters/SVGFilterPrimitives.hpp"
#include <algorithm>

namespace krys::web
{
  Maybe<FilterChain> BuildFilterChain(RenderElement &renderer, const css::computed::Filter &filter,
                                      const FilterGeometry &geometry,
                                      const GraphicsContext &destinationContext) noexcept
  {
    return BuildFilterChain(renderer.Style(), renderer.TreeScopeForSVGReferences(),
                            DynamicDowncast<SVGElement>(renderer.GetElement()), filter, geometry,
                            destinationContext);
  }

  IntOutsets FilterOutsets(RenderElement &renderer, const css::computed::Filter &filter,
                           const RectF &targetBoundingBox) noexcept
  {
    return FilterOutsets(renderer.Style(), renderer.TreeScopeForSVGReferences(), filter, targetBoundingBox);
  }

  bool IsIdentityFilter(RenderElement &renderer, const css::computed::Filter &filter) noexcept
  {
    return IsIdentityFilter(renderer.TreeScopeForSVGReferences(), filter);
  }

  Maybe<FilterChain> BuildFilterChain(const css::ComputedStyle &style, DocumentOrShadowRoot &treeScope,
                                      const SVGElement *contextElement, const css::computed::Filter &filter,
                                      const FilterGeometry &geometry,
                                      const GraphicsContext &destinationContext) noexcept
  {
    FilterChain chain {.Geometry = geometry, .CopiesSource = true};
    auto zoom = style.UsedZoomForLength().Value;
    for (const auto &value : filter)
    {
      if (const auto *function = value.Function())
      {
        chain.Steps.push_back(
          FilterPrimitive {.Value = ToFilterPrimitive(css::ZoomedFilterFunction(*function, zoom))});
      }
      else if (const auto *shadow = value.DropShadow())
      {
        chain.Steps.push_back(FilterPrimitive {
          .Value = ToFilterPrimitive(css::ZoomedFilterFunction(
            krys::FilterFunction::DropShadow(shadow->Location, shadow->StdDeviation,
                                             style.ColorResolvingCurrentColor(shadow->Colour)),
            zoom))});
      }
      else if (const auto *reference = value.Reference())
      {
        // A missing filter has the whole chain ignored.
        // @see https://drafts.csswg.org/filter-effects-1/#typedef-filter-url
        auto filterElement = ReferencedSVGResources::ReferencedFilterElement(treeScope, *reference);
        if (!filterElement)
        {
          return null;
        }
        auto graph = BuildFilterPrimitiveGraph(contextElement, *filterElement, geometry.ReferenceBox,
                                               destinationContext);
        if (graph && !graph->FilterRegion.IsEmpty())
        {
          chain.Steps.push_back(krys::move(*graph));
        }
      }
    }
    if (chain.Steps.empty())
    {
      return null;
    }
    return chain;
  }

  IntOutsets FilterOutsets(const css::ComputedStyle &style, DocumentOrShadowRoot &treeScope,
                           const css::computed::Filter &filter, const RectF &targetBoundingBox) noexcept
  {
    IntOutsets outsets;
    for (const auto &value : filter)
    {
      if (const auto *reference = value.Reference())
      {
        if (auto filterElement = ReferencedSVGResources::ReferencedFilterElement(treeScope, *reference))
        {
          outsets += FilterOutsets(*filterElement, targetBoundingBox);
        }
        continue;
      }
      outsets += value.Outsets(style.UsedZoomForLength().Value);
    }
    return outsets;
  }

  bool IsIdentityFilter(DocumentOrShadowRoot &treeScope, const css::computed::Filter &filter) noexcept
  {
    if (filter.HasFilterThatShouldBeRestrictedBySecurityOrigin())
    {
      return false;
    }
    return std::ranges::all_of(filter,
                               [&](const css::computed::FilterValue &value)
                               {
                                 const auto *reference = value.Reference();
                                 if (!reference)
                                 {
                                   return value.IsIdentity();
                                 }
                                 auto filterElement =
                                   ReferencedSVGResources::ReferencedFilterElement(treeScope, *reference);
                                 return filterElement && IsIdentityFilter(*filterElement);
                               });
  }
}
