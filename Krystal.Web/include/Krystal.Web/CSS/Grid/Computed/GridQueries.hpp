#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridAutoFlow.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::computed
{
  /// @brief The direction `grid-auto-flow` computes to: `normal` becomes `row` or `column` on a container,
  /// the one that the tracks of a grid lanes container call for.
  /// @see https://drafts.csswg.org/css-grid-3/#valdef-grid-auto-flow-normal
  KRYS_NODISCARD GridAutoFlow::Direction GridAutoFlowDirection(const ComputedStyle &style) noexcept;
}
