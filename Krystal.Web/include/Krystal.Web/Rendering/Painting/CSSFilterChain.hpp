#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Graphics/Filters/FilterPrimitive.hpp"

namespace krys::web::style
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
  KRYS_NODISCARD Maybe<FilterChain> BuildFilterChain(RenderElement &renderer, const style::Filter &filter,
                                                     const FilterGeometry &geometry,
                                                     const GraphicsContext &destinationContext) noexcept;
}
