#include "Krystal.Web/Painting/Effects/FilterPainter.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGFragment.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGResource.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContextSwitcher.hpp"
#include "Krystal.Web/Graphics/Filters/FilterFunctions.hpp"
#include "Krystal.Web/Graphics/Filters/ResolvedFilter.hpp"
#include "Krystal.Web/Graphics/ImageBuffers/ImageBuffer.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/Graphics/Images/NativeImage.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include "Krystal.Web/Painting/SVG/SVGInkBounds.hpp"
#include "Krystal.Web/Painting/SVG/SVGPainter.hpp"
#include "Krystal.Web/SVG/Graphics/SVGImage.hpp"

namespace krys::web::painting
{
  namespace
  {
    /// @brief Gives @p primitive, of @p graph, what @p image draws: its image, or its element drawn as a
    /// `<use>` of it would be. The filter is drawn at @p scale, and only in @p drawn.
    /// @see https://drafts.csswg.org/filter-effects-1/#feImageElement
    void AddFilterImage(FilterPrimitiveGraph &graph, const layout::SVGFilterImage &image,
                        const GraphicsContext &context, SizeF scale, const RectF &drawn,
                        const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
    {
      auto &primitive = graph.Primitives[image.Primitive];
      auto &value = std::get<FilterPrimitive::Image>(primitive.Value);
      auto *svgImage = DynamicDowncast<SVGImage>(image.Image.get());
      if (image.Image && !svgImage)
      {
        if (auto nativeImage = image.Image->CurrentPreTransformedNativeImage())
        {
          value.Source = SourceImage {Ref<NativeImage>(nativeImage)};
          value.SourceRect = {{}, image.Image->Size()};
        }
        return;
      }
      if (!svgImage && !image.Element)
      {
        return;
      }
      auto subregion =
        primitive.Subregion ? primitive.Subregion->AppliedTo(graph.FilterRegion) : graph.FilterRegion;
      auto bounds = svgImage ? Intersection(subregion, drawn)
                             : SVGInkBoundsInParent(*image.Element, scope, deviceScaleFactor);
      // It's put in the filter by whole pixels.
      bounds.Scale(scale);
      bounds = RectF(EnclosingRectI(bounds));
      bounds.Scale(1 / scale.Width(), 1 / scale.Height());
      auto buffer = context.CreateScaledImageBuffer(bounds, scale);
      if (!buffer)
      {
        return;
      }
      if (svgImage)
      {
        PaintSVGPlacedImage(buffer->Context(),
                            layout::PlaceSVGImage(ShareRef(*image.Image),
                                                  svgImage->ViewBoxFor(image.Url).Size(), subregion,
                                                  value.PreserveAspectRatio, image.Url),
                            subregion);
        // A buffer is placed from the subregion's corner.
        bounds.Move(-subregion.X(), -subregion.Y());
      }
      else
      {
        PaintSVGFragment(buffer->Context(), *image.Element, scope.WithoutPaintContext(), deviceScaleFactor);
      }
      value.Source = SourceImage {Ref<ImageBuffer>(buffer)};
      value.SourceRect = bounds;
    }

    /// @brief The primitives of @p filter, as they apply to @p box, but for what its images draw.
    KRYS_NODISCARD FilterPrimitiveGraph FilterGraphFor(const layout::SVGFilter &filter,
                                                       const layout::FilteredBox &box) noexcept
    {
      auto graph = *filter.Graph;
      graph.FilterRegion = filter.Region.In(box.BoundingBox, box.Viewport);
      for (const auto &[primitive, rect, given] : filter.Subregions)
      {
        graph.Primitives[primitive].Subregion =
          FilterEffectGeometry(rect.In(box.BoundingBox, box.Viewport), given);
      }
      return graph;
    }
  }

  void PaintFiltered(GraphicsContext &context, const layout::FilteredBox &box, const RectF &bounds,
                     const FragmentPaintScope &scope, float deviceScaleFactor,
                     const Func<void(GraphicsContext &)> &paint) noexcept
  {
    const auto &style = *box.Style;
    auto chain = FilterChain {};
    List<const layout::SVGFilter *> filters;
    auto reference = size_t {0};
    for (const auto &value : style.Filter())
    {
      if (value.Reference())
      {
        const auto &fragment = *box.Effects->Filters[reference++];
        if (HasSVGEffectIn(fragment, box.BoundingBox))
        {
          const auto &filter = std::get<layout::SVGFilter>(fragment.Resource->Value);
          chain.Steps.push_back(FilterGraphFor(filter, box));
          filters.push_back(&filter);
        }
        continue;
      }
      chain.CopiesSource |= chain.Steps.empty();
      const auto *shadow = value.DropShadow();
      auto function = shadow ? shadow->Resolved(style.Color()) : *value.Function();
      chain.Steps.push_back(
        FilterPrimitive {.Value = ToFilterPrimitive(css::ZoomedFilterFunction(function, box.Zoom))});
      filters.push_back(nullptr);
    }
    // Only what shows is drawn, and what that's made from.
    auto &geometry = chain.Geometry;
    (void)FilteredBounds(box, bounds, &geometry.FilterRegion);
    geometry.ReferenceBox = box.BoundingBox;
    geometry.Scale = context.ScaleFactor();
    geometry.VisibleRect = RectF(context.ClipBounds());
    auto drawn = DrawnRect(chain);
    geometry.FilterRegion.Intersect(drawn);
    geometry = ClampedFilterGeometry(geometry);
    auto source = Intersection(bounds, geometry.FilterRegion);
    for (size_t index = 0; index < filters.size(); ++index)
    {
      if (!filters[index])
      {
        continue;
      }
      auto &graph = std::get<FilterPrimitiveGraph>(chain.Steps[index]);
      if (!index)
      {
        source.Intersect(graph.FilterRegion);
      }
      for (const auto &image : filters[index]->Images)
      {
        AddFilterImage(graph, image, context, geometry.Scale, geometry.FilterRegion, scope,
                       deviceScaleFactor);
      }
    }
    auto switcher = GraphicsContextSwitcher::Create(context, source, krys::move(chain));
    switcher->BeginDrawSourceImage(context);
    if (!source.IsEmpty())
    {
      paint(*switcher->DrawingContext(context));
    }
    switcher->EndDrawSourceImage(context);
  }
}
