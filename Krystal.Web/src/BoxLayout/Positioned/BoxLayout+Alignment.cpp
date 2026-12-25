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

#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Positioned/RelativePosition.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/CSS/AnchorPosition/DefaultAnchor.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Used/PositionArea.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"

#include <algorithm>

namespace krys::web::layout
{
  LayoutRect BoxLayout::RectInParent(const BoxFragment &fragment, const LayoutRect &rect) noexcept
  {
    const auto &box = *fragment.GeneratingBox;
    auto writingMode = box.Style().GetWritingMode();
    auto parentWritingMode = BlockLayoutParentWritingMode(box);
    auto size = fragment.BorderBoxRect.Size();
    auto ownSize = writingMode.IsVertical() == parentWritingMode.IsVertical() ? size : size.TransposedSize();
    auto inParent = BlockLayoutRectInFlow(rect, writingMode, parentWritingMode, ownSize);
    inParent.MoveBy(fragment.BorderBoxRect.Location());
    return inParent;
  }

  LayoutRect BoxLayout::RectFromParent(const BoxFragment &fragment, LayoutRect rect) noexcept
  {
    const auto &box = *fragment.GeneratingBox;
    rect.MoveBy(-fragment.BorderBoxRect.Location());
    return BlockLayoutRectInFlow(rect, BlockLayoutParentWritingMode(box), box.Style().GetWritingMode(),
                                 fragment.BorderBoxRect.Size());
  }

  Maybe<LayoutRect> BoxLayout::BoundsOfElementIn(const BoxFragment &fragment, LayoutPoint offset,
                                                 const web::Element &element) const noexcept
  {
    auto bounds = Maybe<LayoutRect> {};
    auto add = [&](Maybe<LayoutRect> rect)
    {
      if (rect && bounds)
      {
        auto left = std::min(bounds->X(), rect->X());
        auto top = std::min(bounds->Y(), rect->Y());
        bounds = LayoutRect(left, top, std::max(bounds->MaxX(), rect->MaxX()) - left,
                            std::max(bounds->MaxY(), rect->MaxY()) - top);
      }
      else if (rect)
      {
        bounds = rect;
      }
    };
    auto isOfElement = [&](const Box &box)
    {
      const auto *elementBox = DynamicDowncast<ElementBox>(box);
      return elementBox && !elementBox->IsAnonymous() && _tree.GeneratingElement(*elementBox) == &element;
    };
    for (const auto &line : fragment.Lines)
    {
      for (const auto &item : line.Items)
      {
        if (item.GeneratingBox->IsInlineBox() && isOfElement(*item.GeneratingBox))
        {
          auto rect = item.Rect;
          rect.MoveBy(offset);
          add(rect);
        }
      }
    }
    for (const auto &child : fragment.Children)
    {
      auto rect = child.BorderBoxRect;
      if (!isOfElement(*child.GeneratingBox))
      {
        // What's in it is in its own writing mode.
        auto within = BoundsOfElementIn(child, LayoutPoint {}, element);
        if (!within)
        {
          continue;
        }
        rect = RectInParent(child, *within);
      }
      rect.MoveBy(offset);
      add(rect);
    }
    return bounds;
  }

  LayoutRange BoxLayout::PositionAreaRange(LayoutRange range, LayoutRange anchor,
                                           css::computed::PositionAreaTrack track) noexcept
  {
    switch (track)
    {
      case css::computed::PositionAreaTrack::Start: range.ShiftMaxEdgeTo(anchor.Min()); break;
      case css::computed::PositionAreaTrack::SpanStart:
        range.ShiftMaxEdgeTo(anchor.Max());
        range.CapMinEdgeTo(anchor.Min());
        break;
      case css::computed::PositionAreaTrack::End: range.ShiftMinEdgeTo(anchor.Max()); break;
      case css::computed::PositionAreaTrack::SpanEnd:
        range.ShiftMinEdgeTo(anchor.Min());
        range.FloorMaxEdgeTo(anchor.Max());
        break;
      case css::computed::PositionAreaTrack::Center: return anchor;
      case css::computed::PositionAreaTrack::SpanAll:
        range.CapMinEdgeTo(anchor.Min());
        range.FloorMaxEdgeTo(anchor.Max());
        break;
    }
    return range;
  }

  Maybe<BoxLayout::OutOfFlowAlignment> BoxLayout::OutOfFlowAlignmentOf(const ElementBox &containingBlock,
                                                                       const BoxFragment &fragment,
                                                                       const ElementBox &box,
                                                                       const LayoutRect &paddingBox,
                                                                       LayoutRect &area) const noexcept
  {
    const auto &style = box.Style();
    auto isViewport = containingBlock.IsInitialContainingBlock();
    auto isFixed = style.Position() == css::computed::PositionType::Fixed;
    auto writingMode = isViewport ? _rootWritingMode : containingBlock.Style().GetWritingMode();
    auto ownWritingMode = style.GetWritingMode();
    // Each axis on its own, by physical edges.
    auto contextOf = [&](bool isHorizontal)
    {
      return css::used::SelfAlignmentContext {
        isHorizontal == writingMode.IsHorizontal() ? LogicalBoxAxis::Inline : LogicalBoxAxis::Block,
        writingMode, ownWritingMode};
    };
    auto alignmentOf = [&](bool isHorizontal)
    {
      auto context = contextOf(isHorizontal);
      return context.ContainerAxis == LogicalBoxAxis::Inline
               ? css::ToUsed<css::used::SelfAlignment>(style.JustifySelf(), css::used::SelfPosition::Normal,
                                                       context)
               : css::ToUsed<css::used::SelfAlignment>(style.AlignSelf(), css::used::SelfPosition::Normal,
                                                       context);
    };
    auto horizontal = alignmentOf(true);
    auto vertical = alignmentOf(false);

    auto positionArea = style.PositionArea().TryValue();
    auto anchor = Maybe<LayoutRect> {};
    if (positionArea || horizontal.Position() == css::used::SelfPosition::AnchorCenter
        || vertical.Position() == css::used::SelfPosition::AnchorCenter)
    {
      const auto *element = _tree.GeneratingElement(box);
      if (const auto *anchorElement = element ? css::DefaultAnchorElementFor(*element, style) : nullptr)
      {
        anchor = BoundsOfElementIn(fragment, LayoutPoint {}, *anchorElement);
      }
    }

    // The edges are physical from here on.
    auto size = LayoutSize(paddingBox.MaxX(), paddingBox.MaxY());
    auto physicalSize = writingMode.IsVertical() ? size.TransposedSize() : size;
    auto physical = [=](const LayoutRect &rect)
    {
      return BlockLayoutPhysicalRect(rect, writingMode, physicalSize);
    };
    auto rangeOf = [](const LayoutRect &rect, bool isHorizontal)
    {
      auto range = LayoutRange {};
      range.Set(isHorizontal ? rect.X() : rect.Y(), isHorizontal ? rect.Width() : rect.Height());
      return range;
    };
    auto startsAtMinimum = [=](bool isHorizontal)
    {
      return isHorizontal ? writingMode.IsAnyLeftToRight() : writingMode.IsAnyTopToBottom();
    };
    // The viewport's range with what can be scrolled to.
    // FIXME: Other scroll containers' are as large as what's in them too.
    auto expandedToScrolled = [&](LayoutRange range, bool isHorizontal)
    {
      for (const auto &child : fragment.Children)
      {
        if (child.GeneratingBox->IsOutOfFlowPositioned())
        {
          continue;
        }
        auto isAcross = isHorizontal == writingMode.IsHorizontal();
        auto margins =
          isAcross ? child.Margin.Left() + child.Margin.Right() : child.Margin.Top() + child.Margin.Bottom();
        auto outerSize =
          (isAcross ? child.BorderBoxRect.Width() : child.BorderBoxRect.Height()) + std::max(margins, 0_lu);
        if (startsAtMinimum(isHorizontal))
        {
          range.FloorSizeFromMinEdge(outerSize);
        }
        else
        {
          range.FloorSizeFromMaxEdge(outerSize);
        }
      }
      return range;
    };
    auto usedArea = Maybe<css::used::PositionArea> {};
    if (anchor && positionArea)
    {
      usedArea = css::ToUsed<css::used::PositionArea>(
        *positionArea, css::used::PositionAreaContext {writingMode, ownWritingMode});
      auto areaRange = [&](bool isHorizontal)
      {
        auto range = rangeOf(physical(area), isHorizontal);
        if (isViewport && !isFixed)
        {
          range = expandedToScrolled(range, isHorizontal);
        }
        auto track = usedArea->Track(isHorizontal ? BoxAxis::Horizontal : BoxAxis::Vertical);
        if (isHorizontal && writingMode.IsVertical() && writingMode.IsBlockFlipped())
        {
          // It's from where the containing block's blocks start.
          using enum css::computed::PositionAreaTrack;
          track = track == Start       ? End
                  : track == End       ? Start
                  : track == SpanStart ? SpanEnd
                  : track == SpanEnd   ? SpanStart
                                       : track;
        }
        return PositionAreaRange(range, rangeOf(physical(*anchor), isHorizontal), track);
      };
      auto across = areaRange(true);
      auto down = areaRange(false);
      area = BlockLayoutLogicalRect(LayoutRect(across.Min(), down.Min(), across.Size(), down.Size()),
                                    writingMode, physicalSize);
    }

    // Without an anchor, it's aligned between two insets, unless auto margins take up what's left.
    auto isAnchoredAlong = [&](bool isHorizontal)
    {
      return anchor
             && (usedArea
                 || (isHorizontal ? horizontal : vertical).Position()
                      == css::used::SelfPosition::AnchorCenter);
    };
    auto isAligned = [&](bool isHorizontal)
    {
      auto position = (isHorizontal ? horizontal : vertical).Position();
      return isAnchoredAlong(isHorizontal)
             || (position != css::used::SelfPosition::Normal
                 && !(isHorizontal ? style.Left() : style.Top()).IsAuto()
                 && !(isHorizontal ? style.Right() : style.Bottom()).IsAuto()
                 && !(isHorizontal ? style.MarginLeft() : style.MarginTop()).IsAuto()
                 && !(isHorizontal ? style.MarginRight() : style.MarginBottom()).IsAuto());
    };
    if (!isAligned(true) && !isAligned(false))
    {
      return null;
    }
    auto fits = [&](bool isHorizontal)
    {
      auto position = (isHorizontal ? horizontal : vertical).Position();
      return isAligned(isHorizontal) && position != css::used::SelfPosition::Stretch
             && (position != css::used::SelfPosition::Normal || usedArea);
    };

    auto parentWritingMode = BlockLayoutParentWritingMode(box);
    auto physicalArea = physical(area);
    auto physicalPaddingBox = physical(paddingBox);
    auto physicalAnchor = anchor ? Maybe<LayoutRect>(physical(*anchor)) : null;
    auto marginBasis = area.Width();
    auto canScroll = containingBlock.IsScrollContainer() || (isViewport && !isFixed);
    // What's in the page can take what's fixed beyond the viewport.
    auto limitsAcross = rangeOf(physicalPaddingBox, true);
    auto limitsDown = rangeOf(physicalPaddingBox, false);
    if (anchor && isViewport && isFixed)
    {
      limitsAcross = expandedToScrolled(limitsAcross, true);
      limitsDown = expandedToScrolled(limitsDown, false);
    }
    auto place = [=, &style](bool isHorizontal, LayoutUnit itemSize) -> LayoutUnit
    {
      auto alignment = isHorizontal ? horizontal : vertical;
      auto zoom = style.UsedZoomForLength();
      auto between = rangeOf(physicalArea, isHorizontal);
      auto basis = between.Size();
      auto insetBefore = isHorizontal ? BlockLayoutInset(style.Left(), basis, style)
                                      : BlockLayoutInset(style.Top(), basis, style);
      auto insetAfter = isHorizontal ? BlockLayoutInset(style.Right(), basis, style)
                                     : BlockLayoutInset(style.Bottom(), basis, style);
      between.ShiftMinEdgeBy(insetBefore.value_or(0_lu));
      between.ShiftMaxEdgeBy(-insetAfter.value_or(0_lu));
      auto marginBefore = css::ToUsedKeywordsAsZero<LayoutUnit>(
        isHorizontal ? style.MarginLeft() : style.MarginTop(), marginBasis, zoom);
      auto marginAfter = css::ToUsedKeywordsAsZero<LayoutUnit>(
        isHorizontal ? style.MarginRight() : style.MarginBottom(), marginBasis, zoom);
      auto outerSize = marginBefore + itemSize + marginAfter;
      auto space = between.Size() - outerSize;
      auto start = between.Min() + marginBefore;
      if (alignment.IsNormal() && insetBefore.has_value() != insetAfter.has_value())
      {
        return start + (insetBefore ? 0_lu : space);
      }

      auto position = alignment.Position();
      if (position == css::used::SelfPosition::Normal && usedArea)
      {
        position = usedArea->DefaultAlignment(isHorizontal ? BoxAxis::Horizontal : BoxAxis::Vertical);
      }
      if (position == css::used::SelfPosition::AnchorCenter && !physicalAnchor)
      {
        position = css::used::SelfPosition::Center;
      }
      auto startIsMinimum = startsAtMinimum(isHorizontal);
      auto overflow = alignment.Overflow();
      if (space < 0 && overflow == css::used::OverflowAlignment::Safe)
      {
        return start + (startIsMinimum ? 0_lu : space);
      }
      auto shift = 0_lu;
      if (position == css::used::SelfPosition::AnchorCenter)
      {
        auto anchorRange = rangeOf(*physicalAnchor, isHorizontal);
        shift = anchorRange.Min() + (anchorRange.Size() - outerSize) / 2 - between.Min();
        if (overflow == css::used::OverflowAlignment::Safe)
        {
          shift = startIsMinimum ? std::max(shift, 0_lu) : std::min(shift, space);
        }
        else if (space >= 0 && overflow == css::used::OverflowAlignment::Default)
        {
          shift = std::clamp(shift, 0_lu, space);
        }
      }
      else
      {
        auto context = css::used::SelfAlignmentContext {
          isHorizontal == writingMode.IsHorizontal() ? LogicalBoxAxis::Inline : LogicalBoxAxis::Block,
          writingMode, ownWritingMode};
        auto fromStart = css::used::SelfAlignment::AdjustmentFromStartEdge(space, position, context);
        shift = startIsMinimum ? fromStart : space - fromStart;
      }
      if (space < 0 && position != css::used::SelfPosition::Normal
          && overflow == css::used::OverflowAlignment::Default)
      {
        // It may overflow, but stays in its containing block if it fits, and at its start if not.
        // @see https://drafts.csswg.org/css-align-3/#auto-safety-position
        auto limits = isHorizontal ? limitsAcross : limitsDown;
        auto minimum = std::min(limits.Min(), between.Min()) - between.Min();
        auto maximum = std::max(limits.Max(), between.Max()) - between.Min() - outerSize;
        if (startIsMinimum)
        {
          shift = canScroll ? shift : std::min(shift, maximum);
          shift = std::max(shift, minimum);
        }
        else
        {
          shift = canScroll ? shift : std::max(shift, minimum);
          shift = std::min(shift, maximum);
        }
      }
      return start + shift;
    };
    auto result =
      OutOfFlowAlignment {isAnchoredAlong(true), isAnchoredAlong(false), fits(true), fits(false), {}};
    auto areaInFlow = area;
    result.Align =
      [=, alignsAcross = isAligned(true), alignsDown = isAligned(false)](const LayoutRect &borderBox)
    {
      auto parentAreaSize = parentWritingMode.IsVertical() == writingMode.IsVertical()
                              ? areaInFlow.Size()
                              : areaInFlow.Size().TransposedSize();
      auto rect = BlockLayoutRectInFlow(borderBox, parentWritingMode, writingMode, parentAreaSize);
      rect.MoveBy(areaInFlow.Location());
      rect = physical(rect);
      if (alignsAcross)
      {
        rect.SetX(place(true, rect.Width()));
      }
      if (alignsDown)
      {
        rect.SetY(place(false, rect.Height()));
      }
      rect = BlockLayoutLogicalRect(rect, writingMode, physicalSize);
      rect.Move(-areaInFlow.X(), -areaInFlow.Y());
      return BlockLayoutRectInFlow(rect, writingMode, parentWritingMode, areaInFlow.Size());
    };
    return result;
  }
}
