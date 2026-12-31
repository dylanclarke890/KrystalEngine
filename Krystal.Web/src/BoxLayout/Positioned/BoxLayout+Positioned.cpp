/*
 * Copyright (C) 2025 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout-Inlines.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Flex/FlexAlignment.hpp"
#include "Krystal.Web/BoxLayout/Floats/FloatQueries.hpp"
#include "Krystal.Web/BoxLayout/Positioned/RelativePosition.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"

#include <algorithm>
#include <utility>

namespace krys::web::layout
{
  void BoxLayout::RestoreStaticPositionsInCell(const ElementBox &cell, BoxFragment &parent,
                                               LayoutUnit offset) const noexcept
  {
    for (auto &child : parent.Children)
    {
      if (child.GeneratingBox->IsOutOfFlowPositioned()
          && &child.GeneratingBox->OutOfFlowContainingBlock() == &cell)
      {
        child.BorderBoxRect = _staticRectsInCells.at(child.GeneratingBox.get());
        child.BorderBoxRect.Move(0_lu, offset);
        continue;
      }
      // Those further down have moved with what they're in.
      RestoreStaticPositionsInCell(cell, child, 0_lu);
    }
  }

  void BoxLayout::PlaceOutOfFlowBoxes(const ElementBox &containingBlock, BoxFragment &fragment,
                                      const LayoutRect &paddingBox) noexcept
  {
    // Where that is in the column flow, if it's in one, for them to break there.
    const auto &fragmentBox = Downcast<ElementBox>(*fragment.GeneratingBox);
    auto *columns = PaginatingColumns(fragmentBox);
    auto flowTop = columns && !columns->Flow.IsRestarting()
                     ? Maybe<LayoutUnit>(FlowTopOf(fragmentBox) + paddingBox.Y())
                     : null;
    auto outerFlowTop = std::exchange(_outOfFlowContainingBlockFlowTop, flowTop);
    auto placedAround = std::exchange(_hasPlacedOutOfFlow, false);
    PlaceOutOfFlowBoxesUnder(containingBlock, fragment, fragment, paddingBox, {});
    fragment.ContainsOutOfFlow =
      std::exchange(_hasPlacedOutOfFlow, placedAround) || fragment.ContainsOutOfFlow;
    _outOfFlowContainingBlockFlowTop = outerFlowTop;
  }

  template <typename TLayOut>
  Maybe<BoxFragment> BoxLayout::LayoutOutOfFlowBoxInColumns(const ElementBox &box, LayoutUnit width,
                                                            LayoutUnit top, const TLayOut &layOut) noexcept
  {
    if (!_outOfFlowContainingBlockFlowTop || IsMonolithic(box, _tree.GeneratingElement(box)))
    {
      return null;
    }
    auto containingBlockTop = *_outOfFlowContainingBlockFlowTop;
    auto flowTop = containingBlockTop + top;
    auto &columnFlow = _columns->Flow;
    if (!columnFlow.HasColumnHeightAt(flowTop) && !columnFlow.IsBalancingAt(flowTop))
    {
      return null;
    }
    auto undo = [&, lineClamp = _lineClamp, textBoxTrim = _textBoxTrim]
    {
      _lineClamp = lineClamp;
      _textBoxTrim = textBoxTrim;
    };
    auto start = columnFlow.BeginOutOfFlow(flowTop);
    auto parallelBoxes = std::exchange(_columns->ParallelBoxes, {&box});
    auto laidOut = LayoutInColumns(
      columnFlow, box, width, 0_lu, flowTop, BreakAppeal::LastResort,
      [&](LayoutUnit laidOutTop)
      {
        _columns->DetachedTops.insert_or_assign(&box, laidOutTop);
        return layOut(laidOutTop);
      },
      undo);
    undo();
    _columns->DetachedTops.erase(&box);
    _columns->ParallelBoxes = krys::move(parallelBoxes);
    columnFlow.EndOutOfFlow(krys::move(start));
    // Relative positioning only moves what it's in, but for its static position.
    _columns->Placements.Blocks[&box].RelativeOffset = {0_lu, -_relativeOffsetAround};
    laidOut.Fragment.BorderBoxRect.Move(0_lu, -containingBlockTop);
    return krys::move(laidOut.Fragment);
  }

  namespace
  {
    /// @brief Where @p borderBox is in @p area, both in the same flow.
    KRYS_NODISCARD OutOfFlowPlacement OutOfFlowPlacementIn(const LayoutRect &area,
                                                           const LayoutRect &borderBox) noexcept
    {
      return {area.Size(),
              {borderBox.Y() - area.Y(), area.MaxX() - borderBox.MaxX(), area.MaxY() - borderBox.MaxY(),
               borderBox.X() - area.X()}};
    }
  }

  void BoxLayout::PlaceOutOfFlowBoxesUnder(const ElementBox &containingBlock, const BoxFragment &root,
                                           BoxFragment &parent, const LayoutRect &paddingBox,
                                           const List<const BoxFragment *> &path,
                                           LayoutUnit relativeOffset) noexcept
  {
    for (auto &child : parent.Children)
    {
      const auto &childBox = Downcast<ElementBox>(*child.GeneratingBox);
      if (!childBox.IsOutOfFlowPositioned() && childBox.IsKnownToHoldWhatsPositionedInIt())
      {
        continue;
      }
      if (childBox.IsOutOfFlowPositioned() && &childBox.OutOfFlowContainingBlock() == &containingBlock)
      {
        _hasPlacedOutOfFlow = true;
        // Where a grid container is its containing block, its grid area is. As the container's child,
        // it's aligned there too.
        // @see https://drafts.csswg.org/css-grid-2/#abspos-items
        auto area = _gridOutOfFlowAreas.find(&childBox);
        auto alignedArea =
          area == _gridOutOfFlowAreas.end() ? paddingBox : GridOutOfFlowAreaRect(area->second, paddingBox);
        auto alignment = OutOfFlowAlignmentOf(containingBlock, root, childBox, paddingBox, alignedArea);
        auto areaInParent = alignedArea;
        for (const auto *ancestor : path)
        {
          areaInParent = RectFromParent(*ancestor, areaInParent);
        }
        auto isAnchored = alignment && (alignment->IsAnchoredAcross || alignment->IsAnchoredDown);
        if (area != _gridOutOfFlowAreas.end() && &childBox.Parent() == &containingBlock && !isAnchored)
        {
          // In an axis whose insets are both auto, it's aligned in its area by its self alignment,
          // `normal` as `start`, its auto margins 0, as the render tree has it.
          auto areaRect = GridOutOfFlowAreaRect(area->second, paddingBox);
          const auto &childStyle = childBox.Style();
          auto isStaticAcross = childStyle.Left().IsAuto() && childStyle.Right().IsAuto();
          auto isStaticDown = childStyle.Top().IsAuto() && childStyle.Bottom().IsAuto();
          // These are the container's axes, whatever the child's are.
          auto isContainerHorizontal = containingBlock.Style().GetWritingMode().IsHorizontal();
          auto horizontalStatic = isContainerHorizontal ? isStaticAcross : isStaticDown;
          auto verticalStatic = isContainerHorizontal ? isStaticDown : isStaticAcross;
          auto justify = GridOutOfFlowAlignment(containingBlock, childBox, true).Position();
          auto align = GridOutOfFlowAlignment(containingBlock, childBox, false).Position();
          auto stretchesHorizontally = horizontalStatic && justify == css::used::SelfPosition::Stretch;
          auto stretchesVertically = verticalStatic && align == css::used::SelfPosition::Stretch;
          // FIXME: Columns don't break one that's aligned down its area.
          auto isAlignedDown =
            verticalStatic && align != css::used::SelfPosition::Start && !stretchesVertically;
          auto areaFlowTop =
            _outOfFlowContainingBlockFlowTop && !isAlignedDown
              ? Maybe<LayoutUnit>(*_outOfFlowContainingBlockFlowTop + areaRect.Y() - paddingBox.Y())
              : null;
          auto paddingBoxFlowTop = std::exchange(_outOfFlowContainingBlockFlowTop, areaFlowTop);
          child = LayoutOutOfFlowBox(childBox, areaRect.Size(), LayoutPoint {}, null, stretchesHorizontally,
                                     stretchesVertically, alignment ? &*alignment : nullptr);
          _outOfFlowContainingBlockFlowTop = paddingBoxFlowTop;
          auto margin = ResolveBlockLayoutBoxEdges(childBox.Style(), areaRect.Width(),
                                                   containingBlock.Style().GetWritingMode())
                          .Margin;
          if (horizontalStatic && !stretchesHorizontally)
          {
            auto marginBoxWidth = child.BorderBoxRect.Width() + margin.Left + margin.Right;
            auto offset =
              AlignedStaticPosition(GridOutOfFlowAlignment(containingBlock, childBox, true), marginBoxWidth,
                                    0_lu, areaRect.Width(), 0_lu, areaRect.Width());
            child.BorderBoxRect.Move(
              area->second.LeftToRight ? offset : areaRect.Width() - marginBoxWidth - offset, 0_lu);
          }
          if (verticalStatic && !stretchesVertically)
          {
            child.BorderBoxRect.Move(
              0_lu, AlignedStaticPosition(GridOutOfFlowAlignment(containingBlock, childBox, false),
                                          child.BorderBoxRect.Height() + margin.Top + margin.Bottom, 0_lu,
                                          areaRect.Height(), 0_lu, areaRect.Height()));
          }
          child.BorderBoxRect.Move(areaRect.X(), areaRect.Y());
          child.EnsureRareData().OutOfFlow = OutOfFlowPlacementIn(areaRect, child.BorderBoxRect);
          auto childPath = path;
          childPath.push_back(&child);
          PlaceOutOfFlowBoxesUnder(containingBlock, root, child, paddingBox, childPath);
          continue;
        }
        if (containingBlock.IsTableCell())
        {
          _staticRectsInCells.insert_or_assign(&childBox, child.BorderBoxRect);
        }
        auto areaRect = areaInParent;
        auto paddingBoxFlowTop = _outOfFlowContainingBlockFlowTop;
        if (_outOfFlowContainingBlockFlowTop)
        {
          *_outOfFlowContainingBlockFlowTop += alignedArea.Y() - paddingBox.Y();
        }
        auto staticPosition =
          LayoutPoint(child.BorderBoxRect.X() - areaRect.X(), child.BorderBoxRect.Y() - areaRect.Y());
        auto staticRight = Maybe<LayoutUnit> {};
        // (A flex or grid container's child's static position is its own, from its size, as below.)
        auto isAligned =
          !isAnchored && (childBox.Parent().IsFlexBox() || childBox.Parent().IsGridFormattingContext());
        if (childBox.Parent().Style().GetWritingMode().IsBidiRTL() && !isAligned)
        {
          staticRight = staticPosition.X() + child.BorderBoxRect.Width();
        }
        auto outerRelativeOffset = std::exchange(_relativeOffsetAround, relativeOffset);
        auto laidOut = LayoutOutOfFlowBox(childBox, areaRect.Size(), staticPosition, staticRight, false,
                                          false, alignment ? &*alignment : nullptr);
        // A flex or grid container's child's static position depends on its size: it's laid out again
        // there.
        // FIXME: If columns around it broke the container, that's in the part of it the child is in.
        if (isAligned)
        {
          auto margin = ResolveBlockLayoutBoxEdges(childBox.Style(), areaRect.Width(),
                                                   childBox.Parent().Style().GetWritingMode())
                          .Margin;
          auto marginBox = laidOut.BorderBoxRect.Size();
          marginBox.Expand(margin.Left + margin.Right, margin.Top + margin.Bottom);

          auto alignedPosition =
            childBox.Parent().IsFlexBox()
              ? FlexStaticPosition(childBox.Parent(), parent, childBox.Style(), marginBox, areaRect)
              : GridStaticPosition(childBox.Parent(), parent, childBox, marginBox, areaRect);
          alignedPosition.Move(-areaRect.X(), -areaRect.Y());
          if (alignedPosition != staticPosition)
          {
            laidOut = LayoutOutOfFlowBox(childBox, areaRect.Size(), alignedPosition, null, false, false,
                                         alignment ? &*alignment : nullptr);
          }
        }
        _relativeOffsetAround = outerRelativeOffset;
        _outOfFlowContainingBlockFlowTop = paddingBoxFlowTop;
        child = krys::move(laidOut);
        child.BorderBoxRect.Move(areaRect.X(), areaRect.Y());
        child.EnsureRareData().OutOfFlow = OutOfFlowPlacementIn(areaRect, child.BorderBoxRect);
        auto childPath = path;
        childPath.push_back(&child);
        PlaceOutOfFlowBoxesUnder(containingBlock, root, child, paddingBox, childPath);
        continue;
      }
      auto childPath = path;
      childPath.push_back(&child);
      auto height = _definiteContentHeights.find(parent.GeneratingBox.get());
      auto offset = RelativePositionOffset(childBox, parent.ContentBoxRect.Width(),
                                           height == _definiteContentHeights.end() ? null : height->second);
      PlaceOutOfFlowBoxesUnder(containingBlock, root, child, paddingBox, childPath,
                               relativeOffset + offset.Height());
    }
  }

  css::used::SelfAlignment BoxLayout::GridOutOfFlowAlignment(const ElementBox &container,
                                                             const ElementBox &child,
                                                             bool inlineAxis) noexcept
  {
    const auto &style = container.Style();
    const auto &childStyle = child.Style();
    auto normal = css::used::SelfAlignment {css::used::SelfPosition::Start};
    if (inlineAxis)
    {
      return css::ToUsed<css::used::SelfAlignment>(
        childStyle.JustifySelf(), style.JustifyItems(), normal,
        css::used::SelfAlignmentContext {LogicalBoxAxis::Inline, style.GetWritingMode(),
                                         childStyle.GetWritingMode()});
    }
    return css::ToUsed<css::used::SelfAlignment>(
      childStyle.AlignSelf(), style.AlignItems(), normal,
      css::used::SelfAlignmentContext {LogicalBoxAxis::Block, style.GetWritingMode(),
                                       childStyle.GetWritingMode()});
  }

  LayoutRect BoxLayout::GridOutOfFlowAreaRect(const GridOutOfFlowArea &area,
                                              const LayoutRect &paddingBox) noexcept
  {
    const auto &item = area.Item;
    auto origin = area.ContentOrigin;
    auto left = paddingBox.X();
    auto right = paddingBox.MaxX();
    if (area.LeftToRight)
    {
      left = item.ColumnStart ? origin.X() + *item.ColumnStart : left;
      right = item.ColumnEnd ? origin.X() + *item.ColumnEnd : right;
    }
    else
    {
      auto contentRight = origin.X() + area.ContentWidth;
      right = item.ColumnStart ? contentRight - *item.ColumnStart : right;
      left = item.ColumnEnd ? contentRight - *item.ColumnEnd : left;
    }
    auto top = item.RowStart ? origin.Y() + *item.RowStart : paddingBox.Y();
    auto bottom = item.RowEnd ? origin.Y() + *item.RowEnd : paddingBox.MaxY();
    return LayoutRect(left, top, std::max(0_lu, right - left), std::max(0_lu, bottom - top));
  }

  LayoutUnit BoxLayout::AlignedStaticPosition(css::used::SelfAlignment alignment, LayoutUnit size,
                                              LayoutUnit start, LayoutUnit end, LayoutUnit outerStart,
                                              LayoutUnit outerEnd) noexcept
  {
    auto isSafe = alignment.Overflow() == css::used::OverflowAlignment::Safe;
    switch (alignment.Position())
    {
      case css::used::SelfPosition::Center:
      case css::used::SelfPosition::AnchorCenter:
      {
        auto centre = start + (end - start) / 2;
        auto room = std::max(0_lu, std::min(centre - outerStart, outerEnd - centre));
        return isSafe && size > room * 2 ? centre - room : start + (end - start - size) / 2;
      }
      case css::used::SelfPosition::End:
      case css::used::SelfPosition::LastBaseline:
        return isSafe && size > end - outerStart ? std::min(outerStart, end) : end - size;
      default: return start;
    }
  }

  LayoutPoint BoxLayout::FlexStaticPosition(const ElementBox &container, const BoxFragment &containerFragment,
                                            const css::ComputedStyle &childStyle, LayoutSize marginBoxSize,
                                            const LayoutRect &containingBlock) noexcept
  {
    const auto &style = container.Style();
    auto direction = style.FlexDirection();
    auto isColumn = css::computed::IsColumnDirection(direction);
    auto reversed = direction == css::computed::FlexDirection::RowReverse
                    || direction == css::computed::FlexDirection::ColumnReverse;
    auto wrapReverse = style.FlexWrap() == css::computed::FlexWrap::Reverse;
    auto rightToLeft = !style.GetWritingMode().IsBidiLTR();
    const auto &content = containerFragment.ContentBoxRect;
    auto mainAvailable =
      isColumn ? content.Height() - marginBoxSize.Height() : content.Width() - marginBoxSize.Width();
    auto crossAvailable =
      isColumn ? content.Width() - marginBoxSize.Width() : content.Height() - marginBoxSize.Height();
    auto justify = css::ToUsed<css::used::ContentAlignment>(
      style.JustifyContent(),
      css::used::ContentAlignment {css::used::ContentPosition::Normal,
                                   css::used::ContentDistribution::Stretch},
      css::used::ContentAlignmentContext {isColumn ? LogicalBoxAxis::Block : LogicalBoxAxis::Inline,
                                          style.GetWritingMode(), reversed});
    // Safety is seen to below.
    auto main =
      FlexContentStartOffset({justify.Position(), justify.Distribution()}, mainAvailable, 0, reversed);
    if (reversed)
    {
      main = mainAvailable - main;
    }
    auto alignment = FlexItemAlignment(style, childStyle);
    auto position = alignment.Position() == css::used::SelfPosition::LastBaseline
                      ? css::used::SelfPosition::End
                      : alignment.Position();
    auto cross = FlexItemAlignmentOffset(crossAvailable, position, wrapReverse);
    // Along the inline axis, the offset is from the start: the right, right to left.
    if (rightToLeft)
    {
      (isColumn ? cross : main) = (isColumn ? crossAvailable : mainAvailable) - (isColumn ? cross : main);
    }
    auto place = isColumn ? LayoutPoint(content.X() + cross, content.Y() + main)
                          : LayoutPoint(content.X() + main, content.Y() + cross);

    // What's safely aligned stays in the part of its containing block that its alignment leaves it.
    auto isSafe = [&](bool inlineAxis)
    {
      return (inlineAxis != isColumn ? justify.Overflow() : alignment.Overflow())
             == css::used::OverflowAlignment::Safe;
    };
    auto keepSafe = [&](LayoutUnit offset, LayoutUnit size, LayoutUnit start, LayoutUnit end,
                        LayoutUnit outerStart, LayoutUnit outerEnd)
    {
      auto available = end - start - size;
      auto position = !available || offset == start ? css::used::SelfPosition::Start
                      : offset == start + available ? css::used::SelfPosition::End
                                                    : css::used::SelfPosition::Center;
      return AlignedStaticPosition({position, css::used::OverflowAlignment::Safe}, size, start, end,
                                   outerStart, outerEnd);
    };
    if (isSafe(true))
    {
      place.SetX(rightToLeft
                   ? -marginBoxSize.Width()
                       - keepSafe(-place.X() - marginBoxSize.Width(), marginBoxSize.Width(), -content.MaxX(),
                                  -content.X(), -containingBlock.MaxX(), -containingBlock.X())
                   : keepSafe(place.X(), marginBoxSize.Width(), content.X(), content.MaxX(),
                              containingBlock.X(), containingBlock.MaxX()));
    }
    if (isSafe(false))
    {
      place.SetY(keepSafe(place.Y(), marginBoxSize.Height(), content.Y(), content.MaxY(), containingBlock.Y(),
                          containingBlock.MaxY()));
    }
    return place;
  }

  LayoutPoint BoxLayout::GridStaticPosition(const ElementBox &container, const BoxFragment &containerFragment,
                                            const ElementBox &child, LayoutSize marginBoxSize,
                                            const LayoutRect &containingBlock) noexcept
  {
    const auto &content = containerFragment.ContentBoxRect;
    auto justify = GridOutOfFlowAlignment(container, child, true);
    auto align = GridOutOfFlowAlignment(container, child, false);
    auto y = AlignedStaticPosition(align, marginBoxSize.Height(), content.Y(), content.MaxY(),
                                   containingBlock.Y(), containingBlock.MaxY());
    if (container.Style().GetWritingMode().IsBidiLTR())
    {
      return {AlignedStaticPosition(justify, marginBoxSize.Width(), content.X(), content.MaxX(),
                                    containingBlock.X(), containingBlock.MaxX()),
              y};
    }
    // Right to left, it's from the right.
    auto fromRight = AlignedStaticPosition(justify, marginBoxSize.Width(), -content.MaxX(), -content.X(),
                                           -containingBlock.MaxX(), -containingBlock.X());
    return {-fromRight - marginBoxSize.Width(), y};
  }

  BoxFragment BoxLayout::LayoutOutOfFlowBox(const ElementBox &box, LayoutSize containingBlockSize,
                                            LayoutPoint staticPosition, Maybe<LayoutUnit> staticRight,
                                            bool stretchesHorizontally, bool stretchesVertically,
                                            const OutOfFlowAlignment *alignment) noexcept
  {
    // A box whose writing mode is perpendicular to its parent's is solved in its own, against its
    // containing block turned into it, and its border box turned back.
    if (const auto &parent = box.Parent(); !Is<InitialContainingBlock>(parent))
    {
      auto writingMode = box.Style().GetWritingMode();
      auto parentWritingMode = parent.Style().GetWritingMode();
      if (writingMode.IsVertical() != parentWritingMode.IsVertical())
      {
        auto ownContainingBlockSize = containingBlockSize.TransposedSize();
        auto inOwnWritingMode = [&](LayoutPoint point)
        {
          return BlockLayoutRectInFlow(LayoutRect(point, LayoutSize {}), parentWritingMode, writingMode,
                                       containingBlockSize)
            .Location();
        };
        // Its margin box's corner at its static position, which its own axes may run towards, rather than
        // from.
        auto corner = LayoutPoint(staticRight.value_or(staticPosition.X()), staticPosition.Y());
        auto ownCorner = inOwnWritingMode(corner);
        corner.Move(staticRight ? -1_lu : 1_lu, 1_lu);
        auto towardsInside = inOwnWritingMode(corner) - ownCorner;
        auto fragment = LayoutOutOfFlowBoxInOwnWritingMode(
          box, ownContainingBlockSize, ownCorner,
          towardsInside.Width() < 0 ? Maybe<LayoutUnit>(ownCorner.X()) : null,
          towardsInside.Height() < 0 ? Maybe<LayoutUnit>(ownCorner.Y()) : null, stretchesVertically,
          stretchesHorizontally, alignment);
        fragment.BorderBoxRect = BlockLayoutRectInFlow(fragment.BorderBoxRect, writingMode, parentWritingMode,
                                                       ownContainingBlockSize);
        if (alignment)
        {
          fragment.BorderBoxRect = alignment->Align(fragment.BorderBoxRect);
        }
        return fragment;
      }
    }
    return LayoutOutOfFlowBoxInOwnWritingMode(box, containingBlockSize, staticPosition, staticRight, null,
                                              stretchesHorizontally, stretchesVertically, alignment, true);
  }

  BoxFragment BoxLayout::LayoutOutOfFlowBoxInOwnWritingMode(
    const ElementBox &box, LayoutSize containingBlockSize, LayoutPoint staticPosition,
    Maybe<LayoutUnit> staticRight, Maybe<LayoutUnit> staticBottom, bool stretchesHorizontally,
    bool stretchesVertically, const OutOfFlowAlignment *alignment, bool isAlignedHere) noexcept
  {
    const auto &style = box.Style();
    auto isHorizontal = BlockLayoutFlowWritingMode(box).IsHorizontal();
    auto fitsWidth = alignment && (isHorizontal ? alignment->FitsWidth : alignment->FitsHeight);
    auto fitsHeight = alignment && (isHorizontal ? alignment->FitsHeight : alignment->FitsWidth);
    stretchesHorizontally =
      stretchesHorizontally
      || (alignment && (isHorizontal ? alignment->IsAnchoredAcross : alignment->IsAnchoredDown));
    stretchesVertically =
      stretchesVertically
      || (alignment && (isHorizontal ? alignment->IsAnchoredDown : alignment->IsAnchoredAcross));
    auto containingBlockWidth = containingBlockSize.Width();
    auto containingBlockHeight = containingBlockSize.Height();
    const auto &containingBlock = box.OutOfFlowContainingBlock();
    auto containingWritingMode = containingBlock.IsInitialContainingBlock()
                                   ? _rootWritingMode
                                   : containingBlock.Style().GetWritingMode();
    // Percentages of its margins and padding are of its containing block's inline size, which may be
    // along its own flow's blocks.
    auto flowWritingMode = BlockLayoutFlowWritingMode(box);
    auto isAcrossContainingBlock = flowWritingMode.IsVertical() != containingWritingMode.IsVertical();
    auto edges =
      ResolveBlockLayoutBoxEdges(box, isAcrossContainingBlock ? containingBlockHeight : containingBlockWidth);
    if (isAcrossContainingBlock)
    {
      _outOfFlowEdges.insert_or_assign(&box, edges);
    }
    const auto &margin = edges.Margin;
    auto horizontalBorderAndPadding = edges.HorizontalBorderAndPadding();
    auto verticalBorderAndPadding = edges.VerticalBorderAndPadding();
    auto left = BlockLayoutInset(BlockLayoutLogicalInset(box, style, LogicalBoxSide::LogicalLeft),
                                 containingBlockWidth, style);
    auto right = BlockLayoutInset(BlockLayoutLogicalInset(box, style, LogicalBoxSide::LogicalRight),
                                  containingBlockWidth, style);
    auto top = BlockLayoutInset(BlockLayoutLogicalInset(box, style, LogicalBoxSide::BlockStart),
                                containingBlockHeight, style);
    auto bottom = BlockLayoutInset(BlockLayoutLogicalInset(box, style, LogicalBoxSide::BlockEnd),
                                   containingBlockHeight, style);
    // Stretched across its containing block, its auto insets are 0.
    if (stretchesHorizontally)
    {
      left = left.value_or(0_lu);
      right = right.value_or(0_lu);
    }
    if (stretchesVertically)
    {
      top = top.value_or(0_lu);
      bottom = bottom.value_or(0_lu);
    }
    if (!left && !right && staticRight)
    {
      right = containingBlockWidth - *staticRight;
    }
    if (!top && !bottom && staticBottom)
    {
      bottom = containingBlockHeight - *staticBottom;
    }
    // Filling its containing block, it goes between its insets, or from its static position, less its
    // margins.
    // @see https://drafts.csswg.org/css-position-3/#abspos-insets
    auto insetsAcross = left || right ? left.value_or(0_lu) + right.value_or(0_lu) : staticPosition.X();
    auto insetsDown = top || bottom ? top.value_or(0_lu) + bottom.value_or(0_lu) : staticPosition.Y();
    auto space = LayoutSize(containingBlockWidth - insetsAcross - margin.Left - margin.Right,
                            containingBlockHeight - insetsDown - margin.Top - margin.Bottom);
    _outOfFlowSpace.insert_or_assign(&box, space);

    // Between two insets, a border box of a given size leaves its auto margins what's left over, equal if
    // both are auto; they're 0 otherwise. Over-constrained, the inset on its containing block's end side
    // of the axis gives way, and so does the auto margin there, along its inline axis, if there's
    // nothing left for them.
    // @see https://drafts.csswg.org/css-position-3/#abspos-margins
    auto placeBetweenInsets = [&](LogicalBoxSide startSide, LogicalBoxSide endSide, LayoutUnit start,
                                  LayoutUnit end, LayoutUnit marginStart, LayoutUnit marginEnd,
                                  LayoutUnit size, LayoutUnit containingBlockExtent)
    {
      auto side = BlockLayoutPhysicalSide(BlockLayoutFlowWritingMode(box), startSide);
      auto startGivesWay =
        side == BlockLayoutPhysicalSide(containingWritingMode, LogicalBoxSide::BlockEnd)
        || side
             == BlockLayoutPhysicalSide(containingWritingMode, containingWritingMode.IsBidiLTR()
                                                                 ? LogicalBoxSide::LogicalRight
                                                                 : LogicalBoxSide::LogicalLeft);
      auto remaining = containingBlockExtent - start - end - size;
      auto startIsAuto = BlockLayoutMargin(box, startSide).IsAuto();
      auto endIsAuto = BlockLayoutMargin(box, endSide).IsAuto();
      if (startIsAuto && endIsAuto)
      {
        auto isInlineAxis =
          (side == BoxSide::Left || side == BoxSide::Right) == containingWritingMode.IsHorizontal();
        return remaining < 0 && isInlineAxis ? start + (startGivesWay ? remaining : 0_lu)
                                             : start + remaining / 2;
      }
      return startIsAuto || (startGivesWay && !endIsAuto) ? start + remaining - marginEnd
                                                          : start + marginStart;
    };

    // Horizontally: left + margin-left + border box + margin-right + right fill the containing block,
    // with what's auto solved for. An auto width shrinks to fit, or fills what's between left and right;
    // and left takes the static position if right is auto too.
    struct Horizontal
    {
      /// @brief Where its border box starts.
      LayoutUnit Left;

      /// @brief How wide what's inside its borders and padding is.
      LayoutUnit Width;
    };

    // Its scrollbars take room from the content width it's given, so an auto width makes room for them.
    // What's in it may take its width from its height, if that's definite before its content's laid out.
    auto scrollbars = ScrollbarSpace(box);
    auto knownContentHeight = Maybe<LayoutUnit> {};
    auto horizontalScrollbars = scrollbars.Left + scrollbars.Right;
    auto outerSizedByContent =
      std::exchange(_sizedByContent, Pair<const Box *, LayoutUnit> {&box, containingBlockWidth});
    auto restoreSizedByContent = MakeScopeExit([&] { _sizedByContent = outerSizedByContent; });
    auto contentIntrinsicWidths = [&]
    {
      return WithKnownHeights(box, {containingBlockHeight, knownContentHeight},
                              [&] { return ContentIntrinsicWidths(box); });
    };
    auto shrinkToFit = [&](LayoutUnit available)
    {
      auto intrinsic = contentIntrinsicWidths();
      return std::min(std::max(intrinsic.Minimum + horizontalScrollbars, available),
                      intrinsic.Maximum + horizontalScrollbars);
    };
    auto solveHorizontal = [&](Maybe<LayoutUnit> width) -> Horizontal
    {
      auto rest = containingBlockWidth - margin.Left - margin.Right - horizontalBorderAndPadding;
      if (left && width && right)
      {
        return {placeBetweenInsets(LogicalBoxSide::LogicalLeft, LogicalBoxSide::LogicalRight, *left, *right,
                                   margin.Left, margin.Right, *width + horizontalBorderAndPadding,
                                   containingBlockWidth),
                *width};
      }
      if (!left && !right)
      {
        return {staticPosition.X() + margin.Left, width ? *width : shrinkToFit(rest - staticPosition.X())};
      }
      auto usedWidth = width       ? *width
                       : !left     ? shrinkToFit(rest - *right)
                       : !right    ? shrinkToFit(rest - *left)
                       : fitsWidth ? shrinkToFit(rest - *left - *right)
                                   : std::max(0_lu, rest - *left - *right);
      return {(left ? *left : rest - *right - usedWidth) + margin.Left, usedWidth};
    };
    // Vertically, top takes the static position if bottom is auto too. A height that's given, rather than
    // filling what's between top and bottom, leaves auto margins what's left over.
    auto solveVertical = [&](LayoutUnit borderBoxHeight, bool isGiven)
    {
      if (top && bottom && isGiven)
      {
        return placeBetweenInsets(LogicalBoxSide::BlockStart, LogicalBoxSide::BlockEnd, *top, *bottom,
                                  margin.Top, margin.Bottom, borderBoxHeight, containingBlockHeight);
      }
      return top      ? *top + margin.Top
             : bottom ? containingBlockHeight - *bottom - margin.Bottom - borderBoxHeight
                      : staticPosition.Y() + margin.Top;
    };
    // A table is as wide as its columns want it to be in the space it has, and as high as its rows and
    // captions, which the insets never stretch, as the render tree has it; the insets place it.
    if (style.Display() == css::computed::Display::Table)
    {
      auto laidOutTable = LayoutTableBox(box, containingBlockWidth, containingBlockHeight, 0_lu, 0_lu, null);
      auto tableRect = laidOutTable.Fragment.BorderBoxRect;
      // Its size counts as given, so auto margins share what's left between its insets.
      laidOutTable.Fragment.BorderBoxRect =
        LayoutRect(solveHorizontal(tableRect.Width() - horizontalBorderAndPadding).Left,
                   solveVertical(tableRect.Height(), true), tableRect.Width(), tableRect.Height());
      if (alignment && isAlignedHere)
      {
        laidOutTable.Fragment.BorderBoxRect = alignment->Align(laidOutTable.Fragment.BorderBoxRect);
      }
      tableRect = laidOutTable.Fragment.BorderBoxRect;
      auto broken = LayoutOutOfFlowBoxInColumns(
        box, containingBlockWidth, tableRect.Y(), [&](LayoutUnit tableTop)
        { return LayoutTableBox(box, containingBlockWidth, containingBlockHeight, 0_lu, tableTop, null); });
      if (broken)
      {
        broken->BorderBoxRect.SetX(tableRect.X());
        return krys::move(*broken);
      }
      return krys::move(laidOutTable.Fragment);
    }

    // A replaced box's width and height are its replaced size's, as if specified.
    // @see https://www.w3.org/TR/CSS2/visudet.html#abs-replaced-width
    auto replacedSize =
      box.IsReplacedBox()
        ? Maybe<LayoutSize>(
            ReplacedBoxSizer(box,
                             ReplacedSizeBasisOf(box, containingBlockWidth, containingBlockHeight, edges),
                             edges, _tree.MissingImage(box))
              .UsedSize())
        : null;
    // With a ratio, an auto width comes from a specified height, or from top and bottom unless left and
    // right size it too; an auto height otherwise comes from the width, even between top and bottom, as
    // the render tree has it, and so does its content's.
    // @see https://drafts.csswg.org/css-sizing-4/#aspect-ratio
    auto aspectRatio = replacedSize ? null : BlockLayoutAspectRatioOf(box, edges);
    auto isContentHeight = BlockLayoutIsContentSize(style.LogicalHeight());
    auto heightFromRatio =
      aspectRatio
      && (isContentHeight || (style.LogicalHeight().IsAuto() && !(top && bottom && !(left && right))));

    // Vertically the same as horizontally, except that an auto height is the content's, and top takes the
    // static position if bottom is auto too. Given top and bottom, an auto height fills what's between,
    // within min and max.
    auto heightFromStyle = [&](const auto &size)
    {
      return ContentHeightFromStyle(box, size, containingBlockHeight, edges);
    };
    auto minHeight = heightFromStyle(style.LogicalMinHeight());
    auto maxHeight = heightFromStyle(style.LogicalMaxHeight());
    auto height =
      replacedSize ? Maybe<LayoutUnit>(replacedSize->Height()) : heightFromStyle(style.LogicalHeight());
    auto contentHeight = Maybe<LayoutUnit> {};
    auto fillsHeight = false;
    if (replacedSize)
    {
      contentHeight = height;
    }
    else if (height)
    {
      height = BlockLayoutClamp(*height, minHeight, maxHeight);
      contentHeight = height;
    }
    else if (top && bottom && !heightFromRatio && !isContentHeight && !fitsHeight)
    {
      fillsHeight = true;
      contentHeight =
        BlockLayoutClamp(std::max(0_lu, space.Height() - verticalBorderAndPadding), minHeight, maxHeight);
    }
    if (contentHeight)
    {
      knownContentHeight = std::max(0_lu, *contentHeight - scrollbars.Top - scrollbars.Bottom);
    }

    auto widthFromRatio = Maybe<LayoutUnit> {};
    if (aspectRatio && style.LogicalWidth().IsAuto() && contentHeight)
    {
      widthFromRatio = std::max(0_lu, aspectRatio->WidthFor(*contentHeight + verticalBorderAndPadding)
                                        - horizontalBorderAndPadding);
    }
    // An intrinsic sizing keyword's width has what the insets, or the static position, leave of the
    // containing block available.
    auto widthFromStyle = [&](const auto &size) -> Maybe<LayoutUnit>
    {
      auto width = BlockLayoutContentSize(size, containingBlockWidth, horizontalBorderAndPadding, style);
      if (width || replacedSize)
      {
        return width;
      }
      auto available = space.Width() - horizontalBorderAndPadding - horizontalScrollbars;
      auto keywordWidth = WithKnownHeights(box, {containingBlockHeight, knownContentHeight},
                                           [&] { return IntrinsicKeywordWidth(box, size, available); });
      return keywordWidth ? Maybe<LayoutUnit>(*keywordWidth + horizontalScrollbars) : null;
    };
    auto horizontal = solveHorizontal(replacedSize     ? Maybe<LayoutUnit>(replacedSize->Width())
                                      : widthFromRatio ? widthFromRatio
                                                       : widthFromStyle(style.LogicalWidth()));
    // A height from the ratio carries the height's limits to the width's.
    auto transferredWidths =
      heightFromRatio
        ? TransferredAspectRatioLimits(*aspectRatio, minHeight, maxHeight, verticalBorderAndPadding, true)
        : BlockLayoutSizeLimits {};
    if (transferredWidths.Maximum != LayoutUnit::Max())
    {
      if (auto maximum = std::max(0_lu, transferredWidths.Maximum - horizontalBorderAndPadding);
          horizontal.Width > maximum)
      {
        horizontal = solveHorizontal(maximum);
      }
    }
    if (auto maximum = widthFromStyle(style.LogicalMaxWidth()); maximum && horizontal.Width > *maximum)
    {
      horizontal = solveHorizontal(maximum);
    }
    if (auto minimum = widthFromStyle(style.LogicalMinWidth()); minimum && horizontal.Width < *minimum)
    {
      horizontal = solveHorizontal(minimum);
    }
    // A width from the ratio is at least the content's minimum, with an auto min width; one carried from
    // the height's minimum is a minimum too.
    auto ratioMinimum =
      transferredWidths.Minimum > 0
        ? Maybe<LayoutUnit>(std::max(0_lu, transferredWidths.Minimum - horizontalBorderAndPadding))
        : null;
    if ((widthFromRatio || (aspectRatio && contentHeight && BlockLayoutIsContentSize(style.LogicalWidth())))
        && style.LogicalMinWidth().IsAuto()
        && BlockLayoutInlineOverflow(style) == css::computed::Overflow::Visible)
    {
      ratioMinimum = contentIntrinsicWidths().Minimum;
    }
    if (ratioMinimum && horizontal.Width < *ratioMinimum)
    {
      horizontal = solveHorizontal(ratioMinimum);
    }

    // It establishes a block formatting context, or is replaced, so it places no floats in its parent's.
    auto unusedFloats = CreateBlockLayoutFloats(BlockFormattingContextRootOf(box));
    auto layOut = [&](Maybe<LayoutUnit> usedHeight)
    {
      return LayoutBlockBox(box,
                            {.ContainingBlockWidth = containingBlockWidth,
                             .ContainingBlockHeight = containingBlockHeight,
                             .ContentWidth = horizontal.Width,
                             .ContentHeight = usedHeight},
                            unusedFloats);
    };
    // A limit that's its content's height applies once that's known, to what it fills too.
    auto minIsContentHeight = !replacedSize && BlockLayoutIsContentSize(style.LogicalMinHeight());
    auto maxIsContentHeight = !replacedSize && BlockLayoutIsContentSize(style.LogicalMaxHeight());
    auto isLimitedByContent = minIsContentHeight || maxIsContentHeight;
    auto laidOut = layOut(isLimitedByContent ? null : contentHeight);
    if (isLimitedByContent && fillsHeight)
    {
      auto content = laidOut.Fragment.BorderBoxRect.Height() - verticalBorderAndPadding;
      contentHeight =
        BlockLayoutClamp(*contentHeight, minIsContentHeight ? Maybe<LayoutUnit>(content) : minHeight,
                         maxIsContentHeight ? Maybe<LayoutUnit>(content) : maxHeight);
      laidOut = layOut(contentHeight);
    }
    // Its height counts as given if a limit keeps it from filling what's between top and bottom.
    if (fillsHeight && *contentHeight != std::max(0_lu, space.Height() - verticalBorderAndPadding))
    {
      height = contentHeight;
    }
    // Given or taken an auto scrollbar, it's sized again for it, once.
    if (ScrollbarSpace(box) != scrollbars && !_outOfFlowScrollbarRelayouts.contains(&box))
    {
      _outOfFlowScrollbarRelayouts.insert(&box);
      auto relaidOut = LayoutOutOfFlowBoxInOwnWritingMode(box, containingBlockSize, staticPosition,
                                                          staticRight, staticBottom, stretchesHorizontally,
                                                          stretchesVertically, alignment, isAlignedHere);
      _outOfFlowScrollbarRelayouts.erase(&box);
      return relaidOut;
    }
    auto borderBoxSize = laidOut.Fragment.BorderBoxRect.Size();
    laidOut.Fragment.BorderBoxRect =
      LayoutRect(horizontal.Left, solveVertical(borderBoxSize.Height(), height || isContentHeight),
                 borderBoxSize.Width(), borderBoxSize.Height());
    if (alignment && isAlignedHere)
    {
      laidOut.Fragment.BorderBoxRect = alignment->Align(laidOut.Fragment.BorderBoxRect);
      horizontal.Left = laidOut.Fragment.BorderBoxRect.X();
    }
    auto broken = LayoutOutOfFlowBoxInColumns(
      box, containingBlockWidth, laidOut.Fragment.BorderBoxRect.Y(),
      [&](LayoutUnit flowTop)
      {
        return LayoutBlockBox(box,
                              {.ContainingBlockWidth = containingBlockWidth,
                               .ContainingBlockHeight = containingBlockHeight,
                               .Top = flowTop,
                               .ContentWidth = horizontal.Width,
                               .ContentHeight = isLimitedByContent && !fillsHeight ? null : contentHeight},
                              unusedFloats);
      });
    if (broken)
    {
      broken->BorderBoxRect.SetX(horizontal.Left);
      return krys::move(*broken);
    }
    return krys::move(laidOut.Fragment);
  }
}
