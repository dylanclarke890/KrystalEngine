#pragma once

#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutGeometryForward.hpp"
#include "Krystal.Web/Layout/Fragments/BoxFragment.hpp"

namespace krys::web::layout
{
  class Box;
  class BoxTree;

  /// @brief Lays out @p tree in a viewport of @p viewportSize, producing its fragment tree: the initial
  /// containing block's fragment, the viewport less its scrollbars.
  /// @note Block, inline and table layout, in `horizontal-tb`. Sticky boxes are where they'd be in flow:
  /// ApplyStickyPositions moves them for how far things are scrolled.
  /// @see https://www.w3.org/TR/CSS2/visudet.html
  KRYS_NODISCARD BoxFragment LayoutBoxTree(const BoxTree &tree, LayoutSize viewportSize) noexcept;

  /// @brief Moves the sticky boxes under @p root, a laid out initial containing block's fragment, and what's
  /// in them, to keep them in their scrollports, with each scroll container, and the viewport (the initial
  /// containing block), scrolled by @p scrollOffset.
  /// @see https://drafts.csswg.org/css-position-3/#stickypos-insets
  void ApplyStickyPositions(BoxFragment &root,
                            const Func<LayoutSize(const Box &)> &scrollOffset = {}) noexcept;

  /// @brief How far `position: relative` moves @p box from where it's laid out, in a containing block
  /// @p containingBlockWidth wide and @p containingBlockHeight high if that's definite.
  /// @see https://drafts.csswg.org/css-position-3/#relpos-insets
  KRYS_NODISCARD LayoutSize BoxRelativePositionOffset(const Box &box, LayoutUnit containingBlockWidth,
                                                      Maybe<LayoutUnit> containingBlockHeight) noexcept;
}
