#include "Krystal.Web/Rendering/Painting/CSSFilterChain.hpp"
#include "Krystal.Colour/ColourMatrix.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/Rendering/ReferencedSVGResources.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFilterElement.hpp"
#include "Krystal.Web/SVG/Graphics/Filters/SVGFilterPrimitives.hpp"
#include <algorithm>

namespace krys::web
{
  namespace
  {
    /// @brief A matrix as `feColorMatrix`'s values: four rows of five.
    template <size_t ColumnCount, size_t RowCount>
    KRYS_NODISCARD FilterPrimitive::ColourMatrix
      ColourMatrixPrimitive(const ColourMatrix<ColumnCount, RowCount> &matrix) noexcept
    {
      if constexpr (ColumnCount == 3 && RowCount == 3)
      {
        // Alpha kept.
        return {ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX,
                {matrix.at(0, 0),
                 matrix.at(0, 1),
                 matrix.at(0, 2),
                 0,
                 0,
                 matrix.at(1, 0),
                 matrix.at(1, 1),
                 matrix.at(1, 2),
                 0,
                 0,
                 matrix.at(2, 0),
                 matrix.at(2, 1),
                 matrix.at(2, 2),
                 0,
                 0,
                 0,
                 0,
                 0,
                 1,
                 0}};
      }
      else
      {
        const auto &data = ColourMatrix<5, 4>(matrix).data();
        return {ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX, List<float>(data.begin(), data.end())};
      }
    }

    /// @brief The primitive a CSS filter function is.
    /// @see https://drafts.csswg.org/filter-effects-1/#ShorthandEquivalents
    KRYS_NODISCARD FilterPrimitive::Effect FunctionPrimitive(const krys::FilterFunction &function) noexcept
    {
      using Kind = krys::FilterFunction::Kind;
      const auto amount = static_cast<float>(function.Amount);
      switch (function.Type)
      {
        case Kind::Blur:       return FilterPrimitive::GaussianBlur {{amount, amount}, EdgeModeType::None};
        case Kind::Brightness: return ColourMatrixPrimitive(BrightnessColourMatrix(amount));
        case Kind::Contrast:   return ColourMatrixPrimitive(ContrastColourMatrix(amount));
        case Kind::Grayscale:  return ColourMatrixPrimitive(GrayscaleColourMatrix(amount));
        case Kind::Sepia:      return ColourMatrixPrimitive(SepiaColourMatrix(amount));
        case Kind::Invert:     return ColourMatrixPrimitive(InvertColourMatrix(amount));
        case Kind::Opacity:    return ColourMatrixPrimitive(OpacityColourMatrix(amount));
        case Kind::HueRotate:
          return FilterPrimitive::ColourMatrix {ColorMatrixType::FECOLORMATRIX_TYPE_HUEROTATE, {amount}};
        case Kind::Saturate:
          return FilterPrimitive::ColourMatrix {ColorMatrixType::FECOLORMATRIX_TYPE_SATURATE, {amount}};
        case Kind::DropShadow:
        {
          const auto deviation = static_cast<float>(function.ShadowStandardDeviation());
          return FilterPrimitive::DropShadow {
            {deviation, deviation},
            {static_cast<float>(function.Offset.X()), static_cast<float>(function.Offset.Y())},
            function.ShadowColour,
            1};
        }
      }
      krys_unreachable();
    }
  }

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
          FilterPrimitive {.Value = FunctionPrimitive(css::ZoomedFilterFunction(*function, zoom))});
      }
      else if (const auto *shadow = value.DropShadow())
      {
        chain.Steps.push_back(FilterPrimitive {
          .Value = FunctionPrimitive(css::ZoomedFilterFunction(
            krys::FilterFunction::DropShadow(shadow->Location, shadow->StdDeviation,
                                             style.ColorResolvingCurrentColor(shadow->Colour)),
            zoom))});
      }
      else if (const auto *reference = value.Reference())
      {
        // A missing or invalid filter is skipped.
        auto filterElement = ReferencedSVGResources::ReferencedFilterElement(treeScope, *reference);
        if (!filterElement)
        {
          continue;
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
