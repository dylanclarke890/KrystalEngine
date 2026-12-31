#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Positioned/RelativePosition.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"

namespace krys::web::layout
{
  class BoxTree;

  /// @brief How far the content of a box is scrolled.
  using BoxScrollOffset = Func<LayoutSize(const Box &)>;

  /// @brief Whether @p box is positioned by its default anchor, which it follows as that's scrolled.
  /// @see https://drafts.csswg.org/css-anchor-position-1/#scroll
  KRYS_NODISCARD bool FollowsItsAnchor(const Box &box) noexcept;

  /// @brief Whether scrolling moves @p box from where it's laid out: it's sticky, or follows its anchor.
  KRYS_NODISCARD bool IsMovedByScrolling(const Box &box) noexcept;

  /// @brief How far the scroll containers between @p anchor and the containing block of @p anchored scroll
  /// @p anchor, and the viewport too if only @p anchored is fixed to it.
  KRYS_NODISCARD LayoutSize ScrollBetweenAnchorAnd(const Box &anchored, const Box &anchor,
                                                   const BoxScrollOffset &scrollOffset) noexcept;

  /// @brief Adds how far the boxes under @p root that follow their anchors are moved to @p offsets, which has
  /// how far the sticky ones are.
  /// @see https://drafts.csswg.org/css-anchor-position-1/#default-scroll-shift
  void AddAnchoredOffsets(const BoxTree &tree, const BoxFragment &root, const BoxScrollOffset &scrollOffset,
                          StickyOffsets &offsets) noexcept;

  /// @brief Moves the boxes under @p root that follow their anchors, once its sticky ones have been.
  void ApplyAnchoredOffsets(const BoxTree &tree, BoxFragment &root,
                            const BoxScrollOffset &scrollOffset) noexcept;
}
