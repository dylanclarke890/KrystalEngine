/*
 * Copyright (C) 2017 Igalia S.L.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Rendering/Grid/GridLayoutFunctions.hpp"
#include "Krystal.Web/Css/Align/Computed/ItemPosition.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Grid/Computed/GridTrackSize.hpp"
#include "Krystal.Web/Rendering/Grid/AncestorSubgridIterator.hpp"
#include "Krystal.Web/Rendering/Grid/RenderGrid.hpp"
#include "Krystal.Web/Rendering/Iterators/RenderChildIterator.hpp"
#include "Krystal.Web/Rendering/Style/GridSpan.hpp"

namespace krys::web::grid_layout_functions
{
  using css::GridTrackSizingDirection;

  namespace
  {
    KRYS_NODISCARD inline bool MarginStartIsAuto(const RenderBox &gridItem,
                                                 GridTrackSizingDirection direction) noexcept
    {
      return direction == GridTrackSizingDirection::Columns ? gridItem.Style().MarginStart().IsAuto()
                                                            : gridItem.Style().MarginBefore().IsAuto();
    }

    KRYS_NODISCARD inline bool MarginEndIsAuto(const RenderBox &gridItem,
                                               GridTrackSizingDirection direction) noexcept
    {
      return direction == GridTrackSizingDirection::Columns ? gridItem.Style().MarginEnd().IsAuto()
                                                            : gridItem.Style().MarginAfter().IsAuto();
    }

    KRYS_NODISCARD bool GridItemHasMargin(const RenderBox &gridItem,
                                          GridTrackSizingDirection direction) noexcept
    {
      auto hasMarginEdge = [](auto &edge)
      {
        return !edge.IsKnownZero() && !edge.IsAuto();
      };

      if (direction == GridTrackSizingDirection::Columns)
      {
        return hasMarginEdge(gridItem.Style().MarginStart()) || hasMarginEdge(gridItem.Style().MarginEnd());
      }
      return hasMarginEdge(gridItem.Style().MarginBefore()) || hasMarginEdge(gridItem.Style().MarginAfter());
    }

    KRYS_NODISCARD ExtraMarginsFromSubgrids ExtraMarginForSubgrid(const RenderGrid &parent, uint32 startLine,
                                                                  uint32 endLine,
                                                                  GridTrackSizingDirection direction) noexcept
    {
      uint32 numTracks = parent.NumTracks(direction);
      if (!numTracks || !parent.IsSubgrid(direction))
      {
        return {};
      }

      Maybe<LayoutUnit> availableSpace;
      if (!HasRelativeOrIntrinsicSizeForGridItem(parent, direction))
      {
        availableSpace = parent.AvailableSpaceForGutters(direction);
      }

      auto &grandParent = Downcast<RenderGrid>(*parent.Parent());
      ExtraMarginsFromSubgrids extraMargins;
      if (!startLine)
      {
        extraMargins.AddTrackStartMargin((direction == GridTrackSizingDirection::Columns)
                                           ? parent.MarginAndBorderAndPaddingStart()
                                           : parent.MarginAndBorderAndPaddingBefore());
      }
      else
      {
        extraMargins.AddTrackStartMargin(
          (parent.GridGap(direction, availableSpace) - grandParent.GridGap(direction)) / 2);
      }

      if (endLine == numTracks)
      {
        extraMargins.AddTrackEndMargin((direction == GridTrackSizingDirection::Columns)
                                         ? parent.MarginAndBorderAndPaddingEnd()
                                         : parent.MarginAndBorderAndPaddingAfter());
      }
      else
      {
        extraMargins.AddTrackEndMargin(
          (parent.GridGap(direction, availableSpace) - grandParent.GridGap(direction)) / 2);
      }

      return extraMargins;
    }
  }

  LayoutUnit ComputeMarginLogicalSizeForGridItem(const RenderGrid &grid, GridTrackSizingDirection direction,
                                                 const RenderBox &gridItem) noexcept
  {
    auto flowAwareDirection = FlowAwareDirectionForGridItem(grid, gridItem, direction);
    if (!GridItemHasMargin(gridItem, flowAwareDirection))
    {
      return 0_lu;
    }

    LayoutUnit marginStart;
    LayoutUnit marginEnd;
    if (direction == GridTrackSizingDirection::Columns)
    {
      gridItem.ComputeInlineDirectionMargins(grid, gridItem.ContainingBlockLogicalWidthForContent(), null,
                                             gridItem.LogicalWidth(), marginStart, marginEnd);
    }
    else
    {
      gridItem.ComputeBlockDirectionMargins(grid, marginStart, marginEnd);
    }
    return MarginStartIsAuto(gridItem, flowAwareDirection) ? marginEnd
           : MarginEndIsAuto(gridItem, flowAwareDirection) ? marginStart
                                                           : marginStart + marginEnd;
  }

  bool HasRelativeOrIntrinsicSizeForGridItem(const RenderBox &gridItem,
                                             GridTrackSizingDirection direction) noexcept
  {
    if (direction == GridTrackSizingDirection::Columns)
    {
      return gridItem.HasRelativeLogicalWidth() || gridItem.Style().LogicalWidth().IsIntrinsicOrAuto();
    }
    return gridItem.HasRelativeLogicalHeight() || gridItem.Style().LogicalHeight().IsIntrinsicOrAuto();
  }

  ExtraMarginsFromSubgrids ExtraMarginForSubgridAncestors(GridTrackSizingDirection direction,
                                                          const RenderBox &gridItem) noexcept
  {
    ExtraMarginsFromSubgrids extraMargins;
    for (auto &currentAncestorSubgrid : AncestorSubgridsOfGridItem(gridItem, direction))
    {
      GridSpan span = currentAncestorSubgrid.GridSpanForGridItem(gridItem, direction);
      extraMargins +=
        ExtraMarginForSubgrid(currentAncestorSubgrid, span.StartLine(), span.EndLine(), direction);
    }
    return extraMargins;
  }

  LayoutUnit MarginLogicalSizeForGridItem(const RenderGrid &grid, GridTrackSizingDirection direction,
                                          const RenderBox &gridItem) noexcept
  {
    auto margin = ComputeMarginLogicalSizeForGridItem(grid, direction, gridItem);

    if (&grid != gridItem.Parent())
    {
      auto subgridDirection =
        FlowAwareDirectionForGridItem(grid, *Downcast<RenderGrid>(gridItem.Parent()), direction);
      margin += ExtraMarginForSubgridAncestors(subgridDirection, gridItem).ExtraTotalMargin();
    }

    return margin;
  }

  bool IsOrthogonalGridItem(const RenderGrid &grid, const RenderBox &gridItem) noexcept
  {
    return gridItem.IsHorizontalWritingMode() != grid.IsHorizontalWritingMode();
  }

  bool IsOrthogonalParent(const RenderGrid &grid, const RenderElement &parent) noexcept
  {
    return parent.IsHorizontalWritingMode() != grid.IsHorizontalWritingMode();
  }

  bool IsAspectRatioBlockSizeDependentGridItem(const RenderBox &gridItem) noexcept
  {
    return (gridItem.Style().AspectRatio().HasRatio() || gridItem.HasIntrinsicAspectRatio())
           && (gridItem.HasRelativeLogicalHeight() || gridItem.HasStretchedLogicalHeight());
  }

  bool IsGridItemInlineSizeDependentOnBlockConstraints(const RenderBox &gridItem,
                                                       const RenderGrid &parentGrid,
                                                       css::computed::ItemPosition gridItemAlignSelf) noexcept
  {
    krys_debug_assert(gridItem.Parent() == &parentGrid);

    if (IsOrthogonalGridItem(parentGrid, gridItem))
    {
      return true;
    }

    auto &gridItemStyle = gridItem.Style();
    auto gridItemFlexWrap = gridItemStyle.FlexWrap();
    if (gridItem.IsRenderFlexibleBox() && css::IsColumnDirection(gridItem.Style().FlexDirection())
        && (gridItemFlexWrap == css::computed::FlexWrap::Wrap
            || gridItemFlexWrap == css::computed::FlexWrap::Reverse))
    {
      return true;
    }

    if (gridItem.IsRenderMultiColumnFlow())
    {
      return true;
    }

    if (IsAspectRatioBlockSizeDependentGridItem(gridItem))
    {
      return true;
    }

    // Stretch alignment allows the grid item content to resolve against the stretched size.
    if (gridItemAlignSelf != css::computed::ItemPosition::Stretch)
    {
      return false;
    }

    auto hasAspectRatioAndInlineSizeDependsOnBlockSize = [](auto &renderer)
    {
      auto &rendererStyle = renderer.Style();
      bool rendererHasAspectRatio =
        renderer.HasIntrinsicAspectRatio() || rendererStyle.AspectRatio().HasRatio();

      return rendererHasAspectRatio && rendererStyle.LogicalWidth().IsAuto()
             && !rendererStyle.LogicalHeight().IsIntrinsicOrAuto();
    };

    for (auto &gridItemChild : ChildrenOfType<RenderBox>(gridItem))
    {
      if (hasAspectRatioAndInlineSizeDependsOnBlockSize(gridItemChild))
      {
        return true;
      }
    }

    return false;
  }

  GridTrackSizingDirection FlowAwareDirectionForGridItem(const RenderGrid &grid, const RenderBox &gridItem,
                                                         GridTrackSizingDirection direction) noexcept
  {
    return !IsOrthogonalGridItem(grid, gridItem) ? direction : css::OrthogonalDirection(direction);
  }

  GridTrackSizingDirection FlowAwareDirectionForParent(const RenderGrid &grid, const RenderElement &parent,
                                                       GridTrackSizingDirection direction) noexcept
  {
    return IsOrthogonalParent(grid, parent) ? css::OrthogonalDirection(direction) : direction;
  }

  Maybe<RenderBox::GridAreaSize>
    OverridingContainingBlockContentSizeForGridItem(const RenderBox &gridItem,
                                                    GridTrackSizingDirection direction) noexcept
  {
    return direction == GridTrackSizingDirection::Columns ? gridItem.GridAreaContentLogicalWidth()
                                                          : gridItem.GridAreaContentLogicalHeight();
  }

  bool IsFlippedDirection(const RenderGrid &grid, GridTrackSizingDirection direction) noexcept
  {
    if (direction == GridTrackSizingDirection::Columns)
    {
      return grid.GetWritingMode().IsBidiRTL();
    }
    return grid.GetWritingMode().IsBlockFlipped();
  }

  bool IsSubgridReversedDirection(const RenderGrid &grid, GridTrackSizingDirection outerDirection,
                                  const RenderGrid &subgrid) noexcept
  {
    auto subgridDirection = FlowAwareDirectionForGridItem(grid, subgrid, outerDirection);
    krys_debug_assert(subgrid.IsSubgrid(subgridDirection));
    return IsFlippedDirection(grid, outerDirection) != IsFlippedDirection(subgrid, subgridDirection);
  }

  uint32 AlignmentContextForBaselineAlignment(const GridSpan &span,
                                              const css::computed::ItemPosition &alignment) noexcept
  {
    krys_debug_assert(alignment == css::computed::ItemPosition::Baseline
                      || alignment == css::computed::ItemPosition::LastBaseline);
    if (alignment == css::computed::ItemPosition::Baseline)
    {
      return span.StartLine();
    }
    return span.EndLine() - 1;
  }

  void SetOverridingContentSizeForGridItem(const RenderGrid &renderGrid, RenderBox &gridItem,
                                           LayoutUnit logicalSize,
                                           GridTrackSizingDirection direction) noexcept
  {
    if ((direction == GridTrackSizingDirection::Columns) != IsOrthogonalGridItem(renderGrid, gridItem))
    {
      gridItem.SetOverridingBorderBoxLogicalWidth(logicalSize);
    }
    else
    {
      gridItem.SetOverridingBorderBoxLogicalHeight(logicalSize);
    }
  }

  void ClearOverridingContentSizeForGridItem(const RenderGrid &renderGrid, RenderBox &gridItem,
                                             GridTrackSizingDirection direction) noexcept
  {
    if ((direction == GridTrackSizingDirection::Columns) != IsOrthogonalGridItem(renderGrid, gridItem))
    {
      gridItem.ClearOverridingBorderBoxLogicalWidth();
    }
    else
    {
      gridItem.ClearOverridingBorderBoxLogicalHeight();
    }
  }

  bool HasAutoMarginsInColumnAxis(const RenderBox &gridItem, WritingMode parentWritingMode) noexcept
  {
    if (parentWritingMode.IsHorizontal())
    {
      return gridItem.Style().MarginTop().IsAuto() || gridItem.Style().MarginBottom().IsAuto();
    }
    return gridItem.Style().MarginLeft().IsAuto() || gridItem.Style().MarginRight().IsAuto();
  }

  bool HasAutoMarginsInRowAxis(const RenderBox &gridItem, WritingMode parentWritingMode) noexcept
  {
    if (parentWritingMode.IsHorizontal())
    {
      return gridItem.Style().MarginLeft().IsAuto() || gridItem.Style().MarginRight().IsAuto();
    }
    return gridItem.Style().MarginTop().IsAuto() || gridItem.Style().MarginBottom().IsAuto();
  }

  bool HasAutoSizeInColumnAxis(const RenderBox &gridItem, WritingMode parentWritingMode) noexcept
  {
    if (gridItem.Style().AspectRatio().HasRatio())
    {
      // FIXME: should align-items + align-self: auto/justify-items + justify-self: auto be taken into
      // account?
      if (parentWritingMode.IsHorizontal() == gridItem.IsHorizontalWritingMode()
          && !gridItem.Style().AlignSelf().IsStretch())
      {
        // A non-auto inline size means the same for block size (column axis size) because of the aspect
        // ratio.
        if (!gridItem.Style().LogicalWidth().IsAuto())
        {
          return false;
        }
      }
      else if (!gridItem.Style().JustifySelf().IsStretch())
      {
        auto &logicalHeight = gridItem.Style().LogicalHeight();
        if (logicalHeight.IsFixed()
            || (logicalHeight.IsPercentOrCalculated() && gridItem.PercentageLogicalHeightIsResolvable()))
        {
          return false;
        }
      }
    }
    return parentWritingMode.IsHorizontal() ? gridItem.Style().Height().IsAuto()
                                            : gridItem.Style().Width().IsAuto();
  }

  bool HasAutoSizeInRowAxis(const RenderBox &gridItem, WritingMode parentWritingMode) noexcept
  {
    if (gridItem.Style().AspectRatio().HasRatio())
    {
      // FIXME: should align-items + align-self: auto/justify-items + justify-self: auto be taken into
      // account?
      if (parentWritingMode.IsHorizontal() == gridItem.IsHorizontalWritingMode()
          && !gridItem.Style().AlignSelf().IsStretch())
      {
        // A non-auto block size means the same for inline size (row axis size) because of the aspect ratio.
        auto &logicalHeight = gridItem.Style().LogicalHeight();
        if (logicalHeight.IsFixed()
            || (logicalHeight.IsPercentOrCalculated() && gridItem.PercentageLogicalHeightIsResolvable()))
        {
          return false;
        }
      }
      else if (!gridItem.Style().JustifySelf().IsStretch())
      {
        if (!gridItem.Style().LogicalWidth().IsAuto())
        {
          return false;
        }
      }
    }
    return parentWritingMode.IsHorizontal() ? gridItem.Style().Width().IsAuto()
                                            : gridItem.Style().Height().IsAuto();
  }

  bool AllowedToStretchGridItemAlongColumnAxis(const RenderBox &gridItem,
                                               css::computed::ItemPosition alignSelf,
                                               WritingMode writingMode) noexcept
  {
    return alignSelf == css::computed::ItemPosition::Stretch && HasAutoSizeInColumnAxis(gridItem, writingMode)
           && !HasAutoMarginsInColumnAxis(gridItem, writingMode);
  }

  bool AllowedToStretchGridItemAlongRowAxis(const RenderBox &gridItem,
                                            css::computed::ItemPosition justifySelf,
                                            WritingMode writingMode) noexcept
  {
    return justifySelf == css::computed::ItemPosition::Stretch && HasAutoSizeInRowAxis(gridItem, writingMode)
           && !HasAutoMarginsInRowAxis(gridItem, writingMode);
  }

  LayoutUnit AvailableAlignmentSpaceForGridItemBeforeStretching(const RenderGrid &grid,
                                                                LayoutUnit gridAreaBreadthForGridItem,
                                                                const RenderBox &gridItem,
                                                                GridTrackSizingDirection direction) noexcept
  {
    // Because we want to avoid multiple layouts, stretching logic might be performed before
    // grid items are laid out, so we can't use the grid item cached values. Hence, we need to
    // compute margins in order to determine the available height before stretching.
    auto gridItemFlowDirection = FlowAwareDirectionForGridItem(grid, gridItem, direction);
    return std::max(0_lu, gridAreaBreadthForGridItem
                            - MarginLogicalSizeForGridItem(grid, gridItemFlowDirection, gridItem));
  }

  void UpdateAutoMarginsIfNeeded(RenderBox &gridItem, WritingMode writingMode) noexcept
  {
    UpdateAutoMarginsInRowAxisIfNeeded(gridItem, writingMode);
    UpdateAutoMarginsInColumnAxisIfNeeded(gridItem, writingMode);
  }

  void UpdateAutoMarginsInRowAxisIfNeeded(RenderBox &gridItem, WritingMode writingMode) noexcept
  {
    krys_debug_assert(!gridItem.IsOutOfFlowPositioned());

    auto &marginStart = gridItem.Style().MarginStart(writingMode);
    auto &marginEnd = gridItem.Style().MarginEnd(writingMode);
    LayoutUnit marginLogicalWidth;
    // We should only consider computed margins if their specified value isn't
    // 'auto', since such computed value may come from a previous layout and may
    // be incorrect now.
    if (!marginStart.IsAuto())
    {
      marginLogicalWidth += gridItem.MarginStart();
    }
    if (!marginEnd.IsAuto())
    {
      marginLogicalWidth += gridItem.MarginEnd();
    }

    auto availableAlignmentSpace =
      gridItem.GridAreaContentLogicalWidth()->value() - gridItem.LogicalWidth() - marginLogicalWidth;
    if (availableAlignmentSpace <= 0)
    {
      return;
    }

    if (marginStart.IsAuto() && marginEnd.IsAuto())
    {
      gridItem.SetMarginStart(availableAlignmentSpace / 2, writingMode);
      gridItem.SetMarginEnd(availableAlignmentSpace / 2, writingMode);
    }
    else if (marginStart.IsAuto())
    {
      gridItem.SetMarginStart(availableAlignmentSpace, writingMode);
    }
    else if (marginEnd.IsAuto())
    {
      gridItem.SetMarginEnd(availableAlignmentSpace, writingMode);
    }
  }

  void UpdateAutoMarginsInColumnAxisIfNeeded(RenderBox &gridItem, WritingMode writingMode) noexcept
  {
    krys_debug_assert(!gridItem.IsOutOfFlowPositioned());

    auto &marginBefore = gridItem.Style().MarginBefore(writingMode);
    auto &marginAfter = gridItem.Style().MarginAfter(writingMode);
    LayoutUnit marginLogicalHeight;
    // We should only consider computed margins if their specified value isn't
    // 'auto', since such computed value may come from a previous layout and may
    // be incorrect now.
    if (!marginBefore.IsAuto())
    {
      marginLogicalHeight += gridItem.MarginBefore();
    }
    if (!marginAfter.IsAuto())
    {
      marginLogicalHeight += gridItem.MarginAfter();
    }

    auto availableAlignmentSpace =
      gridItem.GridAreaContentLogicalHeight()->value() - gridItem.LogicalHeight() - marginLogicalHeight;
    if (availableAlignmentSpace <= 0)
    {
      return;
    }

    if (marginBefore.IsAuto() && marginAfter.IsAuto())
    {
      gridItem.SetMarginBefore(availableAlignmentSpace / 2, writingMode);
      gridItem.SetMarginAfter(availableAlignmentSpace / 2, writingMode);
    }
    else if (marginBefore.IsAuto())
    {
      gridItem.SetMarginBefore(availableAlignmentSpace, writingMode);
    }
    else if (marginAfter.IsAuto())
    {
      gridItem.SetMarginAfter(availableAlignmentSpace, writingMode);
    }
  }

  bool IsRelativeGridTrackBreadthAsAuto(const css::computed::GridTrackFitContentLength &length,
                                        Maybe<LayoutUnit> availableSpace) noexcept
  {
    return length.IsPercentOrCalculated() && !availableSpace;
  }

  bool IsRelativeGridTrackBreadthAsAuto(const css::computed::GridTrackBreadth &length,
                                        Maybe<LayoutUnit> availableSpace) noexcept
  {
    return length.IsPercentOrCalculated() && !availableSpace;
  }
}
