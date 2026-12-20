#pragma once

#include "Krystal.Web/Graphics/Geometry/LayoutGeometryForward.hpp"
#include "Krystal.Web/Layout/Fragments/BoxFragment.hpp"

namespace krys::web::layout
{
  class BoxTree;

  /// @brief Lays out @p tree in a viewport of @p viewportSize, producing its fragment tree: the initial
  /// containing block's fragment, the viewport's size.
  /// @note Block layout only, in `horizontal-tb` and left to right: block boxes stack in normal flow, sized
  /// by CSS 2's rules for block-level, non-replaced elements in normal flow, and their
  /// margins collapse.
  /// @see https://www.w3.org/TR/CSS2/visudet.html#blockwidth
  /// @see https://www.w3.org/TR/CSS2/visudet.html#normal-block
  /// @see https://www.w3.org/TR/CSS2/box.html#collapsing-margins
  KRYS_NODISCARD BoxFragment LayoutBoxTree(const BoxTree &tree, LayoutSize viewportSize) noexcept;
}
