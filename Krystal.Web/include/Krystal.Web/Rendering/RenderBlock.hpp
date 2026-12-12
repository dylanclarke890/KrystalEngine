/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 1999 Antti Koivisto (koivisto@kde.org)
 *           (C) 2007 David Smith (catfish.man@gmail.com)
 * Copyright (C) 2003, 2004, 2005, 2006, 2007, 2008, 2009, 2010 Apple Inc. All rights reserved.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Containers/ListHashSet.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"
#include "Krystal.Web/Rendering/Painting/GapRects.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"

namespace krys::web
{
  enum class RelayoutChildren : bool
  {
    No,
    Yes,
  };

  /// @brief Whether an offset exactly on a page's (or column's) top edge belongs to the page before it.
  enum class PageBoundaryRule : bool
  {
    ExcludePageBoundary,
    IncludePageBoundary,
  };

  using TrackedRendererListHashSet = ListHashSet<RenderBox *>;

  class LogicalSelectionOffsetCaches;
  class RenderText;
  struct TextRun;

  /// @brief What a text run built from a style takes from it besides the visual order override.
  enum class TextRunFlag : uint8
  {
    RespectDirection = 1 << 0,
    RespectDirectionOverride = 1 << 1,
  };

  /// @brief A box that contains other boxes: a block container, flex, grid or table.
  KRYS_NODISCARD LayoutUnit BlockDirectionOffset(const RenderBlock &rootBlock,
                                                 const LayoutSize &offsetFromRootBlock) noexcept;

  KRYS_NODISCARD LayoutUnit InlineDirectionOffset(const RenderBlock &rootBlock,
                                                  const LayoutSize &offsetFromRootBlock) noexcept;

  // FIXME: This function should go on RenderObject as an instance method. Then
  // all cases in which positionForPoint recurs could call this instead to
  // prevent crossing editable boundaries. This would require many tests.
  KRYS_NODISCARD PositionWithAffinity PositionForPointRespectingEditingBoundaries(
    RenderBlock &parent, RenderBox &child, const LayoutPoint &pointInParentCoordinates,
    HitTestSource source) noexcept;

  class RenderBlock : public RenderBox
  {
    friend class RenderBlockFlow;
    KRYS_NON_COPY_MOVABLE(RenderBlock);
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(RenderBlock);

  private:
    LayoutUnit _intrinsicBorderForFieldset;

  public:
    enum ApplyLayoutDeltaMode
    {
      ApplyLayoutDelta,
      DoNotApplyLayoutDelta,
    };

    ~RenderBlock() noexcept override;

    KRYS_NODISCARD bool CanHaveChildren() const noexcept override
    {
      return true;
    }

    KRYS_NODISCARD utf8_stringview RenderName() const noexcept override;

    KRYS_NODISCARD virtual bool CanDropAnonymousBlockChild() const noexcept
    {
      return true;
    }

    /// @brief The renderer whose text starts with the block's `::first-letter` (or the first letter's own
    /// renderer, once it's built), and the renderer that holds the first letter.
    KRYS_NODISCARD Pair<RenderObject *, RenderElement *>
      FirstLetterAndContainer(RenderObject *skipThisAsFirstLetter = nullptr) noexcept;

    KRYS_NODISCARD bool EstablishesIndependentFormattingContextIgnoringDisplayType(
      const css::ComputedStyle &style) const noexcept;

    KRYS_NODISCARD bool EstablishesIndependentFormattingContext() const noexcept;

    KRYS_NODISCARD bool CreatesNewFormattingContext() const noexcept;

    KRYS_NODISCARD static TextRun
      ConstructTextRun(utf8_stringview stringView, const css::ComputedStyle &style,
                       ExpansionBehavior expansion = ExpansionBehavior::DefaultBehavior(),
                       EnumSet<TextRunFlag> flags = {}) noexcept;

    KRYS_NODISCARD static TextRun
      ConstructTextRun(const RenderText &text, const css::ComputedStyle &style,
                       ExpansionBehavior expansion = ExpansionBehavior::DefaultBehavior()) noexcept;

    KRYS_NODISCARD static TextRun
      ConstructTextRun(const RenderText &text, size_t offset, size_t length, const css::ComputedStyle &style,
                       ExpansionBehavior expansion = ExpansionBehavior::DefaultBehavior()) noexcept;

    virtual void LayoutBlock(RelayoutChildren relayoutChildren, LayoutUnit pageLogicalHeight = 0_lu) noexcept;

    void AddOutOfFlowBox(RenderBox &outOfFlowBox) noexcept;

    static void RemoveOutOfFlowBox(const RenderBox &rendererToRemove) noexcept;

    enum class ContainingBlockState : bool
    {
      NewContainingBlock,
      SameContainingBlock,
    };

    void RemoveOutOfFlowBoxes(
      const RenderBlock *newContainingBlockCandidate,
      ContainingBlockState containingBlockState = ContainingBlockState::SameContainingBlock) noexcept;

    KRYS_NODISCARD TrackedRendererListHashSet *OutOfFlowBoxes() const noexcept;

    KRYS_NODISCARD bool HasOutOfFlowBoxes() const noexcept
    {
      auto *renderers = OutOfFlowBoxes();
      return renderers && !renderers->empty();
    }

    KRYS_NODISCARD bool IsContainingBlockAncestorFor(RenderObject &renderer) const noexcept;

    void MarkOutOfFlowBoxesForLayout() noexcept;

    void SetHasMarginBeforeQuirk(bool b) noexcept
    {
      SetRenderBlockHasMarginBeforeQuirk(b);
    }

    void SetHasMarginAfterQuirk(bool b) noexcept
    {
      SetRenderBlockHasMarginAfterQuirk(b);
    }

    void SetShouldForceRelayoutChildren(bool b) noexcept
    {
      SetRenderBlockShouldForceRelayoutChildren(b);
    }

    KRYS_NODISCARD bool HasMarginBeforeQuirk() const noexcept
    {
      return RenderBlockHasMarginBeforeQuirk();
    }

    KRYS_NODISCARD bool HasMarginAfterQuirk() const noexcept
    {
      return RenderBlockHasMarginAfterQuirk();
    }

    KRYS_NODISCARD bool HasBorderOrPaddingLogicalWidthChanged() const noexcept
    {
      return RenderBlockShouldForceRelayoutChildren();
    }

    KRYS_NODISCARD bool HasMarginBeforeQuirk(const RenderBox &child) const noexcept;

    KRYS_NODISCARD bool HasMarginAfterQuirk(const RenderBox &child) const noexcept;

    virtual void ScrollbarsChanged(bool /*horizontalScrollbarChanged*/,
                                   bool /*verticalScrollbarChanged*/) noexcept
    {
    }

    void AddPercentHeightDescendant(RenderBox &descendant) noexcept;

    static void RemovePercentHeightDescendant(RenderBox &descendant) noexcept;

    KRYS_NODISCARD TrackedRendererListHashSet *PercentHeightDescendants() const noexcept;

    KRYS_NODISCARD bool HasPercentHeightDescendants() const noexcept
    {
      auto *renderers = PercentHeightDescendants();
      return renderers && !renderers->empty();
    }

    KRYS_NODISCARD static bool HasPercentHeightContainerMap() noexcept;

    static void ClearPercentHeightDescendantsFrom(RenderBox &parent) noexcept;

    KRYS_NODISCARD virtual bool ContainsFloats() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD LayoutUnit AvailableLogicalWidthForLine(LayoutUnit position,
                                                           LayoutUnit logicalHeight) const noexcept;

    KRYS_NODISCARD LayoutUnit LogicalRightOffsetForLine(LayoutUnit position,
                                                        LayoutUnit logicalHeight = 0_lu) const noexcept;

    KRYS_NODISCARD LayoutUnit LogicalLeftOffsetForLine(LayoutUnit position,
                                                       LayoutUnit logicalHeight = 0_lu) const noexcept;

    KRYS_NODISCARD LayoutUnit StartOffsetForLine(LayoutUnit position,
                                                 LayoutUnit logicalHeight) const noexcept;

    KRYS_NODISCARD LayoutUnit EndOffsetForLine(LayoutUnit position, LayoutUnit logicalHeight) const noexcept;

    // Accessors for logical width/height and margins in the containing block's block-flow direction.
    KRYS_NODISCARD LayoutUnit LogicalWidthForChild(const RenderBox &child) const noexcept
    {
      return IsHorizontalWritingMode() ? child.Width() : child.Height();
    }

    KRYS_NODISCARD LayoutUnit LogicalHeightForChild(const RenderBox &child) const noexcept
    {
      return IsHorizontalWritingMode() ? child.Height() : child.Width();
    }

    KRYS_NODISCARD LayoutUnit LogicalMarginBoxHeightForChild(const RenderBox &child) const noexcept
    {
      return IsHorizontalWritingMode() ? child.MarginBoxRect().Height() : child.MarginBoxRect().Width();
    }

    KRYS_NODISCARD LayoutSize LogicalSizeForChild(const RenderBox &child) const noexcept
    {
      return IsHorizontalWritingMode() ? child.Size() : child.Size().TransposedSize();
    }

    KRYS_NODISCARD LayoutUnit LogicalTopForChild(const RenderBox &child) const noexcept
    {
      return IsHorizontalWritingMode() ? child.Y() : child.X();
    }

    KRYS_NODISCARD LayoutUnit LogicalLeftForChild(const RenderBox &child) const noexcept
    {
      return IsHorizontalWritingMode() ? child.X() : child.Y();
    }

    void SetLogicalLeftForChild(RenderBox &child, LayoutUnit logicalLeft,
                                ApplyLayoutDeltaMode applyDelta = DoNotApplyLayoutDelta) noexcept;

    void SetLogicalTopForChild(RenderBox &child, LayoutUnit logicalTop,
                               ApplyLayoutDeltaMode applyDelta = DoNotApplyLayoutDelta) noexcept;

    KRYS_NODISCARD LayoutUnit MarginBeforeForChild(const RenderBoxModelObject &child) const noexcept
    {
      return child.MarginBefore(Style().GetWritingMode());
    }

    KRYS_NODISCARD LayoutUnit MarginAfterForChild(const RenderBoxModelObject &child) const noexcept
    {
      return child.MarginAfter(Style().GetWritingMode());
    }

    KRYS_NODISCARD LayoutUnit MarginStartForChild(const RenderBoxModelObject &child) const noexcept
    {
      return child.MarginStart(Style().GetWritingMode());
    }

    KRYS_NODISCARD LayoutUnit MarginEndForChild(const RenderBoxModelObject &child) const noexcept
    {
      return child.MarginEnd(Style().GetWritingMode());
    }

    void SetMarginStartForChild(RenderBox &child, LayoutUnit value) const noexcept
    {
      child.SetMarginStart(value, Style().GetWritingMode());
    }

    void SetMarginEndForChild(RenderBox &child, LayoutUnit value) const noexcept
    {
      child.SetMarginEnd(value, Style().GetWritingMode());
    }

    void SetMarginBeforeForChild(RenderBox &child, LayoutUnit value) const noexcept
    {
      child.SetMarginBefore(value, Style().GetWritingMode());
    }

    void SetMarginAfterForChild(RenderBox &child, LayoutUnit value) const noexcept
    {
      child.SetMarginAfter(value, Style().GetWritingMode());
    }

    void SetTrimmedMarginForChild(RenderBox &child, css::computed::MarginTrimSide side) noexcept;

    KRYS_NODISCARD LayoutUnit CollapsedMarginBeforeForChild(const RenderBox &child) const noexcept;

    KRYS_NODISCARD LayoutUnit CollapsedMarginAfterForChild(const RenderBox &child) const noexcept;

    KRYS_NODISCARD LayoutUnit AvailableLogicalWidthForContent() const noexcept
    {
      return std::max(0_lu, LogicalRightOffsetForContent() - LogicalLeftOffsetForContent());
    }

    KRYS_NODISCARD LayoutUnit LogicalLeftOffsetForContent() const noexcept;

    KRYS_NODISCARD LayoutUnit LogicalRightOffsetForContent() const noexcept;

    KRYS_NODISCARD LayoutUnit StartOffsetForContent() const noexcept;

    KRYS_NODISCARD LayoutUnit EndOffsetForContent() const noexcept;

    KRYS_NODISCARD bool HasDefiniteLogicalHeight() const noexcept;

    KRYS_NODISCARD Maybe<LayoutUnit> AvailableLogicalHeightForPercentageComputation() const noexcept;

    void ComputeChildPreferredLogicalWidths(RenderBox &childBox, LayoutUnit &minPreferredLogicalWidth,
                                            LayoutUnit &maxPreferredLogicalWidth) const noexcept;

    KRYS_NODISCARD virtual bool HasLineIfEmpty() const noexcept;

    void UpdateDescendantTransformsAfterLayout() noexcept;

    KRYS_NODISCARD virtual bool CanPerformSimplifiedLayout() const noexcept;

    void ClearLayoutOverflow() noexcept;

    /// @brief What a fieldset's legend adds to its border on the block start side, beyond the border's own
    /// width: how much taller the legend (and its margin after) is than the border.
    /// @see https://html.spec.whatwg.org/multipage/rendering.html#the-fieldset-and-legend-elements
    KRYS_NODISCARD LayoutUnit IntrinsicBorderForFieldset() const noexcept
    {
      return _intrinsicBorderForFieldset;
    }

    enum class FieldsetFindLegendOption : bool
    {
      IgnoreFloatingOrOutOfFlow,
      IncludeFloatingOrOutOfFlow,
    };

    /// @brief A fieldset's rendered legend: its first child that's a legend, and neither floating nor
    /// positioned out of flow.
    KRYS_NODISCARD RenderBox *FindFieldsetLegend(
      FieldsetFindLegendOption option = FieldsetFindLegendOption::IgnoreFloatingOrOutOfFlow) const noexcept;

    KRYS_NODISCARD RectEdges<LayoutUnit> BorderWidths() const noexcept override;

    KRYS_NODISCARD LayoutUnit BorderTop() const noexcept override;

    KRYS_NODISCARD LayoutUnit BorderBottom() const noexcept override;

    KRYS_NODISCARD LayoutUnit BorderLeft() const noexcept override;

    KRYS_NODISCARD LayoutUnit BorderRight() const noexcept override;

    KRYS_NODISCARD LayoutUnit BorderBefore() const noexcept override;

    KRYS_NODISCARD LayoutUnit
      AdjustBorderBoxLogicalHeightForBoxSizing(LayoutUnit height) const noexcept override;

    KRYS_NODISCARD LayoutUnit
      AdjustContentBoxLogicalHeightForBoxSizing(Maybe<LayoutUnit> height) const noexcept override;

    KRYS_NODISCARD LayoutUnit
      AdjustIntrinsicLogicalHeightForBoxSizing(LayoutUnit height) const noexcept override;

    void AdjustBorderBoxRectForPainting(LayoutRect &paintRect) noexcept override;

    KRYS_NODISCARD LayoutRect PaintRectToClipOutFromBorder(const LayoutRect &paintRect) noexcept override;

    /// @brief Lays out the children that normal layout skips: a fieldset's legend.
    virtual void LayoutExcludedChildren(RelayoutChildren relayoutChildren) noexcept;

    /// @brief Computes the preferred widths of the children that normal layout skips.
    /// @return Whether there were any.
    KRYS_NODISCARD virtual bool
      ComputePreferredWidthsForExcludedChildren(LayoutUnit &minWidth, LayoutUnit &maxWidth) const noexcept;

    KRYS_NODISCARD LayoutUnit MarginIntrinsicLogicalWidthForChild(RenderBox &child) const noexcept;

    void UpdateScrollInfoAfterLayout() noexcept;

    // Delay updating scrollbars until endAndCommitUpdateScrollInfoAfterLayoutTransaction() is called. These
    // functions are used when a flexbox is laying out its descendants. If multiple calls are made to
    // beginUpdateScrollInfoAfterLayoutTransaction() then endAndCommitUpdateScrollInfoAfterLayoutTransaction()
    // will do nothing until it is called the same number of times.
    void BeginUpdateScrollInfoAfterLayoutTransaction() noexcept;

    void EndAndCommitUpdateScrollInfoAfterLayoutTransaction() noexcept;

    void RemoveFromUpdateScrollInfoAfterLayoutTransaction() noexcept;

    /// @brief The logical bottom of a flex or grid container's layout overflow: its in-flow children's margin
    /// boxes plus its after padding, and at least its client box.
    KRYS_NODISCARD static LayoutUnit LayoutOverflowLogicalBottom(const RenderBlock &renderer) noexcept;

#pragma region Hit testing

    /// @brief Whether @p locationInContainer is over one of the block's scrollbars, which @p result then
    /// names.
    virtual bool IsPointInOverflowControl(HitTestResult &result, const LayoutPoint &locationInContainer,
                                          const LayoutPoint &accumulatedOffset) noexcept;

    bool NodeAtPoint(const HitTestRequest &request, HitTestResult &result,
                     const HitTestLocation &locationInContainer, const LayoutPoint &accumulatedOffset,
                     HitTestAction hitTestAction) noexcept override;

    /// @brief Moves @p offset by the block's scroll position, in its writing mode.
    void OffsetForContents(LayoutPoint &offset) const noexcept;

    /// @brief The block's `text-indent`, resolved against its content box.
    KRYS_NODISCARD LayoutUnit TextIndentOffset() const noexcept;

    KRYS_NODISCARD PositionWithAffinity
      PositionForPoint(const LayoutPoint &point, HitTestSource source,
                       const RenderFragmentContainer *fragment = nullptr) noexcept override;

    /// @brief The position nearest @p pointInLogicalContents among the block's lines.
    KRYS_NODISCARD virtual PositionWithAffinity
      PositionForPointWithInlineChildren(const LayoutPoint &pointInLogicalContents,
                                         HitTestSource source) noexcept;

    KRYS_NODISCARD Node *NodeForHitTest() const noexcept override;

  protected:
    virtual bool HitTestChildren(const HitTestRequest &request, HitTestResult &result,
                                 const HitTestLocation &locationInContainer,
                                 const LayoutPoint &adjustedLocation, HitTestAction hitTestAction) noexcept;

    virtual bool HitTestContents(const HitTestRequest &request, HitTestResult &result,
                                 const HitTestLocation &locationInContainer,
                                 const LayoutPoint &accumulatedOffset, HitTestAction hitTestAction) noexcept;

    virtual bool HitTestFloats(const HitTestRequest &, HitTestResult &, const HitTestLocation &,
                               const LayoutPoint &) noexcept
    {
      return false;
    }

    virtual bool HitTestInlineChildren(const HitTestRequest &, HitTestResult &, const HitTestLocation &,
                                       const LayoutPoint &, HitTestAction) noexcept
    {
      return false;
    }

  public:
#pragma endregion

#pragma region Painting

    void Paint(PaintInfo &, const LayoutPoint &) noexcept override;

    void PaintObject(PaintInfo &, const LayoutPoint &) noexcept override;

    /// @brief @p paintInfo as passed to this block's children: the child phases mapped to the phases children
    /// paint in.
    KRYS_NODISCARD PaintInfo PaintInfoForBlockChildren(const PaintInfo &paintInfo) const noexcept;

  protected:
    enum PaintBlockType
    {
      PaintAsBlock,
      PaintAsInlineBlock,
    };

    virtual void PaintChildren(PaintInfo &forSelf, const LayoutPoint &, PaintInfo &forChild) noexcept;

    /// @brief Paints @p child unless it paints itself (a self-painting layer or a float); false stops
    /// painting the remaining children.
    bool PaintChild(RenderBox &, PaintInfo &forSelf, const LayoutPoint &, PaintInfo &forChild,
                    PaintBlockType paintType = PaintAsBlock) noexcept;

    virtual void PaintFloats(PaintInfo &, const LayoutPoint &, bool) noexcept
    {
    }

    virtual void PaintInlineChildren(PaintInfo &, const LayoutPoint &) noexcept
    {
    }

    void PaintContents(PaintInfo &, const LayoutPoint &) noexcept;

    /// @brief Paints the rules between columns, for a column set.
    virtual void PaintColumnRules(PaintInfo &, const LayoutPoint &) noexcept
    {
    }

#pragma endregion

#pragma region Fragmentation

  public:
    /// @brief The enclosing fragmented flow found last, if it's still known.
    KRYS_NODISCARD RenderFragmentedFlow *CachedEnclosingFragmentedFlow() const noexcept;

    void SetCachedEnclosingFragmentedFlowNeedsUpdate() noexcept;

    KRYS_NODISCARD virtual bool CachedEnclosingFragmentedFlowNeedsUpdate() const noexcept;

    void ResetEnclosingFragmentedFlowAndChildInfoIncludingDescendants(
      RenderFragmentedFlow *fragmentedFlow) noexcept final;

    KRYS_NODISCARD LayoutUnit OffsetFromLogicalTopOfFirstPage() const noexcept override;

    /// @brief How far the block's first unsplittable content was pushed down to the next column, for its
    /// parent to move the block instead, when the block starts at its parent's top.
    KRYS_NODISCARD LayoutUnit PaginationStrut() const noexcept;

    void SetPaginationStrut(LayoutUnit strut) noexcept;

    /// @brief The block's offset from the top of its column when it was last laid out.
    KRYS_NODISCARD LayoutUnit PageLogicalOffset() const noexcept;

    void SetPageLogicalOffset(LayoutUnit logicalOffset) noexcept;

    void MarkForPaginationRelayoutIfNeeded() noexcept override;

    /// @brief The fragment showing the block's content at @p blockOffset, if the block is in a fragmented
    /// flow.
    KRYS_NODISCARD RenderFragmentContainer *FragmentAtBlockOffset(LayoutUnit blockOffset) const noexcept;

    /// @brief Whether @p child mustn't be split across fragments.
    KRYS_NODISCARD bool ChildBoxIsUnsplittableForFragmentation(const RenderBox &child) const noexcept;

  protected:
    KRYS_NODISCARD RenderFragmentedFlow *LocateEnclosingFragmentedFlow() const noexcept override;

    /// @brief Lets fragments of different widths make the block lay out its children again.
    void PreparePaginationBeforeBlockLayout(RelayoutChildren &relayoutChildren) noexcept;

    /// @brief Gives @p box the fragments it's estimated to cover, before it's laid out.
    void EstimateFragmentRangeForBoxChild(const RenderBox &box) const noexcept;

    /// @brief Gives @p box the fragments it covers after layout, and whether it must lay out again.
    bool UpdateFragmentRangeForBoxChild(const RenderBox &box) const noexcept;

  private:
    RenderFragmentedFlow *
      UpdateCachedEnclosingFragmentedFlow(RenderFragmentedFlow *fragmentedFlow) const noexcept;

    void ComputeFragmentRangeForBoxChild(const RenderBox &box) const noexcept;

#pragma endregion

#pragma region Selection

  public:
    KRYS_NODISCARD GapRects
      SelectionGapRectsForRepaint(const RenderLayerModelObject *repaintContainer) noexcept;

    KRYS_NODISCARD LayoutRect LogicalLeftSelectionGap(RenderBlock &rootBlock,
                                                      const LayoutPoint &rootBlockPhysicalPosition,
                                                      const LayoutSize &offsetFromRootBlock,
                                                      RenderElement *selObj, LayoutUnit logicalLeft,
                                                      LayoutUnit logicalTop, LayoutUnit logicalHeight,
                                                      const LogicalSelectionOffsetCaches &cache,
                                                      const PaintInfo *paintInfo) noexcept;

    KRYS_NODISCARD LayoutRect LogicalRightSelectionGap(RenderBlock &rootBlock,
                                                       const LayoutPoint &rootBlockPhysicalPosition,
                                                       const LayoutSize &offsetFromRootBlock,
                                                       RenderElement *selObj, LayoutUnit logicalRight,
                                                       LayoutUnit logicalTop, LayoutUnit logicalHeight,
                                                       const LogicalSelectionOffsetCaches &cache,
                                                       const PaintInfo *paintInfo) noexcept;

    void GetSelectionGapInfo(HighlightState state, bool &leftGap, bool &rightGap) const noexcept;

    /// @brief Whether the block fills the selection gaps of its descendants itself.
    KRYS_NODISCARD bool IsSelectionRoot() const noexcept;

    KRYS_NODISCARD LayoutUnit LogicalLeftSelectionOffset(RenderBlock &rootBlock, LayoutUnit position,
                                                         const LogicalSelectionOffsetCaches &cache) noexcept;

    KRYS_NODISCARD LayoutUnit LogicalRightSelectionOffset(RenderBlock &rootBlock, LayoutUnit position,
                                                          const LogicalSelectionOffsetCaches &cache) noexcept;

    KRYS_NODISCARD LayoutRect LogicalRectToPhysicalRect(const LayoutPoint &rootBlockPhysicalPosition,
                                                        const LayoutRect &logicalRect) const noexcept;

    KRYS_NODISCARD LayoutRect SelectionRectForRepaint(const RenderLayerModelObject *repaintContainer,
                                                      bool /*clipToVisibleContent*/) noexcept final
    {
      return SelectionGapRectsForRepaint(repaintContainer);
    }

    KRYS_NODISCARD bool ShouldPaintSelectionGaps() const noexcept final;

  protected:
    void PaintSelection(PaintInfo &paintInfo, const LayoutPoint &paintOffset) noexcept;

    enum class CaretType : bool
    {
      CursorCaret,
      DragCaret,
    };

    void PaintCarets(PaintInfo &paintInfo, const LayoutPoint &paintOffset) noexcept;

    void PaintCaret(PaintInfo &paintInfo, const LayoutPoint &paintOffset, CaretType type) noexcept;

    GapRects SelectionGaps(RenderBlock &rootBlock, const LayoutPoint &rootBlockPhysicalPosition,
                           const LayoutSize &offsetFromRootBlock, LayoutUnit &lastLogicalTop,
                           LayoutUnit &lastLogicalLeft, LayoutUnit &lastLogicalRight,
                           const LogicalSelectionOffsetCaches &cache,
                           const PaintInfo *paintInfo = nullptr) noexcept;

    virtual GapRects InlineSelectionGaps(RenderBlock &rootBlock, const LayoutPoint &rootBlockPhysicalPosition,
                                         const LayoutSize &offsetFromRootBlock, LayoutUnit &lastLogicalTop,
                                         LayoutUnit &lastLogicalLeft, LayoutUnit &lastLogicalRight,
                                         const LogicalSelectionOffsetCaches &cache,
                                         const PaintInfo *paintInfo) noexcept;

    GapRects BlockSelectionGaps(RenderBlock &rootBlock, const LayoutPoint &rootBlockPhysicalPosition,
                                const LayoutSize &offsetFromRootBlock, LayoutUnit &lastLogicalTop,
                                LayoutUnit &lastLogicalLeft, LayoutUnit &lastLogicalRight,
                                const LogicalSelectionOffsetCaches &cache,
                                const PaintInfo *paintInfo) noexcept;

    LayoutRect BlockSelectionGap(RenderBlock &rootBlock, const LayoutPoint &rootBlockPhysicalPosition,
                                 const LayoutSize &offsetFromRootBlock, LayoutUnit lastLogicalTop,
                                 LayoutUnit lastLogicalLeft, LayoutUnit lastLogicalRight,
                                 LayoutUnit logicalBottom, const LogicalSelectionOffsetCaches &cache,
                                 const PaintInfo *paintInfo) noexcept;

    virtual void ClipOutFloatingBoxes(RenderBlock &, const PaintInfo *, const LayoutPoint &,
                                      const LayoutSize &) noexcept
    {
    }

#pragma endregion

  protected:
    RenderBlock(Type type, Element &element, css::ComputedStyle &&style, EnumSet<TypeFlag> baseTypeFlags = {},
                TypeSpecificFlags typeSpecificFlags = {}) noexcept;

    RenderBlock(Type type, Document &document, css::ComputedStyle &&style,
                EnumSet<TypeFlag> baseTypeFlags = {}, TypeSpecificFlags typeSpecificFlags = {}) noexcept;

    void WillBeDestroyed() noexcept override;

    void Layout() noexcept override;

    void LayoutOutOfFlowBoxes(RelayoutChildren relayoutChildren,
                              bool fixedPositionObjectsOnly = false) noexcept;

    virtual void LayoutOutOfFlowBox(RenderBox &outOfFlowBox, RelayoutChildren relayoutChildren,
                                    bool fixedPositionObjectsOnly) noexcept;

    void MarkFixedPositionBoxForLayoutIfNeeded(RenderBox &positionedChild) noexcept;

    void StyleWillChange(css::StyleDifference diff, const css::ComputedStyle &newStyle) noexcept override;

    void StyleDidChange(css::StyleDifference diff, const css::ComputedStyle *oldStyle) noexcept override;

    bool SimplifiedLayout() noexcept;

    virtual void SimplifiedNormalFlowLayout() noexcept;

    virtual void ComputeOverflow(LayoutUnit oldClientAfterEdge,
                                 EnumSet<ComputeOverflowOptions> options = {}) noexcept;

    void AddOverflowFromOutOfFlowBoxes() noexcept;

    void AddVisualOverflowFromTheme() noexcept;

    void UpdateBlockChildDirtyBitsBeforeLayout(RelayoutChildren relayoutChildren, RenderBox &child) noexcept;

    bool RecomputeLogicalWidth() noexcept;

    KRYS_NODISCARD Maybe<LayoutUnit> FirstLineBaseline() const noexcept override;

    KRYS_NODISCARD Maybe<LayoutUnit> LastLineBaseline() const noexcept override;

    void ComputeIntrinsicLogicalWidths(LayoutUnit &minLogicalWidth,
                                       LayoutUnit &maxLogicalWidth) const noexcept override;

    void ComputePreferredLogicalWidths() noexcept override;

    void ComputeBlockPreferredLogicalWidths(LayoutUnit &minLogicalWidth,
                                            LayoutUnit &maxLogicalWidth) const noexcept;

    virtual void ComputeChildIntrinsicLogicalWidths(RenderBox &child, LayoutUnit &minPreferredLogicalWidth,
                                                    LayoutUnit &maxPreferredLogicalWidth) const noexcept;

    KRYS_NODISCARD virtual LayoutUnit LogicalRightFloatOffsetForLine(LayoutUnit, LayoutUnit fixedOffset,
                                                                     LayoutUnit) const noexcept
    {
      return fixedOffset;
    }

    KRYS_NODISCARD virtual LayoutUnit LogicalLeftFloatOffsetForLine(LayoutUnit, LayoutUnit fixedOffset,
                                                                    LayoutUnit) const noexcept
    {
      return fixedOffset;
    }

  private:
    void PaintExcludedChildrenInBorder(PaintInfo &paintInfo, const LayoutPoint &paintOffset) noexcept;

    KRYS_NODISCARD bool HitTestExcludedChildrenInBorder(const HitTestRequest &request, HitTestResult &result,
                                                        const HitTestLocation &locationInContainer,
                                                        const LayoutPoint &accumulatedOffset,
                                                        HitTestAction hitTestAction) noexcept;

    KRYS_NODISCARD bool IsSelfCollapsingBlock() const noexcept override;

    KRYS_NODISCARD virtual bool ChildrenPreventSelfCollapsing() const noexcept;

    KRYS_NODISCARD bool ContentBoxLogicalWidthChanged(const css::ComputedStyle &oldStyle,
                                                      const css::ComputedStyle &newStyle) const noexcept;

    KRYS_NODISCARD bool PaddingBoxLogicaHeightChanged(const css::ComputedStyle &oldStyle,
                                                      const css::ComputedStyle &newStyle) const noexcept;

    KRYS_NODISCARD bool ScrollbarWidthDidChange(const css::ComputedStyle &oldStyle,
                                                const css::ComputedStyle &newStyle,
                                                ScrollbarOrientation orientation) const noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::RenderBlock)
  KRYS_NODISCARD static bool IsType(const krys::web::RenderObject &renderer) noexcept
  {
    return renderer.IsRenderBlock();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
