#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Graphics/Filters/FilterPrimitive.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxExtents.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::computed
{
  struct Filter;
}

namespace krys::web
{
  class DocumentOrShadowRoot;
  class GraphicsContext;
  class RenderElement;
  class SVGElement;

  /// @brief @p renderer's @p filter (its `filter` or `backdrop-filter`) applied over @p geometry, each
  /// function as its primitive and each reference as its SVG filter; none when no function applies.
  /// @param destinationContext What an SVG filter's `feImage` draws an element it references for.
  KRYS_NODISCARD Maybe<FilterChain> BuildFilterChain(RenderElement &renderer,
                                                     const css::computed::Filter &filter,
                                                     const FilterGeometry &geometry,
                                                     const GraphicsContext &destinationContext) noexcept;

  /// @brief How far @p renderer's @p filter draws past a box of @p targetBoundingBox: each function's
  /// outsets added up.
  KRYS_NODISCARD IntOutsets FilterOutsets(RenderElement &renderer, const css::computed::Filter &filter,
                                          const RectF &targetBoundingBox) noexcept;

  /// @brief Whether @p renderer's @p filter leaves what it filters as it is, so needn't be applied.
  KRYS_NODISCARD bool IsIdentityFilter(RenderElement &renderer, const css::computed::Filter &filter) noexcept;

  /// @brief @p filter of a box with @p style, without a renderer: its references found in @p treeScope, an
  /// SVG filter's `feImage` drawing for @p contextElement if it's an SVG element.
  KRYS_NODISCARD Maybe<FilterChain>
    BuildFilterChain(const css::ComputedStyle &style, DocumentOrShadowRoot &treeScope,
                     const SVGElement *contextElement, const css::computed::Filter &filter,
                     const FilterGeometry &geometry, const GraphicsContext &destinationContext) noexcept;

  KRYS_NODISCARD IntOutsets FilterOutsets(const css::ComputedStyle &style, DocumentOrShadowRoot &treeScope,
                                          const css::computed::Filter &filter,
                                          const RectF &targetBoundingBox) noexcept;

  KRYS_NODISCARD bool IsIdentityFilter(DocumentOrShadowRoot &treeScope,
                                       const css::computed::Filter &filter) noexcept;
}
