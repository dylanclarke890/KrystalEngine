#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Graphics/Filters/FilterPrimitive.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxExtents.hpp"

namespace krys::web::css::computed
{
  struct Filter;
}

namespace krys::web
{
  class GraphicsContext;
  class RenderElement;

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

  /// @brief How far @p renderer's @p filter draws past a box of @p targetBoundingBox: each function's
  /// outsets added up.
  KRYS_NODISCARD IntOutsets FilterOutsets(RenderElement &renderer, const css::computed::Filter &filter,
                                          const RectF &targetBoundingBox) noexcept;

  /// @brief Whether @p renderer's @p filter leaves what it filters as it is, so needn't be applied.
  KRYS_NODISCARD bool IsIdentityFilter(RenderElement &renderer, const css::computed::Filter &filter) noexcept;
}
