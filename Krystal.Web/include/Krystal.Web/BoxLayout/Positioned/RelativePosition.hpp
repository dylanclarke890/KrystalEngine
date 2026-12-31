#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Used/PositionArea.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRange.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"

namespace krys::web::layout
{
  /// @brief The used value of an inset property, in a containing block @p basis wide or high if that's
  /// definite, or nothing if it's auto or a percentage of an indefinite size.
  template <typename TInset>
  KRYS_NODISCARD Maybe<LayoutUnit> BlockLayoutInset(const TInset &inset, Maybe<LayoutUnit> basis,
                                                    const css::ComputedStyle &style) noexcept
  {
    auto lengthPercentage = inset.TryLengthPercentage();
    if (!lengthPercentage || (lengthPercentage->IsPercentOrCalculated() && !basis))
    {
      return {};
    }
    return css::ToUsed<LayoutUnit>(*lengthPercentage, basis.value_or(0_lu), style.UsedZoomForLength());
  }

  /// @brief How far `position: relative` moves a box from where it's laid out, in a containing block
  /// @p containingBlockWidth wide and @p containingBlockHeight high if that's definite: by left, or else
  /// by right the other way; and by top, or else by bottom, where a percentage of an indefinite height
  /// doesn't apply. An inline box's pieces on a first line go by its first-line style.
  /// @see https://drafts.csswg.org/css-position-3/#relpos-insets
  KRYS_NODISCARD LayoutSize RelativePositionOffset(const Box &box, LayoutUnit containingBlockWidth,
                                                   Maybe<LayoutUnit> containingBlockHeight,
                                                   bool isOnFirstLine = false) noexcept;

  /// @brief The box whose fragment the containing block of @p box, which is out of flow, is in: its
  /// containing block, or if that's an inline box, the block container holding its lines.
  KRYS_NODISCARD const Box &ContainingFragmentBoxOf(const Box &box) noexcept;

  /// @brief Where the track of a `position-area` puts a box along one axis of @p range, its containing block,
  /// with its anchor at @p anchor.
  /// @see https://drafts.csswg.org/css-anchor-position-1/#resolving-spans
  KRYS_NODISCARD LayoutRange PositionAreaRange(LayoutRange range, LayoutRange anchor,
                                               css::computed::PositionAreaTrack track) noexcept;

  /// @brief The track of @p area along @p axis, from the left or the top.
  KRYS_NODISCARD css::computed::PositionAreaTrack
    PhysicalPositionAreaTrack(const css::used::PositionArea &area, BoxAxis axis,
                              WritingMode containingWritingMode) noexcept;

  /// @brief A fragment on the way down to a sticky box, with its border box in the view.
  struct StickyAncestor
  {
    const BoxFragment *Fragment;
    LayoutRect BorderBox;

    /// @brief How far its content is scrolled, if it's a scroll container or the viewport.
    LayoutSize Scrolled;
  };

  using StickyAncestors = SmallList<StickyAncestor, 16>;

  /// @brief Whether @p box is a scroll container, whose scrollport sticky boxes in it stick to: the root
  /// element's overflow, and the body's if it's propagated, apply to the viewport instead.
  /// @see https://drafts.csswg.org/css-overflow-3/#scroll-container
  KRYS_NODISCARD bool IsStickyScrollContainer(const Box &box) noexcept;

  /// @brief Whether @p box is the containing block of the in-flow boxes in it: a block, flex or grid
  /// container or table that an element generates, or the initial containing block.
  KRYS_NODISCARD bool IsStickyContainingBlock(const Box &box) noexcept;

  /// @brief What the sticky boxes whose containing block is @p fragment's box stay inside, less their
  /// margins, from its border box's top left: its content box, or if it's the scroll container they stick in,
  /// its scrollable overflow less its padding.
  KRYS_NODISCARD LayoutRect StickyPositionLimits(const BoxFragment &fragment,
                                                 bool isScrollContainer) noexcept;

  /// @brief The margins of the sticky box @p box, which stay inside its containing block, @p containingBlock
  /// large, as it moves.
  KRYS_NODISCARD RectEdges<LayoutUnit> StickyPositionMargin(const Box &box,
                                                            const LayoutSize &containingBlock) noexcept;

  /// @brief How far `position: sticky` moves a box whose border box in the view is @p borderBox, under
  /// @p ancestors' fragments, where the viewport, which isn't scrolled, is at @p viewport. Each inset that
  /// isn't auto keeps that side of the box inside the nearest scrollport inset by it, but moves the box no
  /// further than its margins fit in its containing block; where the box doesn't fit between opposite
  /// insets, the end one gives way.
  /// @see https://drafts.csswg.org/css-position-3/#stickypos-insets
  KRYS_NODISCARD LayoutSize StickyPositionOffset(const Box &box, const LayoutRect &borderBox,
                                                 Span<const StickyAncestor> ancestors,
                                                 const LayoutRect &viewport) noexcept;

  /// @brief Moves the sticky inline boxes on @p fragment's lines, whose border box in the view is the last
  /// of @p ancestors, with what's in them.
  void ApplyStickyInlineOffsets(BoxFragment &fragment, Span<const StickyAncestor> ancestors,
                                const LayoutRect &viewport) noexcept;

  /// @brief Moves the sticky boxes under @p fragment, whose border box is at @p borderBox in the view, by
  /// their offsets, with what's in them; @p ancestors are the fragments above it.
  void ApplyStickyOffsets(BoxFragment &fragment, const LayoutRect &borderBox, StickyAncestors &ancestors,
                          const LayoutRect &viewport,
                          const Func<LayoutSize(const Box &)> &scrollOffset) noexcept;

  /// @brief How far scrolling moves each box that's sticky or follows its anchor, by its fragment, for boxes
  /// that aren't inline.
  using StickyOffsets = HashMap<const BoxFragment *, LayoutSize>;

  /// @brief Finds how far ApplyStickyOffsets would move the sticky boxes under @p fragment into @p offsets,
  /// without moving them.
  /// @return Whether that's all there are: inline ones, whose lines have to be changed, aren't found.
  KRYS_NODISCARD bool FindStickyOffsets(const BoxFragment &fragment, const LayoutRect &borderBox,
                                        StickyAncestors &ancestors, const LayoutRect &viewport,
                                        const Func<LayoutSize(const Box &)> &scrollOffset,
                                        StickyOffsets &offsets) noexcept;
}
