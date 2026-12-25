/*
 * Copyright (C) 2011 Google Inc. All rights reserved.
 * Copyright (C) 2025 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 *     * Redistributions of source code must retain the above copyright
 * notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above
 * copyright notice, this list of conditions and the following disclaimer
 * in the documentation and/or other materials provided with the
 * distribution.
 *     * Neither the name of Google Inc. nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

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

#include "Krystal.Web/Layout/FormattingContexts/Block/BlockLayout.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Grid/GridTrackSizer.hpp"

#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web/CSS/Align/Used/ContentAlignment.hpp"
#include "Krystal.Web/CSS/Align/Used/SelfAlignment.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/CSS/AnchorPosition/DefaultAnchor.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Used/PositionArea.hpp"
#include "Krystal.Web/CSS/Backgrounds/Computed/BackgroundsQueries.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Contain/Used/Contain.hpp"
#include "Krystal.Web/CSS/Contain/Used/Containment.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStyleType.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/MulticolQueries.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/OverflowQueries.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarsQueries.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarWidth.hpp"
#include "Krystal.Web/CSS/Tables/Computed/TablesQueries.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"
#include "Krystal.Web/HTML/Elements/HTMLButtonElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFieldSetElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFormControlElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLLegendElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOutputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTableCellElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTableColElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTableElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextAreaElement.hpp"
#include "Krystal.Web/HTML/Forms/ShadowControlParts/TextControlInnerElements.hpp"
#include "Krystal.Web/Layout/Floats/FloatingContext.hpp"
#include "Krystal.Web/Layout/Floats/FloatShape.hpp"
#include "Krystal.Web/Layout/Floats/PlacedFloats.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Block/BlockLayoutState.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Block/ColumnFlow.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Block/ColumnFragments.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Block/FileInputLayout.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Block/ListBoxLayout.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Block/MenuListLayout.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Block/SliderLayout.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Block/TextControlLayout.hpp"
#include "Krystal.Web/Layout/FormattingContexts/FormattingContext.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Inline/InlineContentCache.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Inline/InlineFormattingConstraints.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Inline/InlineFormattingContext.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Inline/InlineFormattingUtils.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Math/MathLayout.hpp"
#include "Krystal.Web/Layout/FormattingContexts/SVG/SVGLayout.hpp"
#include "Krystal.Web/Layout/Integration/LayoutIntegrationFormattingContextLayout.hpp"
#include "Krystal.Web/Layout/LayoutState.hpp"
#include "Krystal.Web/Layout/LayoutTree/BoxTree.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutBoxGeometry.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutBoxInlines.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutElementBox.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/MathML/Elements/MathMLElement.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarTheme.hpp"
#include "Krystal.Web/Rendering/RenderTheme.hpp"
#include "Krystal.Web/Rendering/Selection/CaretRectComputation.hpp"
#include "Krystal.Web/Rendering/Tables/CollapsedBorder.hpp"
#include <algorithm>
#include <ranges>
#include <utility>

namespace krys::web::layout
{
  namespace
  {
    // Block layout works in each box's logical coordinates, as the inline formatting context and floats do:
    // x runs along the inline axis from its line-left end (the left, or in vertical writing modes the top,
    // but in `sideways-lr` the bottom), y along the block axis from its start, a width is an inline size and
    // a height a block size. Edges' left and right are the line-left and line-right sides, their top and
    // bottom the block start and end. Fragments are turned into physical coordinates once they're all laid
    // out.

    /// @brief A box's edges on its logical sides: top and bottom its block start and end, left and right its
    /// line-left and line-right.
    struct BlockLayoutEdges
    {
      LayoutUnit Top;
      LayoutUnit Right;
      LayoutUnit Bottom;
      LayoutUnit Left;

      KRYS_NODISCARD bool operator==(const BlockLayoutEdges &) const noexcept = default;
    };

    /// @brief The physical side of logical side @p side in writing mode @p writingMode, where the logical
    /// left and right are the line-left and line-right.
    KRYS_NODISCARD BoxSide BlockLayoutPhysicalSide(WritingMode writingMode, LogicalBoxSide side) noexcept
    {
      if (!writingMode.IsLogicalLeftLineLeft())
      {
        if (side == LogicalBoxSide::LogicalLeft)
        {
          side = LogicalBoxSide::LogicalRight;
        }
        else if (side == LogicalBoxSide::LogicalRight)
        {
          side = LogicalBoxSide::LogicalLeft;
        }
      }
      return MapSideLogicalToPhysical(writingMode, side);
    }

    /// @brief The logical sides of physical edges @p physical in writing mode @p writingMode.
    KRYS_NODISCARD BlockLayoutEdges BlockLayoutLogicalEdges(const BlockLayoutEdges &physical,
                                                            WritingMode writingMode) noexcept
    {
      auto side = [&](LogicalBoxSide logicalSide)
      {
        switch (BlockLayoutPhysicalSide(writingMode, logicalSide))
        {
          case BoxSide::Top:    return physical.Top;
          case BoxSide::Right:  return physical.Right;
          case BoxSide::Bottom: return physical.Bottom;
          case BoxSide::Left:   return physical.Left;
        }
        return 0_lu;
      };
      return {side(LogicalBoxSide::BlockStart), side(LogicalBoxSide::LogicalRight),
              side(LogicalBoxSide::BlockEnd), side(LogicalBoxSide::LogicalLeft)};
    }

    /// @brief @p rect, in the logical coordinates of a box in writing mode @p writingMode whose border box is
    /// @p physicalSize, in physical coordinates.
    KRYS_NODISCARD LayoutRect BlockLayoutPhysicalRect(const LayoutRect &rect, WritingMode writingMode,
                                                      LayoutSize physicalSize) noexcept
    {
      if (writingMode.IsHorizontal())
      {
        return writingMode.IsBlockFlipped()
                 ? LayoutRect(rect.X(), physicalSize.Height() - rect.MaxY(), rect.Width(), rect.Height())
                 : rect;
      }
      auto x = writingMode.IsBlockFlipped() ? physicalSize.Width() - rect.MaxY() : rect.Y();
      auto y = writingMode.IsLogicalLeftLineLeft() ? rect.X() : physicalSize.Height() - rect.MaxX();
      return LayoutRect(x, y, rect.Height(), rect.Width());
    }

    /// @brief @p rect, in physical coordinates within a box in writing mode @p writingMode whose border box
    /// is
    /// @p physicalSize, in the box's logical coordinates.
    KRYS_NODISCARD LayoutRect BlockLayoutLogicalRect(const LayoutRect &rect, WritingMode writingMode,
                                                     LayoutSize physicalSize) noexcept
    {
      if (writingMode.IsHorizontal())
      {
        return writingMode.IsBlockFlipped()
                 ? LayoutRect(rect.X(), physicalSize.Height() - rect.MaxY(), rect.Width(), rect.Height())
                 : rect;
      }
      auto x = writingMode.IsLogicalLeftLineLeft() ? rect.Y() : physicalSize.Height() - rect.MaxY();
      auto y = writingMode.IsBlockFlipped() ? physicalSize.Width() - rect.MaxX() : rect.X();
      return LayoutRect(x, y, rect.Height(), rect.Width());
    }

    /// @brief @p rect, in the logical coordinates of a box in writing mode @p writingMode whose border box is
    /// @p size there, in those of the flow it's in, in writing mode @p flowWritingMode.
    KRYS_NODISCARD LayoutRect BlockLayoutRectInFlow(const LayoutRect &rect, WritingMode writingMode,
                                                    WritingMode flowWritingMode, LayoutSize size) noexcept
    {
      if (writingMode == flowWritingMode)
      {
        return rect;
      }
      auto physicalSize = writingMode.IsVertical() ? size.TransposedSize() : size;
      return BlockLayoutLogicalRect(BlockLayoutPhysicalRect(rect, writingMode, physicalSize), flowWritingMode,
                                    physicalSize);
    }

    /// @brief The physical sides of edges @p logical on the logical sides of writing mode @p writingMode.
    KRYS_NODISCARD RectEdges<LayoutUnit> BlockLayoutPhysicalEdges(const RectEdges<LayoutUnit> &logical,
                                                                  WritingMode writingMode) noexcept
    {
      auto physical = RectEdges<LayoutUnit> {};
      physical[BlockLayoutPhysicalSide(writingMode, LogicalBoxSide::BlockStart)] = logical.Top();
      physical[BlockLayoutPhysicalSide(writingMode, LogicalBoxSide::LogicalRight)] = logical.Right();
      physical[BlockLayoutPhysicalSide(writingMode, LogicalBoxSide::BlockEnd)] = logical.Bottom();
      physical[BlockLayoutPhysicalSide(writingMode, LogicalBoxSide::LogicalLeft)] = logical.Left();
      return physical;
    }

    /// @brief The writing mode of the coordinates @p box's border box is in: its parent's (the root element's
    /// own, as the initial containing block's is).
    KRYS_NODISCARD WritingMode BlockLayoutParentWritingMode(const Box &box) noexcept
    {
      const auto &parent = box.Parent();
      return Is<InitialContainingBlock>(parent) ? box.Style().GetWritingMode()
                                                : parent.Style().GetWritingMode();
    }

    /// @brief The writing mode @p box is laid out in: its parent's, which its margins and insets follow (the
    /// root element's own, as the initial containing block's is). An absolutely positioned box whose writing
    /// mode is perpendicular to its parent's is placed in its own.
    /// @see https://drafts.csswg.org/css-position-3/#abspos-layout
    KRYS_NODISCARD WritingMode BlockLayoutFlowWritingMode(const Box &box) noexcept
    {
      const auto &parent = box.Parent();
      auto writingMode = box.Style().GetWritingMode();
      if (Is<InitialContainingBlock>(parent))
      {
        return writingMode;
      }
      auto parentWritingMode = parent.Style().GetWritingMode();
      return box.IsOutOfFlowPositioned() && writingMode.IsVertical() != parentWritingMode.IsVertical()
               ? writingMode
               : parentWritingMode;
    }

    /// @brief Turns what's in @p fragment, laid out in the logical coordinates of writing mode
    /// @p writingMode, and its children, into physical coordinates, its own border box being physical
    /// already.
    void ConvertBlockLayoutFragmentToPhysical(BoxFragment &fragment, WritingMode writingMode) noexcept
    {
      auto size = fragment.BorderBoxRect.Size();
      auto physical = [&](const LayoutRect &rect)
      {
        return BlockLayoutPhysicalRect(rect, writingMode, size);
      };
      fragment.ContentBoxRect = physical(fragment.ContentBoxRect);
      if (fragment.Unbroken)
      {
        fragment.Unbroken->BorderBox = physical(fragment.Unbroken->BorderBox);
        fragment.Unbroken->ContentBox = physical(fragment.Unbroken->ContentBox);
      }
      fragment.ScrollableOverflow = physical(fragment.ScrollableOverflow);
      if (fragment.DecorationRect)
      {
        fragment.DecorationRect = physical(*fragment.DecorationRect);
      }
      if (fragment.LegendGap)
      {
        fragment.LegendGap = physical(*fragment.LegendGap);
      }
      fragment.LegendSpace = BlockLayoutPhysicalEdges(fragment.LegendSpace, writingMode);
      if (fragment.CollapsedBorder)
      {
        fragment.CollapsedBorder = BlockLayoutPhysicalEdges(*fragment.CollapsedBorder, writingMode);
      }
      fragment.ScrollbarSpace = BlockLayoutPhysicalEdges(fragment.ScrollbarSpace, writingMode);
      if (fragment.CellsBackgroundRect)
      {
        fragment.CellsBackgroundRect = physical(*fragment.CellsBackgroundRect);
      }
      for (auto &column : fragment.TableColumns)
      {
        column.Rect = physical(column.Rect);
      }
      for (auto &line : fragment.CollapsedBorders)
      {
        line.Rect = physical(line.Rect);
        auto logicalSide = line.Side == BoxSide::Top      ? LogicalBoxSide::BlockStart
                           : line.Side == BoxSide::Right  ? LogicalBoxSide::LogicalRight
                           : line.Side == BoxSide::Bottom ? LogicalBoxSide::BlockEnd
                                                          : LogicalBoxSide::LogicalLeft;
        line.Side = BlockLayoutPhysicalSide(writingMode, logicalSide);
      }
      for (auto &line : fragment.Lines)
      {
        auto content =
          physical(LayoutRect(0_lu, line.ContentTop, 0_lu, line.ContentBottom - line.ContentTop));
        line.ContentTop = writingMode.IsVertical() ? content.X() : content.Y();
        line.ContentBottom = writingMode.IsVertical() ? content.MaxX() : content.MaxY();
        line.LineBoxRect = physical(line.LineBoxRect);
        line.RootInlineBoxRect = physical(line.RootInlineBoxRect);
        line.ScrollableOverflow = physical(line.ScrollableOverflow);
        if (line.EllipsisRect)
        {
          line.EllipsisRect = physical(*line.EllipsisRect);
        }
        for (auto &item : line.Items)
        {
          // Text is painted from where it is between layout units, as the render tree paints it from its
          // display boxes, so its origin is mapped as a rect is, in floats.
          auto textWidth = item.Rect.Width().ToFloat();
          auto textHeight = item.Rect.Height().ToFloat();
          item.Rect = physical(item.Rect);
          item.InkOverflow = physical(item.InkOverflow);
          // Along the line from its physical left or top.
          if (writingMode.IsInlineFlipped() && writingMode.IsVertical())
          {
            auto lineSize = size.Height().ToFloat();
            auto left = item.LineLeft;
            item.LineLeft = lineSize - item.LineRight;
            item.LineRight = lineSize - left;
          }
          if (writingMode.IsVertical())
          {
            auto left = item.TextLeft;
            auto top = item.TextTop;
            item.TextLeft = writingMode.IsBlockFlipped() ? size.Width().ToFloat() - (top + textHeight) : top;
            item.TextTop =
              writingMode.IsLogicalLeftLineLeft() ? left : size.Height().ToFloat() - (left + textWidth);
          }
        }
      }
      for (auto &child : fragment.Children)
      {
        child.BorderBoxRect = physical(child.BorderBoxRect);
        // Its margins are on the sides of the flow it's in.
        child.Margin =
          BlockLayoutPhysicalEdges(child.Margin, BlockLayoutFlowWritingMode(*child.GeneratingBox));
        ConvertBlockLayoutFragmentToPhysical(child, child.GeneratingBox->Style().GetWritingMode());
      }
    }

    /// @brief Whether @p box's writing mode is perpendicular to that of the flow it's in.
    KRYS_NODISCARD bool BlockLayoutIsOrthogonal(const Box &box) noexcept
    {
      return box.Style().GetWritingMode().IsVertical() != BlockLayoutFlowWritingMode(box).IsVertical();
    }

    /// @brief Edges @p edges on the logical sides of writing mode @p writingMode, on those of
    /// @p flowWritingMode.
    KRYS_NODISCARD BlockLayoutEdges BlockLayoutEdgesInFlow(const BlockLayoutEdges &edges,
                                                           WritingMode writingMode,
                                                           WritingMode flowWritingMode) noexcept
    {
      auto physical =
        BlockLayoutPhysicalEdges({edges.Top, edges.Right, edges.Bottom, edges.Left}, writingMode);
      return BlockLayoutLogicalEdges({physical.Top(), physical.Right(), physical.Bottom(), physical.Left()},
                                     flowWritingMode);
    }

    /// @brief @p edges, on @p box's own logical sides, on those of the flow it's in.
    KRYS_NODISCARD BlockLayoutEdges BlockLayoutEdgesOnFlowSides(const Box &box,
                                                                const BlockLayoutEdges &edges) noexcept
    {
      return BlockLayoutIsOrthogonal(box)
               ? BlockLayoutEdgesInFlow(edges, box.Style().GetWritingMode(), BlockLayoutFlowWritingMode(box))
               : edges;
    }

    /// @brief @p box's width along its flow's inline axis from its style: its height in an orthogonal flow.
    KRYS_NODISCARD const css::computed::PreferredSize &BlockLayoutFlowWidth(const Box &box) noexcept
    {
      return BlockLayoutIsOrthogonal(box) ? box.Style().LogicalHeight() : box.Style().LogicalWidth();
    }

    /// @brief The same along its flow's block axis.
    KRYS_NODISCARD const css::computed::PreferredSize &BlockLayoutFlowHeight(const Box &box) noexcept
    {
      return BlockLayoutIsOrthogonal(box) ? box.Style().LogicalWidth() : box.Style().LogicalHeight();
    }

    /// @brief @p box's min width along its flow's inline axis.
    KRYS_NODISCARD const css::computed::MinimumSize &BlockLayoutFlowMinWidth(const Box &box) noexcept
    {
      return BlockLayoutIsOrthogonal(box) ? box.Style().LogicalMinHeight() : box.Style().LogicalMinWidth();
    }

    /// @brief The same along its flow's block axis.
    KRYS_NODISCARD const css::computed::MinimumSize &BlockLayoutFlowMinHeight(const Box &box) noexcept
    {
      return BlockLayoutIsOrthogonal(box) ? box.Style().LogicalMinWidth() : box.Style().LogicalMinHeight();
    }

    /// @brief @p box's max width along its flow's inline axis.
    KRYS_NODISCARD const css::computed::MaximumSize &BlockLayoutFlowMaxWidth(const Box &box) noexcept
    {
      return BlockLayoutIsOrthogonal(box) ? box.Style().LogicalMaxHeight() : box.Style().LogicalMaxWidth();
    }

    /// @brief The same along its flow's block axis.
    KRYS_NODISCARD const css::computed::MaximumSize &BlockLayoutFlowMaxHeight(const Box &box) noexcept
    {
      return BlockLayoutIsOrthogonal(box) ? box.Style().LogicalMaxWidth() : box.Style().LogicalMaxHeight();
    }

    /// @brief @p box's margin on the logical side @p side of the flow it's in.
    KRYS_NODISCARD const css::computed::MarginEdge &BlockLayoutMargin(const Box &box,
                                                                      LogicalBoxSide side) noexcept
    {
      const auto &style = box.Style();
      switch (BlockLayoutPhysicalSide(BlockLayoutFlowWritingMode(box), side))
      {
        case BoxSide::Top:    return style.MarginTop();
        case BoxSide::Right:  return style.MarginRight();
        case BoxSide::Bottom: return style.MarginBottom();
        case BoxSide::Left:   break;
      }
      return style.MarginLeft();
    }

    /// @brief Gives @p box's auto margins on the line-left and line-right, @p margin there, what's left of
    /// its containing block @p containingBlockWidth wide beside its border box @p borderBoxWidth wide: shared
    /// if both are auto. Over-constrained, the end margin gives way: the right one, which doesn't move the
    /// box, or in a right-to-left containing block the left one, which does.
    /// @see https://www.w3.org/TR/CSS2/visudet.html#blockwidth
    /// HTML's `align` attribute and `<center>` go before that where neither is auto.
    /// @see https://html.spec.whatwg.org/multipage/rendering.html#align-descendants
    void SolveBlockLayoutInlineMargins(const Box &box, BlockLayoutEdges &margin,
                                       LayoutUnit containingBlockWidth, LayoutUnit borderBoxWidth) noexcept
    {
      auto leftIsAuto = BlockLayoutMargin(box, LogicalBoxSide::LogicalLeft).IsAuto();
      auto rightIsAuto = BlockLayoutMargin(box, LogicalBoxSide::LogicalRight).IsAuto();
      auto remaining = containingBlockWidth - margin.Left - borderBoxWidth - margin.Right;
      if (remaining > 0 && !leftIsAuto && !rightIsAuto && !box.IsInitialContainingBlock())
      {
        switch (FormattingContext::ContainingBlock(box).Style().TextAlign())
        {
          case css::computed::TextAlign::WebKitCenter:
            margin.Left += remaining / 2;
            margin.Right += remaining - remaining / 2;
            return;
          case css::computed::TextAlign::WebKitLeft:  margin.Right += remaining; return;
          case css::computed::TextAlign::WebKitRight: margin.Left += remaining; return;
          default:                                    break;
        }
      }
      // The initial containing block's direction is the root element's.
      if (remaining != 0 && !box.IsInitialContainingBlock()
          && !(Is<InitialContainingBlock>(box.Parent()) ? box : FormattingContext::ContainingBlock(box))
                .Style()
                .GetWritingMode()
                .IsBidiLTR()
          && (remaining < 0 || !(leftIsAuto || rightIsAuto)))
      {
        margin.Left += remaining;
      }
      else if (remaining > 0)
      {
        if (leftIsAuto && rightIsAuto)
        {
          margin.Left = remaining / 2;
          margin.Right = remaining - margin.Left;
        }
        else if (leftIsAuto)
        {
          margin.Left = remaining;
        }
        else if (rightIsAuto)
        {
          margin.Right = remaining;
        }
      }
    }

    /// @brief @p box's inset on the logical side @p side of the flow it's in.
    KRYS_NODISCARD const css::computed::InsetEdge &
      BlockLayoutLogicalInset(const Box &box, const css::ComputedStyle &style, LogicalBoxSide side) noexcept
    {
      switch (BlockLayoutPhysicalSide(BlockLayoutFlowWritingMode(box), side))
      {
        case BoxSide::Top:    return style.Top();
        case BoxSide::Right:  return style.Right();
        case BoxSide::Bottom: return style.Bottom();
        case BoxSide::Left:   break;
      }
      return style.Left();
    }

    /// @brief @p style's `overflow` along its inline axis.
    KRYS_NODISCARD css::computed::Overflow BlockLayoutInlineOverflow(const css::ComputedStyle &style) noexcept
    {
      return style.GetWritingMode().IsHorizontal() ? style.OverflowX() : style.OverflowY();
    }

    /// @brief @p style's `overflow` along its block axis.
    KRYS_NODISCARD css::computed::Overflow BlockLayoutBlockOverflow(const css::ComputedStyle &style) noexcept
    {
      return style.GetWritingMode().IsHorizontal() ? style.OverflowY() : style.OverflowX();
    }

    /// @brief A set of adjoining margins, which collapse into one: the largest positive margin plus the most
    /// negative one.
    /// @see https://www.w3.org/TR/CSS2/box.html#collapsing-margins
    struct AdjoiningMargins
    {
      LayoutUnit Positive;
      LayoutUnit Negative;

      void Add(LayoutUnit margin) noexcept
      {
        Positive = std::max(Positive, margin);
        Negative = std::min(Negative, margin);
      }

      void Add(const AdjoiningMargins &margins) noexcept
      {
        Add(margins.Positive);
        Add(margins.Negative);
      }

      KRYS_NODISCARD LayoutUnit Collapsed() const noexcept
      {
        return Positive + Negative;
      }
    };

    /// @brief What `break-before` or `break-after` asks for between columns, in the order that they win where
    /// several meet.
    /// @see https://drafts.csswg.org/css-break-3/#break-between
    enum class ColumnBreak : uint8
    {
      Auto,
      Avoid,
      Force,
    };

    consteval ColumnBreak MaxEnumValue(ColumnBreak) noexcept
    {
      return ColumnBreak::Force;
    }

    KRYS_NODISCARD ColumnBreak ColumnBreakOf(css::computed::BreakBetween value) noexcept
    {
      switch (value)
      {
        case css::computed::BreakBetween::Column:      return ColumnBreak::Force;
        case css::computed::BreakBetween::Avoid:
        case css::computed::BreakBetween::AvoidColumn: return ColumnBreak::Avoid;
        default:                                       return ColumnBreak::Auto;
      }
    }

    /// @brief How far the content of a block container has got, as the blocks in its flow, or the lines that
    /// blocks inside its inline boxes are on, are laid out one after another.
    struct BlockFlow
    {
      /// @brief The margins adjoining the container's top border edge: its own, and those of its content that
      /// collapse with it.
      AdjoiningMargins TopMargins;

      /// @brief The margins below the content so far, which those of what comes next collapse with.
      AdjoiningMargins PendingMargins;

      /// @brief The bottom of the content so far, less those margins, from the content box's top.
      LayoutUnit Height;

      /// @brief Whether nothing but margins has come so far.
      bool IsAtTop {true};

      /// @brief Whether a line or a block has come so far, if only an empty one, so that columns can break
      /// after it.
      bool HasContentBefore {false};

      /// @brief What the last block to come asks for after it.
      ColumnBreak BreakAfter {ColumnBreak::Auto};

      /// @brief Whether the container's top margin adjoins those at the top of its content.
      bool TopAdjoins {false};

      /// @brief How high its content is once its bottom margin adjoins those at the end of it, if it ever
      /// does.
      Maybe<LayoutUnit> BottomAdjoinsFrom {};

      /// @brief Whether `margin-trim` trims the margins at the top of its content.
      /// @see https://drafts.csswg.org/css-box-4/#margin-trim-block
      bool TrimsTop {false};

      /// @brief Whether the margins of what comes next collapse with the container's.
      KRYS_NODISCARD bool CollapsesWithTop() const noexcept
      {
        return IsAtTop && TopAdjoins;
      }

      /// @brief Whether the container's bottom margin adjoins those below the content so far, if that's all.
      KRYS_NODISCARD bool BottomAdjoins() const noexcept
      {
        return BottomAdjoinsFrom && Height >= *BottomAdjoinsFrom;
      }

      /// @brief Where something with no margins of its own goes next, from the content box's top.
      KRYS_NODISCARD LayoutUnit NextTop() const noexcept
      {
        return CollapsesWithTop() ? 0_lu : Height + PendingMargins.Collapsed();
      }

      /// @brief Moves it past something reaching down to @p height, with @p margins below it.
      void MoveTo(LayoutUnit height, const AdjoiningMargins &margins = {}) noexcept
      {
        if (CollapsesWithTop())
        {
          TopMargins.Add(PendingMargins);
        }
        Height = height;
        PendingMargins = margins;
        IsAtTop = false;
      }
    };

    /// @brief A block box's fragment, still to be positioned by its parent, with the margins it was laid out
    /// with.
    struct LaidOutBlockBox
    {
      BoxFragment Fragment;
      BlockLayoutEdges Margin;

      /// @brief The margins adjoining the box's top border edge: its own top margin, and those of the
      /// descendants it collapses with.
      AdjoiningMargins TopMargins;

      /// @brief The same for its bottom border edge.
      AdjoiningMargins BottomMargins;

      /// @brief Whether its top and bottom margins adjoin, so that its margins collapse through it.
      bool CollapsesThrough {false};

      /// @brief The baseline of its last line box in normal flow, from its border box's top, if it has one.
      Maybe<LayoutUnit> Baseline;

      /// @brief The same for its first line box.
      Maybe<LayoutUnit> FirstBaseline;

      /// @brief How high its content is, from the top of its content box, before its own height applies.
      LayoutUnit ContentHeight;

      /// @brief The baseline it aligns with as a flex or grid item or a button's content, from its border
      /// box's top: its last line box's as Baseline is, or its last table row's.
      Maybe<LayoutUnit> LastBaseline;

      /// @brief The first and last line boxes' in an orthogonal flow, from its border box's line-left.
      Maybe<LayoutUnit> FirstBaselineAcross;
      Maybe<LayoutUnit> LastBaselineAcross;
    };

    /// @brief What a block container needs to know about its inline content's lines.
    struct InlineContentLayout
    {
      /// @brief The last line with content's baseline, from the container's border box's top.
      Maybe<LayoutUnit> Baseline;

      /// @brief The first line with content's.
      Maybe<LayoutUnit> FirstBaseline;

      /// @brief How many lines it has.
      size_t LineCount {0};
    };

    /// @brief A box's minimum and maximum content widths.
    /// @see https://drafts.csswg.org/css-sizing-3/#intrinsic-sizes
    struct IntrinsicWidths
    {
      LayoutUnit Minimum;
      LayoutUnit Maximum;
    };

    /// @brief The content-box size a sizing property gives, or nothing if it's a keyword or a percentage of
    /// an indefinite size.
    template <typename TSize>
    KRYS_NODISCARD Maybe<LayoutUnit> BlockLayoutContentSize(const TSize &size, Maybe<LayoutUnit> basis,
                                                            LayoutUnit borderAndPadding,
                                                            const css::ComputedStyle &style) noexcept
    {
      auto lengthPercentage = size.TryLengthPercentage();
      if (!lengthPercentage || (lengthPercentage->IsPercentOrCalculated() && !basis))
      {
        return {};
      }
      auto used = css::ToUsed<LayoutUnit>(*lengthPercentage, basis.value_or(0_lu), style.UsedZoomForLength());
      if (style.BoxSizing() == css::computed::BoxSizing::BorderBox)
      {
        used = std::max(0_lu, used - borderAndPadding);
      }
      return used;
    }

    /// @brief Whether @p size is one of the keywords for a box's content's size, which are all alike along
    /// its block axis: `min-content`, `max-content` or `fit-content`.
    /// @see https://drafts.csswg.org/css-sizing-3/#sizing-values
    template <typename TSize>
    KRYS_NODISCARD bool BlockLayoutIsContentSize(const TSize &size) noexcept
    {
      return size.IsMinContent() || size.IsMaxContent() || size.IsFitContent();
    }

    KRYS_NODISCARD LayoutUnit BlockLayoutClamp(LayoutUnit size, Maybe<LayoutUnit> minimum,
                                               Maybe<LayoutUnit> maximum) noexcept
    {
      if (maximum)
      {
        size = std::min(size, *maximum);
      }
      if (minimum)
      {
        size = std::max(size, *minimum);
      }
      return size;
    }

    /// @brief A box's used margins, borders and padding, and the room its scrollbars take between its
    /// borders and its padding.
    struct BlockLayoutBoxEdges
    {
      BlockLayoutEdges Margin;
      BlockLayoutEdges Border;
      BlockLayoutEdges Padding;
      BlockLayoutEdges Scrollbar;

      KRYS_NODISCARD LayoutUnit HorizontalBorderAndPadding() const noexcept
      {
        return Border.Left + Scrollbar.Left + Padding.Left + Padding.Right + Scrollbar.Right + Border.Right;
      }

      KRYS_NODISCARD LayoutUnit VerticalBorderAndPadding() const noexcept
      {
        return Border.Top + Scrollbar.Top + Padding.Top + Padding.Bottom + Scrollbar.Bottom + Border.Bottom;
      }
    };

    /// @brief The content-box size @p size gives, less @p scrollbars, the room the box's scrollbars take
    /// across that axis, which is part of @p borderAndPadding: scrollbars take room from its content and
    /// never add to its border box, as the render tree has it. It's negative for a box too small for its
    /// scrollbars, by as much as they don't fit.
    template <typename TSize>
    KRYS_NODISCARD Maybe<LayoutUnit>
      BlockLayoutSizeLessScrollbars(const TSize &size, Maybe<LayoutUnit> basis, LayoutUnit borderAndPadding,
                                    LayoutUnit scrollbars, const css::ComputedStyle &style) noexcept
    {
      auto content = BlockLayoutContentSize(size, basis, borderAndPadding - scrollbars, style);
      return content ? Maybe<LayoutUnit>(*content - scrollbars) : null;
    }

    /// @brief @p size, or 0 if it's negative.
    KRYS_NODISCARD Maybe<LayoutUnit> BlockLayoutNonNegative(Maybe<LayoutUnit> size) noexcept
    {
      return size ? Maybe<LayoutUnit>(std::max(0_lu, *size)) : null;
    }

    /// @brief A box's preferred aspect ratio, from its `aspect-ratio`, and its borders and padding, which a
    /// ratio of its content box leaves out.
    /// @see https://drafts.csswg.org/css-sizing-4/#aspect-ratio
    struct BlockLayoutAspectRatio
    {
      /// @brief Its width over its height.
      double Ratio;
      LayoutUnit HorizontalBorderAndPadding;
      LayoutUnit VerticalBorderAndPadding;

      /// @brief Whether the ratio is of its border box: `box-sizing: border-box` with a ratio alone.
      bool OfBorderBox;

      /// @brief The border box height a border box @p width wide gives, as the render tree works it out, by
      /// @p ratio if given rather than its own.
      KRYS_NODISCARD LayoutUnit HeightFor(LayoutUnit width, Maybe<double> ratio = null) const noexcept
      {
        auto used = ratio.value_or(Ratio);
        if (OfBorderBox)
        {
          return std::max(VerticalBorderAndPadding, LayoutUnit(width.ToDouble() / used));
        }
        return LayoutUnit((width - HorizontalBorderAndPadding).ToDouble() / used) + VerticalBorderAndPadding;
      }

      /// @brief The border box width a border box @p height high gives.
      KRYS_NODISCARD LayoutUnit WidthFor(LayoutUnit height) const noexcept
      {
        if (OfBorderBox)
        {
          return std::max(HorizontalBorderAndPadding, LayoutUnit(height.ToDouble() * Ratio));
        }
        return LayoutUnit((height - VerticalBorderAndPadding).ToDouble() * Ratio)
               + HorizontalBorderAndPadding;
      }
    };

    /// @brief @p box's preferred aspect ratio with its edges @p edges, if it applies: not to a replaced box,
    /// whose own sizing takes it, or a table cell.
    KRYS_NODISCARD Maybe<BlockLayoutAspectRatio>
      BlockLayoutAspectRatioOf(const ElementBox &box, const BlockLayoutBoxEdges &edges) noexcept
    {
      const auto &style = box.Style();
      if (!style.AspectRatio().HasRatio() || box.IsReplacedBox() || box.IsTableCell()
          || box.IsInitialContainingBlock())
      {
        return null;
      }
      return BlockLayoutAspectRatio {
        style.LogicalAspectRatio(),
        edges.Border.Left + edges.Padding.Left + edges.Padding.Right + edges.Border.Right,
        edges.Border.Top + edges.Padding.Top + edges.Padding.Bottom + edges.Border.Bottom,
        style.BoxSizingForAspectRatio() == css::computed::BoxSizing::BorderBox
          && style.AspectRatio().IsRatio()};
    }

    /// @brief A box's limits along one axis, of its border box.
    struct BlockLayoutSizeLimits
    {
      LayoutUnit Minimum;
      LayoutUnit Maximum {LayoutUnit::Max()};
    };

    /// @brief @p limits on a size @p size along an axis, adjusted for an aspect ratio: an automatic minimum
    /// (@p isAutomatic) no more than the size if it's specified (@p sizeIsSpecified), nor than the maximum
    /// its style gives; and unless the size is specified, a min or max that isn't (@p minIsSpecified,
    /// @p maxIsSpecified) taking the limits of the other axis carried through the ratio, @p transferred. An
    /// automatic minimum is above a maximum carried through the ratio.
    /// @see https://drafts.csswg.org/css-sizing-4/#aspect-ratio-size-transfers
    /// @see https://drafts.csswg.org/css-sizing-4/#aspect-ratio-minimum
    KRYS_NODISCARD BlockLayoutSizeLimits ConstrainLimitsByAspectRatio(
      BlockLayoutSizeLimits limits, BlockLayoutSizeLimits transferred, LayoutUnit size, bool isAutomatic,
      bool sizeIsSpecified, bool minIsSpecified, bool maxIsSpecified) noexcept
    {
      auto &[minimum, maximum] = limits;
      if (isAutomatic)
      {
        if (sizeIsSpecified)
        {
          minimum = std::min(minimum, size);
        }
        minimum = std::min(minimum, maximum);
      }
      if (sizeIsSpecified)
      {
        return limits;
      }
      if (!maxIsSpecified && transferred.Maximum != LayoutUnit::Max())
      {
        auto transferredMaximum = transferred.Maximum;
        if (minIsSpecified && !isAutomatic)
        {
          transferredMaximum = std::max(transferredMaximum, minimum);
        }
        maximum = std::min(maximum, transferredMaximum);
      }
      if (!minIsSpecified && transferred.Minimum > 0)
      {
        auto transferredMinimum = transferred.Minimum;
        if (maxIsSpecified)
        {
          transferredMinimum = std::min(transferredMinimum, maximum);
        }
        minimum = std::max(minimum, transferredMinimum);
      }
      return limits;
    }

    /// @brief The limits along one axis that a box's min and max sizes along the other, @p otherMinimum and
    /// @p otherMaximum (of its content box, with @p otherBorderAndPadding round it), give through its ratio
    /// @p ratio: widths from heights if @p toWidth, else heights from widths. The maximum is never below the
    /// minimum.
    KRYS_NODISCARD BlockLayoutSizeLimits TransferredAspectRatioLimits(const BlockLayoutAspectRatio &ratio,
                                                                      Maybe<LayoutUnit> otherMinimum,
                                                                      Maybe<LayoutUnit> otherMaximum,
                                                                      LayoutUnit otherBorderAndPadding,
                                                                      bool toWidth) noexcept
    {
      auto limits = BlockLayoutSizeLimits {};
      auto transfer = [&](LayoutUnit size)
      {
        return toWidth ? ratio.WidthFor(size) : ratio.HeightFor(size);
      };
      auto minimum = otherMinimum ? *otherMinimum + otherBorderAndPadding : 0_lu;
      if (otherMinimum && minimum > 0)
      {
        limits.Minimum = transfer(minimum);
      }
      if (otherMaximum)
      {
        // A height's max is never below its min, as the render tree has it.
        auto maximum = *otherMaximum + otherBorderAndPadding;
        limits.Maximum = std::max(transfer(toWidth ? std::max(maximum, minimum) : maximum), limits.Minimum);
      }
      return limits;
    }

    /// @brief How thick the scrollbars of a box with @p style are, as the theme draws them: 0 for overlay
    /// scrollbars, which take no room.
    KRYS_NODISCARD LayoutUnit BlockLayoutScrollbarThickness(const css::ComputedStyle &style) noexcept
    {
      return LayoutUnit(ScrollbarTheme::Theme().ScrollbarThickness(
        css::ToPlatform<css::computed::ScrollbarWidth> {}(style.ScrollbarWidth()),
        OverlayScrollbarSizeRelevancy::IgnoreOverlayScrollbarSize));
    }

    /// @brief The scrollbars a scroll container shows on each axis.
    struct BlockLayoutScrollbarAxes
    {
      bool Vertical {false};
      bool Horizontal {false};

      KRYS_NODISCARD bool operator==(const BlockLayoutScrollbarAxes &) const noexcept = default;
    };

    /// @brief A box's margins, on the logical sides of the flow it's in, which is in @p flowWritingMode, and
    /// its borders and padding, on its own, in a containing block @p containingBlockWidth wide (in its inline
    /// axis), which percentages of margins and padding refer to. Auto margins are 0.
    KRYS_NODISCARD BlockLayoutBoxEdges ResolveBlockLayoutBoxEdges(const css::ComputedStyle &style,
                                                                  LayoutUnit containingBlockWidth,
                                                                  WritingMode flowWritingMode) noexcept
    {
      auto zoom = style.UsedZoomForLength();
      auto resolve = [&](const auto &value)
      {
        return css::ToUsedKeywordsAsZero<LayoutUnit>(value, containingBlockWidth, zoom);
      };
      auto writingMode = style.GetWritingMode();
      return {BlockLayoutLogicalEdges({resolve(style.MarginTop()), resolve(style.MarginRight()),
                                       resolve(style.MarginBottom()), resolve(style.MarginLeft())},
                                      flowWritingMode),
              BlockLayoutLogicalEdges({css::ToUsed<LayoutUnit>(style.BorderTopWidth(), zoom),
                                       css::ToUsed<LayoutUnit>(style.BorderRightWidth(), zoom),
                                       css::ToUsed<LayoutUnit>(style.BorderBottomWidth(), zoom),
                                       css::ToUsed<LayoutUnit>(style.BorderLeftWidth(), zoom)},
                                      writingMode),
              BlockLayoutLogicalEdges({resolve(style.PaddingTop()), resolve(style.PaddingRight()),
                                       resolve(style.PaddingBottom()), resolve(style.PaddingLeft())},
                                      writingMode)};
    }

    /// @brief @p box's margins, borders and padding, its margins on the logical sides of the flow it's in.
    KRYS_NODISCARD BlockLayoutBoxEdges ResolveBlockLayoutBoxEdges(const Box &box,
                                                                  LayoutUnit containingBlockWidth) noexcept
    {
      return ResolveBlockLayoutBoxEdges(box.Style(), containingBlockWidth, BlockLayoutFlowWritingMode(box));
    }

    void SetBlockLayoutGeometryEdges(BoxGeometry &geometry, const BlockLayoutBoxEdges &edges) noexcept
    {
      geometry.SetHorizontalMargin({edges.Margin.Left, edges.Margin.Right});
      geometry.SetVerticalMargin({edges.Margin.Top, edges.Margin.Bottom});
      geometry.SetBorder({{edges.Border.Left, edges.Border.Right}, {edges.Border.Top, edges.Border.Bottom}});
      geometry.SetPadding(
        {{edges.Padding.Left, edges.Padding.Right}, {edges.Padding.Top, edges.Padding.Bottom}});
    }

    /// @brief Whether the inline formatting context takes the horizontal edges of @p box, which is in inline
    /// content, from its line-right side, as they're from its inline start: an inline box's own, or an atomic
    /// inline-level box's parent's. (A list marker's margins are set that way round.)
    KRYS_NODISCARD bool HasEdgesFromLineRight(const Box &box) noexcept
    {
      if (box.IsInlineBox())
      {
        return !box.Style().GetWritingMode().IsBidiLTR();
      }
      return box.IsAtomicInlineBox() && !box.IsListMarkerBox()
             && !box.Parent().Style().GetWritingMode().IsBidiLTR();
    }

    /// @brief The baseline of a flex or grid item @p size across its lines without one of its own, from its
    /// border box's top in its container's flow: the middle of it where the container's lines are centred,
    /// or its line-under edge.
    /// @see https://drafts.csswg.org/css-align-3/#synthesize-baseline
    KRYS_NODISCARD LayoutUnit SynthesizedItemBaseline(const ElementBox &container, LayoutUnit size) noexcept
    {
      auto writingMode = container.Style().GetWritingMode();
      if (writingMode.PrefersCentralBaseline())
      {
        return size / 2;
      }
      return writingMode.IsLineInverted() ? 0_lu : size;
    }

    /// @brief Whether the inline formatting context takes the vertical margins of @p box, an atomic
    /// inline-level box, from its bottom: its lines' over edge, where they're inverted.
    KRYS_NODISCARD bool HasMarginsFromBottom(const Box &box) noexcept
    {
      return box.IsAtomicInlineBox() && !box.IsListMarkerBox()
             && box.Parent().Style().GetWritingMode().IsLineInverted();
    }

    /// @brief Turns the horizontal edges in @p geometry, @p box's, round if they're from its line-right side,
    /// and its vertical margins if they're from its bottom.
    void SetInlineContentEdgeOrder(BoxGeometry &geometry, const Box &box) noexcept
    {
      if (HasEdgesFromLineRight(box))
      {
        geometry.SetHorizontalMargin({geometry.MarginEnd(), geometry.MarginStart()});
        geometry.SetHorizontalBorder({geometry.BorderEnd(), geometry.BorderStart()});
        geometry.SetHorizontalPadding({geometry.PaddingEnd(), geometry.PaddingStart()});
      }
      if (HasMarginsFromBottom(box))
      {
        geometry.SetVerticalMargin({geometry.MarginAfter(), geometry.MarginBefore()});
      }
    }

    /// @brief Whether @p box holds inline-level content rather than block-level boxes (which a box's children
    /// never mix, once anonymous block boxes wrap the inline-level ones).
    KRYS_NODISCARD bool HasInlineContent(const ElementBox &box) noexcept
    {
      for (auto *child = box.FirstChild(); child; child = child->NextSibling())
      {
        if (!child->IsBlockLevelBox())
        {
          return true;
        }
      }
      return false;
    }

    /// @brief Whether @p box's content is lines: it has no in-flow block-level children.
    KRYS_NODISCARD bool HoldsLines(const ElementBox &box) noexcept
    {
      for (auto *child = box.FirstChild(); child; child = child->NextSibling())
      {
        if (child->IsBlockLevelBox() && child->IsInFlow())
        {
          return false;
        }
      }
      return true;
    }

    /// @brief Whether @p box establishes a block formatting context, which contains its floats and keeps its
    /// children's margins from collapsing with its own.
    KRYS_NODISCARD bool IsBlockFormattingContextRoot(const ElementBox &box) noexcept
    {
      // A flex container is one too from outside: it contains what's in it, its margins don't collapse with
      // its items', and it avoids floats.
      return box.EstablishesBlockFormattingContext() || box.IsFlexBox() || box.IsGridFormattingContext();
    }

    /// @brief How far a flex container's content overflows its start edge on an axis, for
    /// `justify-content` (or `align-content`, for the lines) @p alignment with free space @p available,
    /// along an axis that @p reversed runs from the end to the start, as the render tree has it: what an
    /// unsafe alignment pushes out of the start, which scrolling can reach.
    /// @see https://drafts.csswg.org/css-align-3/#overflow-scroll-position
    KRYS_NODISCARD LayoutUnit FlexContentStartOverflow(const css::used::ContentAlignment &alignment,
                                                       LayoutUnit available, bool reversed) noexcept
    {
      if (available >= 0 || alignment.Overflow() == css::used::OverflowAlignment::Safe)
      {
        return 0_lu;
      }
      auto distribution = alignment.Distribution();
      if (distribution == css::used::ContentDistribution::SpaceAround
          || distribution == css::used::ContentDistribution::SpaceEvenly)
      {
        return -available / 2;
      }
      switch (alignment.Position())
      {
        case css::used::ContentPosition::Start:
        case css::used::ContentPosition::Baseline:
        case css::used::ContentPosition::LastBaseline: return 0_lu;
        case css::used::ContentPosition::Center:       return -available / 2;
        case css::used::ContentPosition::End:          return -available;
        default:                                       return reversed ? -available : 0_lu;
      }
    }

    /// @brief How far into a flex line's free space @p available the first item goes, for
    /// `justify-content` (or `align-content`, for the lines) @p alignment, with @p count items or lines,
    /// along an axis that @p reversed runs from the end to the start, as the render tree has it.
    /// @see https://drafts.csswg.org/css-flexbox-1/#justify-content-property
    KRYS_NODISCARD LayoutUnit FlexContentStartOffset(const css::used::ContentAlignment &alignment,
                                                     LayoutUnit available, uint32 count, bool reversed,
                                                     bool forLines = false) noexcept
    {
      auto position = alignment.Position();
      auto distribution = alignment.Distribution();
      if (available < 0 && alignment.Overflow() == css::used::OverflowAlignment::Safe)
      {
        position = css::used::ContentPosition::Start;
      }
      if ((position == css::used::ContentPosition::End && !reversed)
          || (position == css::used::ContentPosition::Start && reversed))
      {
        return available;
      }
      if (position == css::used::ContentPosition::Center)
      {
        return available / 2;
      }
      if (distribution == css::used::ContentDistribution::SpaceAround)
      {
        if (available > 0 && count)
        {
          return available / (2 * count);
        }
        if (!count || (forLines && available < 0))
        {
          return forLines ? std::max(0_lu, available / 2) : available / 2;
        }
        return 0_lu;
      }
      if (distribution == css::used::ContentDistribution::SpaceEvenly)
      {
        if (!count && !forLines)
        {
          return available / 2;
        }
        if (available > 0)
        {
          return available / (count + 1);
        }
        if (forLines)
        {
          // Its fallback is safe centring.
          return std::max(0_lu, available / 2);
        }
        return count ? 0_lu : available / 2;
      }
      return 0_lu;
    }

    /// @brief The space between each two of @p count flex items or lines sharing @p available for the
    /// distribution @p distribution.
    KRYS_NODISCARD LayoutUnit FlexContentSpacing(css::used::ContentDistribution distribution,
                                                 LayoutUnit available, uint32 count,
                                                 bool forLines = false) noexcept
    {
      if (available <= 0 || count < 2)
      {
        return 0_lu;
      }
      switch (distribution)
      {
        case css::used::ContentDistribution::SpaceBetween: return available / (count - 1);
        case css::used::ContentDistribution::SpaceAround:  return available / count;
        case css::used::ContentDistribution::SpaceEvenly:  return available / (count + 1);
        case css::used::ContentDistribution::Stretch:      return forLines ? available / count : 0_lu;
        default:                                           return 0_lu;
      }
    }

    /// @brief How far into @p available, the room a flex item's margin box leaves in its line, alignment
    /// @p position puts it: at the end for a stretched item in a `wrap-reverse` container (@p wrapReverse),
    /// as it may not stretch all the way.
    /// @see https://drafts.csswg.org/css-flexbox-1/#align-items-property
    KRYS_NODISCARD LayoutUnit FlexItemAlignmentOffset(LayoutUnit available, css::used::SelfPosition position,
                                                      bool wrapReverse) noexcept
    {
      switch (position)
      {
        case css::used::SelfPosition::Stretch:      return wrapReverse ? available : 0_lu;
        case css::used::SelfPosition::End:          return available;
        case css::used::SelfPosition::Center:
        case css::used::SelfPosition::AnchorCenter: return available / 2;
        default:                                    return 0_lu;
      }
    }

    /// @brief The used gap between flex items or lines, @p gap, with percentages of @p basis.
    KRYS_NODISCARD LayoutUnit FlexGap(const css::computed::GapGutter &gap, LayoutUnit basis,
                                      const css::ComputedStyle &style) noexcept
    {
      if (gap.IsNormal())
      {
        return 0_lu;
      }
      return css::ToUsedKeywordsAsZero<LayoutUnit>(gap, basis, style.UsedZoomForLength());
    }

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
                                                     bool isOnFirstLine = false) noexcept
    {
      // A text box's first-line style is a copy of its parent's, which moves with its parent.
      const auto &style =
        isOnFirstLine && box.IsInlineBox() && !box.IsInlineTextBox() ? box.FirstLineStyle() : box.Style();
      // A sticky box's offset depends on where everything ends up, so it's applied once layout is done.
      if (style.Position() != css::computed::PositionType::Relative)
      {
        return {};
      }
      auto left = BlockLayoutInset(BlockLayoutLogicalInset(box, style, LogicalBoxSide::LogicalLeft),
                                   containingBlockWidth, style);
      auto right = BlockLayoutInset(BlockLayoutLogicalInset(box, style, LogicalBoxSide::LogicalRight),
                                    containingBlockWidth, style);
      auto top = BlockLayoutInset(BlockLayoutLogicalInset(box, style, LogicalBoxSide::BlockStart),
                                  containingBlockHeight, style);
      auto bottom = BlockLayoutInset(BlockLayoutLogicalInset(box, style, LogicalBoxSide::BlockEnd),
                                     containingBlockHeight, style);
      return {left ? *left : right ? -*right : 0_lu, top ? *top : bottom ? -*bottom : 0_lu};
    }

    /// @brief A fragment on the way down to a sticky box, with its border box in the view.
    struct StickyAncestor
    {
      const BoxFragment *Fragment;
      LayoutRect BorderBox;

      /// @brief How far its content is scrolled, if it's a scroll container or the viewport.
      LayoutSize Scrolled;
    };

    /// @brief Whether @p box is a scroll container, whose scrollport sticky boxes in it stick to: the root
    /// element's overflow, and the body's if it's propagated, apply to the viewport instead.
    /// @see https://drafts.csswg.org/css-overflow-3/#scroll-container
    KRYS_NODISCARD bool IsStickyScrollContainer(const Box &box) noexcept
    {
      if (Is<InitialContainingBlock>(box) || box.IsDocumentBox() || box.PropagatesOverflowToViewport())
      {
        return false;
      }
      auto scrolls = [](css::computed::Overflow overflow)
      {
        return overflow != css::computed::Overflow::Visible && overflow != css::computed::Overflow::Clip;
      };
      return scrolls(box.Style().OverflowX()) || scrolls(box.Style().OverflowY());
    }

    /// @brief Whether @p box is the containing block of the in-flow boxes in it: a block container or table
    /// that an element generates, or the initial containing block.
    KRYS_NODISCARD bool IsStickyContainingBlock(const Box &box) noexcept
    {
      return Is<InitialContainingBlock>(box)
             || (!box.IsAnonymous() && (box.IsBlockContainer() || box.IsTableBox()));
    }

    /// @brief How far `position: sticky` moves a box whose border box in the view is @p borderBox, under
    /// @p ancestors' fragments, where the viewport, which isn't scrolled, is at @p viewport. Each inset that
    /// isn't auto keeps that side of the box inside the nearest scrollport inset by it, but moves the box no
    /// further than its margins fit in its containing block; where the box doesn't fit between opposite
    /// insets, the end one gives way.
    /// @see https://drafts.csswg.org/css-position-3/#stickypos-insets
    KRYS_NODISCARD LayoutSize StickyPositionOffset(const Box &box, const LayoutRect &borderBox,
                                                   Span<const StickyAncestor> ancestors,
                                                   const LayoutRect &viewport) noexcept
    {
      const StickyAncestor *containingBlock = nullptr;
      const StickyAncestor *scrollContainer = nullptr;
      for (auto it = ancestors.rbegin(); it != ancestors.rend(); ++it)
      {
        const auto &ancestorBox = *it->Fragment->GeneratingBox;
        if (!containingBlock && IsStickyContainingBlock(ancestorBox))
        {
          containingBlock = &*it;
        }
        if (IsStickyScrollContainer(ancestorBox))
        {
          scrollContainer = &*it;
          break;
        }
      }
      if (!containingBlock)
      {
        containingBlock = scrollContainer ? scrollContainer : &ancestors.front();
      }
      auto contentBox = [](const StickyAncestor &ancestor)
      {
        auto rect = ancestor.Fragment->ContentBoxRect;
        rect.MoveBy(ancestor.BorderBox.Location());
        return rect;
      };
      auto scrollport = scrollContainer ? contentBox(*scrollContainer) : viewport;

      // A scroll container's content box takes in what overflows it, and moves as it's scrolled.
      auto limits = contentBox(*containingBlock);
      if (containingBlock == scrollContainer)
      {
        for (const auto &child : containingBlock->Fragment->Children)
        {
          auto childBox = child.BorderBoxRect;
          childBox.MoveBy(containingBlock->BorderBox.Location());
          limits.Unite(childBox);
        }
      }
      limits.Move(-containingBlock->Scrolled);
      const auto &style = box.Style();
      // The fragments are physical by now, and so its margins are taken.
      auto flowWritingMode = BlockLayoutFlowWritingMode(box);
      auto basis = containingBlock->Fragment->ContentBoxRect.Size();
      auto logicalMargin =
        ResolveBlockLayoutBoxEdges(box, flowWritingMode.IsVertical() ? basis.Height() : basis.Width()).Margin;
      auto margin = BlockLayoutPhysicalEdges(
        {logicalMargin.Top, logicalMargin.Right, logicalMargin.Bottom, logicalMargin.Left}, flowWritingMode);
      limits = LayoutRect(limits.X() + margin.Left(), limits.Y() + margin.Top(),
                          limits.Width() - margin.Left() - margin.Right(),
                          limits.Height() - margin.Top() - margin.Bottom());

      auto left = BlockLayoutInset(style.Left(), scrollport.Width(), style);
      auto right = BlockLayoutInset(style.Right(), scrollport.Width(), style);
      auto top = BlockLayoutInset(style.Top(), scrollport.Height(), style);
      auto bottom = BlockLayoutInset(style.Bottom(), scrollport.Height(), style);
      if (left && right && borderBox.Width() > scrollport.Width() - *left - *right)
      {
        auto excess = borderBox.Width() - (scrollport.Width() - *left - *right);
        if (style.GetWritingMode().IsAnyLeftToRight())
        {
          *right -= excess;
        }
        else
        {
          *left -= excess;
        }
      }
      if (top && bottom && borderBox.Height() > scrollport.Height() - *top - *bottom)
      {
        auto excess = borderBox.Height() - (scrollport.Height() - *top - *bottom);
        if (style.GetWritingMode().IsAnyTopToBottom())
        {
          *bottom -= excess;
        }
        else
        {
          *top -= excess;
        }
      }

      // Each side moves the box back from the scrollport's edge, as far as its containing block lets it.
      auto offset = LayoutSize {};
      if (right)
      {
        offset.Expand(std::max(std::min(0_lu, scrollport.MaxX() - *right - borderBox.MaxX()),
                               std::min(0_lu, limits.X() - borderBox.X())),
                      0_lu);
      }
      if (left)
      {
        offset.Expand(std::min(std::max(0_lu, scrollport.X() + *left - borderBox.X()),
                               std::max(0_lu, limits.MaxX() - borderBox.MaxX())),
                      0_lu);
      }
      if (bottom)
      {
        offset.Expand(0_lu, std::max(std::min(0_lu, scrollport.MaxY() - *bottom - borderBox.MaxY()),
                                     std::min(0_lu, limits.Y() - borderBox.Y())));
      }
      if (top)
      {
        offset.Expand(0_lu, std::min(std::max(0_lu, scrollport.Y() + *top - borderBox.Y()),
                                     std::max(0_lu, limits.MaxY() - borderBox.MaxY())));
      }
      return offset;
    }

    /// @brief Moves the sticky inline boxes on @p fragment's lines, whose border box in the view is the last
    /// of @p ancestors, with what's in them.
    void ApplyStickyInlineOffsets(BoxFragment &fragment, Span<const StickyAncestor> ancestors,
                                  const LayoutRect &viewport) noexcept
    {
      List<const Box *> stickyBoxes;
      for (const auto &line : fragment.Lines)
      {
        for (const auto &item : line.Items)
        {
          if (item.GeneratingBox->IsInlineBox() && item.GeneratingBox->IsStickyPositioned()
              && std::ranges::find(stickyBoxes, item.GeneratingBox.get()) == stickyBoxes.end())
          {
            stickyBoxes.push_back(item.GeneratingBox.get());
          }
        }
      }
      // An inline box's first fragment comes before what's in it, so outer boxes move first.
      for (const auto *stickyBox : stickyBoxes)
      {
        auto isIn = [&](const Box &box)
        {
          for (const auto *ancestor = &box;; ancestor = &ancestor->Parent())
          {
            if (ancestor == stickyBox)
            {
              return true;
            }
            if (ancestor == fragment.GeneratingBox.get() || Is<InitialContainingBlock>(*ancestor))
            {
              return false;
            }
          }
        };
        Maybe<LayoutRect> bounds;
        for (const auto &line : fragment.Lines)
        {
          for (const auto &item : line.Items)
          {
            if (item.GeneratingBox.get() == stickyBox)
            {
              if (bounds)
              {
                bounds->UniteEvenIfEmpty(item.Rect);
              }
              else
              {
                bounds = item.Rect;
              }
            }
          }
        }
        bounds->MoveBy(ancestors.back().BorderBox.Location() - ancestors.back().Scrolled);
        auto offset = StickyPositionOffset(*stickyBox, *bounds, ancestors, viewport);
        if (offset.IsZero())
        {
          continue;
        }
        for (auto &line : fragment.Lines)
        {
          for (auto &item : line.Items)
          {
            if (isIn(*item.GeneratingBox))
            {
              item.Rect.Move(offset);
              item.InkOverflow.Move(offset);
              item.TextLeft += offset.Width().ToFloat();
              item.TextTop += offset.Height().ToFloat();
              auto alongLine = fragment.GeneratingBox->Style().GetWritingMode().IsVertical() ? offset.Height()
                                                                                             : offset.Width();
              item.LineLeft += alongLine.ToFloat();
              item.LineRight += alongLine.ToFloat();
            }
          }
        }
        // Of the absolutely positioned boxes in it, those it contains move with it.
        for (auto &child : fragment.Children)
        {
          const auto &childBox = *child.GeneratingBox;
          if (isIn(childBox.IsOutOfFlowPositioned() ? childBox.OutOfFlowContainingBlock() : childBox))
          {
            child.BorderBoxRect.Move(offset);
          }
        }
      }
    }

    /// @brief Moves the sticky boxes under @p fragment, whose border box is at @p borderBox in the view, by
    /// their offsets, with what's in them; @p ancestors are the fragments above it.
    void ApplyStickyOffsets(BoxFragment &fragment, const LayoutRect &borderBox,
                            List<StickyAncestor> &ancestors, const LayoutRect &viewport,
                            const Func<LayoutSize(const Box &)> &scrollOffset) noexcept
    {
      auto scrolled = scrollOffset ? scrollOffset(*fragment.GeneratingBox) : LayoutSize {};
      ancestors.push_back({&fragment, borderBox, scrolled});
      if (!fragment.Lines.empty())
      {
        ApplyStickyInlineOffsets(fragment, ancestors, viewport);
      }
      for (auto &child : fragment.Children)
      {
        auto childBox = child.BorderBoxRect;
        childBox.MoveBy(borderBox.Location() - scrolled);
        if (child.GeneratingBox->IsStickyPositioned() && !child.GeneratingBox->IsInlineBox())
        {
          auto offset = StickyPositionOffset(*child.GeneratingBox, childBox, ancestors, viewport);
          child.BorderBoxRect.Move(offset);
          childBox.Move(offset);
        }
        ApplyStickyOffsets(child, childBox, ancestors, viewport, scrollOffset);
      }
      ancestors.pop_back();
    }

    /// @brief A replaced box's natural size on the axes of @p writingMode, or its default size where it has
    /// none.
    KRYS_NODISCARD LayoutSize ReplacedNaturalSize(const ElementBox &box, WritingMode writingMode) noexcept
    {
      auto size = LayoutSize(box.HasIntrinsicWidth() ? box.IntrinsicWidth() : 0_lu,
                             box.HasIntrinsicHeight() ? box.IntrinsicHeight() : 0_lu);
      return writingMode.IsVertical() ? size.TransposedSize() : size;
    }

    /// @brief A replaced box's natural inline size over its block size on the axes of @p writingMode; null if
    /// it has no natural ratio.
    KRYS_NODISCARD Maybe<double> ReplacedNaturalRatio(const ElementBox &box, WritingMode writingMode) noexcept
    {
      auto ratio = box.NaturalRatio();
      return ratio && writingMode.IsVertical() ? Maybe<double>(1 / *ratio) : ratio;
    }

    /// @brief What the sizes in a replaced box's style are of, each if that's definite.
    struct ReplacedSizeBasis
    {
      /// @brief What percentages of its width are of, and of its height, and of its minimum and maximum
      /// heights.
      Maybe<LayoutUnit> Width;
      Maybe<LayoutUnit> Height;
      Maybe<LayoutUnit> HeightLimits;

      /// @brief How wide and how high its border box is if it fills its containing block, as `stretch` makes
      /// it.
      Maybe<LayoutUnit> StretchedWidth;
      Maybe<LayoutUnit> StretchedHeight;
    };

    /// @brief Sizes a replaced box's content: its specified width and height, with an auto one from the other
    /// by its ratio, or else its natural size, each then clamped by its min and max. With both auto, its
    /// natural width and height are first clamped by the min and max sizes the other axis transfers through
    /// the ratio, each axis on its own, so the ratio may not survive. One with a natural ratio but no natural
    /// width or height is as wide as its containing block lets it be.
    /// @see https://www.w3.org/TR/CSS2/visudet.html#inline-replaced-width
    /// @see https://www.w3.org/TR/CSS2/visudet.html#inline-replaced-height
    /// @see https://drafts.csswg.org/css-sizing-4/#aspect-ratio-size-transfers
    class ReplacedBoxSizer
    {
    private:
      struct Limits
      {
        Maybe<LayoutUnit> MinWidth;
        Maybe<LayoutUnit> MaxWidth;
        Maybe<LayoutUnit> MinHeight;
        Maybe<LayoutUnit> MaxHeight;
      };

      const css::ComputedStyle &_style;
      ReplacedSizeBasis _basis;
      LayoutUnit _horizontalBorderAndPadding;
      LayoutUnit _verticalBorderAndPadding;

      /// @brief Its natural size along its own axes, and whether it has each of them itself.
      LayoutSize _naturalSize;
      bool _hasNaturalWidth;
      bool _hasNaturalHeight;

      /// @brief Its width over its height, or 0 if it has no ratio, and whether that's of its border box.
      float _ratio {0};
      bool _isRatioOfBorderBox {false};

      /// @brief Whether it's a missing image with a ratio of its own.
      bool _hasMissingImageRatio;

    public:
      ReplacedBoxSizer(const ElementBox &box, const ReplacedSizeBasis &basis,
                       const BlockLayoutBoxEdges &edges, const MissingImageContent *missingImage) noexcept
          : _style(box.Style()), _basis(basis),
            _horizontalBorderAndPadding(edges.HorizontalBorderAndPadding()),
            _verticalBorderAndPadding(edges.VerticalBorderAndPadding()),
            _naturalSize(ReplacedNaturalSize(box, _style.GetWritingMode())),
            _hasNaturalWidth(_style.GetWritingMode().IsVertical() ? box.HasNaturalHeight()
                                                                  : box.HasNaturalWidth()),
            _hasNaturalHeight(_style.GetWritingMode().IsVertical() ? box.HasNaturalWidth()
                                                                   : box.HasNaturalHeight()),
            _hasMissingImageRatio(missingImage && missingImage->Ratio)
      {
        // Its ratio is its natural size's, unless it's a missing image with one of its own; `aspect-ratio`
        // gives it one in place of its natural one, or with `auto`, only if it has none, and then its natural
        // height comes from its natural width. A box with size containment has none (a natural ratio of 0).
        // @see https://drafts.csswg.org/css-sizing-4/#aspect-ratio
        _ratio = _hasMissingImageRatio
                   ? *missingImage->Ratio
                   : static_cast<float>(ReplacedNaturalRatio(box, _style.GetWritingMode()).value_or(0));
        const auto &aspectRatio = _style.AspectRatio();
        if (!aspectRatio.IsRatio() && !(aspectRatio.IsAutoAndRatio() && _ratio <= 0))
        {
          return;
        }
        _ratio = static_cast<float>(_style.LogicalAspectRatio());
        _isRatioOfBorderBox = _style.BoxSizingForAspectRatio() == css::computed::BoxSizing::BorderBox;
        if (HasRatio() && !_hasMissingImageRatio)
        {
          _naturalSize = _hasNaturalWidth || !_hasNaturalHeight
                           ? LayoutSize(_naturalSize.Width(), HeightForWidth(_naturalSize.Width()))
                           : LayoutSize(WidthForHeight(_naturalSize.Height()), _naturalSize.Height());
        }
      }

      /// @brief Its width over its height, if it has a ratio other than a missing image's own.
      KRYS_NODISCARD Maybe<double> Ratio() const noexcept
      {
        return HasRatio() && !_hasMissingImageRatio ? Maybe<double>(_ratio) : null;
      }

      KRYS_NODISCARD bool IsRatioOfBorderBox() const noexcept
      {
        return _isRatioOfBorderBox;
      }

      /// @brief Its content's size. A width or height it's given, as a flex item's, is its used one.
      KRYS_NODISCARD LayoutSize UsedSize(Maybe<LayoutUnit> givenWidth = null,
                                         Maybe<LayoutUnit> givenHeight = null) const noexcept
      {
        auto width = givenWidth ? givenWidth : WidthFromStyle(_style.LogicalWidth());
        auto height = givenHeight ? givenHeight : HeightFromStyle(_style.LogicalHeight(), _basis.Height);
        auto limits = givenWidth ? Limits {} : WidthLimits();
        if (!givenHeight)
        {
          AddHeightLimits(limits, width);
        }
        if (!givenWidth)
        {
          auto minIsContent = BlockLayoutIsContentSize(_style.LogicalMinWidth());
          auto maxIsContent = BlockLayoutIsContentSize(_style.LogicalMaxWidth());
          if (minIsContent || maxIsContent)
          {
            auto contentWidth = SizeWith(null, height, WithoutWidthLimits(limits)).Width();
            limits.MinWidth = minIsContent ? Maybe<LayoutUnit>(contentWidth) : limits.MinWidth;
            limits.MaxWidth = maxIsContent ? Maybe<LayoutUnit>(contentWidth) : limits.MaxWidth;
          }
        }
        return SizeWith(width, height, limits);
      }

      /// @brief How wide it is with an auto width that nothing limits, which is what `min-content`,
      /// `max-content` and `fit-content` make it, at the height it's given or its style's.
      KRYS_NODISCARD LayoutUnit ContentWidth(Maybe<LayoutUnit> givenHeight = null) const noexcept
      {
        auto height = givenHeight ? givenHeight : HeightFromStyle(_style.LogicalHeight(), _basis.Height);
        auto limits = Limits {};
        if (!givenHeight)
        {
          AddHeightLimits(limits, null);
        }
        return SizeWith(null, height, limits).Width();
      }

      /// @brief How high it is with an auto height that nothing limits, at the width it's given or its
      /// style's.
      KRYS_NODISCARD LayoutUnit ContentHeight(Maybe<LayoutUnit> givenWidth = null) const noexcept
      {
        return SizeWith(givenWidth ? givenWidth : WidthFromStyle(_style.LogicalWidth()), null,
                        givenWidth ? Limits {} : WidthLimits())
          .Height();
      }

    private:
      KRYS_NODISCARD static Limits WithoutWidthLimits(Limits limits) noexcept
      {
        limits.MinWidth = limits.MaxWidth = null;
        return limits;
      }

      KRYS_NODISCARD bool HasRatio() const noexcept
      {
        return _ratio > 0;
      }

      KRYS_NODISCARD LayoutUnit WidthForHeight(LayoutUnit height) const noexcept
      {
        return _isRatioOfBorderBox
                 ? std::max(0_lu, LayoutUnit((height + _verticalBorderAndPadding).ToFloat() * _ratio)
                                    - _horizontalBorderAndPadding)
                 : LayoutUnit(height.ToFloat() * _ratio);
      }

      KRYS_NODISCARD LayoutUnit HeightForWidth(LayoutUnit width) const noexcept
      {
        return _isRatioOfBorderBox
                 ? std::max(0_lu, LayoutUnit((width + _horizontalBorderAndPadding).ToFloat() / _ratio)
                                    - _verticalBorderAndPadding)
                 : LayoutUnit(width.ToFloat() / _ratio);
      }

      /// @brief The content width a size in its style gives; null if it's auto, or acts as that.
      template <typename TSize>
      KRYS_NODISCARD Maybe<LayoutUnit> WidthFromStyle(const TSize &size) const noexcept
      {
        if (size.IsFillAvailable())
        {
          return BlockLayoutNonNegative(Less(_basis.StretchedWidth, _horizontalBorderAndPadding));
        }
        return BlockLayoutContentSize(size, _basis.Width, _horizontalBorderAndPadding, _style);
      }

      /// @brief The same for a height, percentages being of @p basis.
      template <typename TSize>
      KRYS_NODISCARD Maybe<LayoutUnit> HeightFromStyle(const TSize &size,
                                                       Maybe<LayoutUnit> basis) const noexcept
      {
        if (size.IsFillAvailable())
        {
          return BlockLayoutNonNegative(Less(_basis.StretchedHeight, _verticalBorderAndPadding));
        }
        return BlockLayoutContentSize(size, basis, _verticalBorderAndPadding, _style);
      }

      KRYS_NODISCARD static Maybe<LayoutUnit> Less(Maybe<LayoutUnit> size, LayoutUnit part) noexcept
      {
        return size ? Maybe<LayoutUnit>(*size - part) : null;
      }

      /// @brief The limits its style puts on its width, but for its content's.
      KRYS_NODISCARD Limits WidthLimits() const noexcept
      {
        auto limits = Limits {};
        limits.MinWidth = WidthFromStyle(_style.LogicalMinWidth());
        limits.MaxWidth = WidthFromStyle(_style.LogicalMaxWidth());
        return limits;
      }

      /// @brief Adds those on its height to @p limits: its content's is the one its width, @p width, gives.
      void AddHeightLimits(Limits &limits, Maybe<LayoutUnit> width) const noexcept
      {
        auto limit = [&](const auto &size)
        {
          return BlockLayoutIsContentSize(size)
                   ? Maybe<LayoutUnit>(SizeWith(width, null, WithoutHeightLimits(limits)).Height())
                   : HeightFromStyle(size, _basis.HeightLimits);
        };
        auto minimum = limit(_style.LogicalMinHeight());
        limits.MaxHeight = limit(_style.LogicalMaxHeight());
        limits.MinHeight = minimum;
      }

      KRYS_NODISCARD static Limits WithoutHeightLimits(Limits limits) noexcept
      {
        limits.MinHeight = limits.MaxHeight = null;
        return limits;
      }

      /// @brief Its content's size with a width of @p width and a height of @p height, each auto if it's
      /// null, within @p limits.
      KRYS_NODISCARD LayoutSize SizeWith(Maybe<LayoutUnit> width, Maybe<LayoutUnit> height,
                                         const Limits &limits) const noexcept
      {
        const auto &[minWidth, maxWidth, minHeight, maxHeight] = limits;
        if (!width && !height && _naturalSize.Width() > 0 && _naturalSize.Height() > 0
            && !_hasMissingImageRatio)
        {
          // The min and max of one axis, carried to the other by the ratio; a max never below its min.
          auto transfer = [&](Maybe<LayoutUnit> minimum, Maybe<LayoutUnit> maximum, bool toWidth)
          {
            auto throughRatio = [&](LayoutUnit size)
            {
              return toWidth ? WidthForHeight(size) : HeightForWidth(size);
            };
            auto transferredMin = HasRatio() && minimum && *minimum > 0 ? throughRatio(*minimum) : 0_lu;
            auto transferredMax =
              HasRatio() && maximum ? std::max(transferredMin, throughRatio(*maximum)) : LayoutUnit::Max();
            return Pair<LayoutUnit, LayoutUnit> {transferredMin, transferredMax};
          };
          auto [widthMin, widthMax] = transfer(minHeight, maxHeight, true);
          auto [heightMin, heightMax] = transfer(minWidth, maxWidth, false);
          if (HasRatio() && (!_hasNaturalWidth || !_hasNaturalHeight))
          {
            auto usedWidth = _naturalSize.Width();
            if (!_hasNaturalWidth && _hasNaturalHeight)
            {
              usedWidth = WidthForHeight(BlockLayoutClamp(_naturalSize.Height(), minHeight, maxHeight));
            }
            else if (!_hasNaturalWidth && _basis.StretchedWidth)
            {
              usedWidth = std::max(0_lu, *_basis.StretchedWidth - _horizontalBorderAndPadding);
            }
            else if (!_hasNaturalWidth && !_style.LogicalWidth().IsPercentOrCalculated())
            {
              usedWidth = 0_lu;
            }
            usedWidth = BlockLayoutClamp(std::clamp(usedWidth, widthMin, widthMax), minWidth, maxWidth);
            auto usedHeight = _hasNaturalHeight ? std::clamp(_naturalSize.Height(), heightMin, heightMax)
                                                : HeightForWidth(usedWidth);
            return {usedWidth, BlockLayoutClamp(usedHeight, minHeight, maxHeight)};
          }
          return {
            BlockLayoutClamp(std::clamp(_naturalSize.Width(), widthMin, widthMax), minWidth, maxWidth),
            BlockLayoutClamp(std::clamp(_naturalSize.Height(), heightMin, heightMax), minHeight, maxHeight)};
        }
        if (height)
        {
          height = BlockLayoutClamp(*height, minHeight, maxHeight);
        }
        auto usedWidth = BlockLayoutClamp(width                  ? *width
                                          : height && HasRatio() ? WidthForHeight(*height)
                                                                 : _naturalSize.Width(),
                                          minWidth, maxWidth);
        // A missing image's own ratio applies only to a width it doesn't take from its size.
        auto ratioApplies = HasRatio() && !(_hasMissingImageRatio && usedWidth == _naturalSize.Width());
        return {usedWidth,
                height ? *height
                       : BlockLayoutClamp(ratioApplies ? HeightForWidth(usedWidth) : _naturalSize.Height(),
                                          minHeight, maxHeight)};
      }
    };

    /// @brief Whether @p box, block-level and in normal flow, mustn't overlap the floats beside it: it
    /// establishes a block formatting context, or it's replaced or a table.
    /// @see https://www.w3.org/TR/CSS2/visuren.html#bfc-next-to-float
    KRYS_NODISCARD bool AvoidsFloats(const ElementBox &box) noexcept
    {
      return IsBlockFormattingContextRoot(box) || box.IsReplacedBox()
             || box.Style().Display() == css::computed::Display::Table;
    }

    /// @brief The box establishing the block formatting context @p box is in, or @p box if it establishes
    /// one.
    KRYS_NODISCARD const ElementBox &BlockFormattingContextRootOf(const ElementBox &box) noexcept
    {
      // A flex container holds no floats: its items are roots of their own.
      const auto *root = &box;
      while (!root->EstablishesBlockFormattingContext())
      {
        root = &root->Parent();
      }
      return *root;
    }

    /// @brief Whether a list marker in @p style is a bullet, drawn rather than its text.
    KRYS_NODISCARD bool IsBulletMarker(const css::ComputedStyle &style) noexcept
    {
      const auto &listStyleType = style.ListStyleType();
      return listStyleType.IsDisc() || listStyleType.IsCircle() || listStyleType.IsSquare();
    }

    /// @brief How far a list marker's line reaches above and below its baseline for @p text in @p style:
    /// its primary font's ascent and descent with half the leading each, or with `line-height: normal`, the
    /// largest of those of the fonts the text uses that are taller than the primary one, as the render
    /// tree's markers measure them.
    KRYS_NODISCARD Pair<float, float> ListMarkerLayoutBounds(const css::ComputedStyle &style,
                                                             utf8_stringview text) noexcept
    {
      auto ascentAndDescent = [](const FontMetrics &metrics, float lineHeight)
      {
        auto ascent = std::round(metrics.Ascent);
        auto descent = std::round(metrics.Descent);
        auto halfLeading = (lineHeight - (ascent + descent)) / 2.f;
        return Pair<float, float> {std::floor(ascent + halfLeading), std::ceil(descent + halfLeading)};
      };
      const auto &primaryMetrics = style.MetricsOfPrimaryFont();
      if (!style.LineHeight().IsNormal())
      {
        return ascentAndDescent(primaryMetrics, std::floor(style.ComputedLineHeight()));
      }
      auto bounds = ascentAndDescent(primaryMetrics, std::round(primaryMetrics.LineSpacing));
      auto primaryHeight = std::round(primaryMetrics.Height());
      HashSet<RefPtr<const Font>> fallbackFonts;
      (void)style.GetFontCascade().Width(
        TextRun {.Text = text, .Direction = style.GetWritingMode().BidiDirection()}, &fallbackFonts);
      for (const auto &font : fallbackFonts)
      {
        const auto &metrics = font->Metrics();
        if (primaryHeight >= std::floor(metrics.Height()))
        {
          continue;
        }
        auto fallbackBounds = ascentAndDescent(metrics, std::round(metrics.LineSpacing));
        bounds.first = std::max(bounds.first, fallbackBounds.first);
        bounds.second = std::max(bounds.second, fallbackBounds.second);
      }
      return bounds;
    }

    /// @brief A cell's place in its row group's grid of slots, in the table's effective columns (each
    /// spanning the columns between two places where a cell ends, as the render tree's do).
    /// @see https://html.spec.whatwg.org/multipage/tables.html#forming-a-table
    struct TableGridCell
    {
      const ElementBox *Box {nullptr};

      /// @brief The row it starts in, in its row group.
      size_t Row {0};

      size_t RowSpan {1};

      /// @brief The effective column it starts in, and how many it spans.
      size_t Column {0};

      size_t ColumnSpan {1};

      /// @brief How many columns its `colspan` spans.
      size_t ColSpanAttribute {1};

      /// @brief The column it starts in, counting each column rather than effective ones.
      size_t RealColumn {0};
    };

    /// @brief A column or column group, in the order the render tree walks them: each column group, then its
    /// columns.
    struct TableGridColumn
    {
      const ElementBox *Box {nullptr};

      /// @brief The column group a column is in.
      const ElementBox *Group {nullptr};

      /// @brief Whether it's a column group, and if so whether it has columns, which stand for it.
      bool IsGroup {false};

      bool IsGroupWithColumns {false};

      /// @brief How many columns it spans, from its `span`.
      size_t Span {1};

      /// @brief Whether boxes come before and after it in its parent.
      bool HasPreviousSibling {false};

      bool HasNextSibling {false};
    };

    struct TableGridRowGroup
    {
      const ElementBox *RowGroup {nullptr};
      List<const ElementBox *> Rows;

      /// @brief Its cells in tree order.
      List<TableGridCell> Cells;

      /// @brief The first cell placed in each slot, by row and effective column.
      List<List<Maybe<size_t>>> Slots;
    };

    struct TableGrid
    {
      /// @brief The row groups in the order they're laid out: the first header group, the body groups, then
      /// the first footer group.
      List<TableGridRowGroup> RowGroups;

      /// @brief How many effective columns it has.
      size_t ColumnCount {0};

      /// @brief Where each effective column ends, in columns.
      List<size_t> ColumnEnds;

      /// @brief Its columns and column groups.
      List<TableGridColumn> Columns;

      /// @brief Its captions, in tree order.
      List<const ElementBox *> Captions;

      /// @brief Its first body row group, neither the header nor the footer, if it has one.
      Maybe<size_t> FirstBody;
    };

    /// @brief How many columns and rows @p cell spans, from its `colspan` (or MathML's `columnspan`) and
    /// `rowspan`.
    KRYS_NODISCARD Pair<size_t, size_t> TableCellSpans(const BoxTree &tree, const ElementBox &cell) noexcept
    {
      auto *element = tree.GeneratingElement(cell);
      auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
      if (auto *cellElement = htmlElement ? DynamicDowncast<HTMLTableCellElement>(*htmlElement) : nullptr)
      {
        return {cellElement->ColSpan(), cellElement->RowSpan()};
      }
      if (auto *mathCell = element ? DynamicDowncast<MathMLElement>(*element) : nullptr)
      {
        return {mathCell->ColSpan(), mathCell->RowSpan()};
      }
      return {1, 1};
    }

    /// @brief Places a table's cells in its row groups' slots as HTML's table model does: each after the
    /// slots in its row that cells from rows above take, its rows spanned ending with its row group (all of
    /// the rest of it for `rowspan=0`).
    /// @see https://html.spec.whatwg.org/multipage/tables.html#algorithm-for-processing-rows
    KRYS_NODISCARD TableGrid BuildTableGrid(const BoxTree &tree, const ElementBox &table) noexcept
    {
      auto grid = TableGrid {};
      auto span = [&](const ElementBox &column) -> size_t
      {
        auto *element = tree.GeneratingElement(column);
        auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
        auto *columnElement = htmlElement ? DynamicDowncast<HTMLTableColElement>(*htmlElement) : nullptr;
        return columnElement ? columnElement->Span() : 1;
      };
      auto addColumn = [&](const ElementBox &column, const ElementBox *group)
      {
        auto isGroup = column.Style().Display() == css::computed::Display::TableColumnGroup;
        grid.Columns.push_back({&column, group, isGroup, isGroup && column.FirstChild(), span(column),
                                column.PreviousSibling() != nullptr, column.NextSibling() != nullptr});
      };
      const ElementBox *header = nullptr;
      const ElementBox *footer = nullptr;
      List<const ElementBox *> bodies;
      for (auto *child = table.FirstChild(); child; child = child->NextSibling())
      {
        const auto &rowGroup = Downcast<ElementBox>(*child);
        auto display = rowGroup.Style().Display();
        if (display == css::computed::Display::TableCaption)
        {
          grid.Captions.push_back(&rowGroup);
        }
        else if (display == css::computed::Display::TableColumn)
        {
          addColumn(rowGroup, nullptr);
        }
        else if (display == css::computed::Display::TableColumnGroup)
        {
          addColumn(rowGroup, nullptr);
          for (auto *column = rowGroup.FirstChild(); column; column = column->NextSibling())
          {
            addColumn(Downcast<ElementBox>(*column), &rowGroup);
          }
        }
        else if (display == css::computed::Display::TableHeaderGroup && !header)
        {
          header = &rowGroup;
        }
        else if (display == css::computed::Display::TableFooterGroup && !footer)
        {
          footer = &rowGroup;
        }
        else
        {
          bodies.push_back(&rowGroup);
        }
      }
      if (!bodies.empty())
      {
        grid.FirstBody = header ? 1 : 0;
      }
      if (header)
      {
        bodies.insert(bodies.begin(), header);
      }
      if (footer)
      {
        bodies.push_back(footer);
      }

      // Cells are placed in columns first, which become effective columns once every cell's end is known.
      List<size_t> columnEnds;
      for (const auto *rowGroup : bodies)
      {
        auto &gridRowGroup = grid.RowGroups.emplace_back();
        gridRowGroup.RowGroup = rowGroup;
        for (auto *row = rowGroup->FirstChild(); row; row = row->NextSibling())
        {
          gridRowGroup.Rows.push_back(&Downcast<ElementBox>(*row));
        }
        auto rowCount = gridRowGroup.Rows.size();
        // The row each column is taken until, by the cells from rows above.
        List<size_t> takenUntil;
        for (size_t rowIndex = 0; rowIndex < rowCount; ++rowIndex)
        {
          size_t column = 0;
          for (auto *cell = gridRowGroup.Rows[rowIndex]->FirstChild(); cell; cell = cell->NextSibling())
          {
            while (column < takenUntil.size() && takenUntil[column] > rowIndex)
            {
              ++column;
            }
            const auto &cellBox = Downcast<ElementBox>(*cell);
            auto [columnSpan, rowSpan] = TableCellSpans(tree, cellBox);
            rowSpan = rowSpan ? std::min(rowSpan, rowCount - rowIndex) : rowCount - rowIndex;
            takenUntil.resize(std::max(takenUntil.size(), column + columnSpan));
            for (auto taken = column; taken < column + columnSpan; ++taken)
            {
              takenUntil[taken] = rowIndex + rowSpan;
            }
            gridRowGroup.Cells.push_back(
              {&cellBox, rowIndex, rowSpan, column, columnSpan, columnSpan, column});
            columnEnds.push_back(column + columnSpan);
            column += columnSpan;
          }
        }
      }
      // The fixed table layout splits and adds columns where columns and column groups end too.
      if (css::computed::IsFixedTableLayout(table.Style()))
      {
        size_t end = 0;
        for (const auto &column : grid.Columns)
        {
          if (!column.IsGroupWithColumns)
          {
            end += column.Span;
            columnEnds.push_back(end);
          }
        }
      }
      std::ranges::sort(columnEnds);
      columnEnds.erase(std::unique(columnEnds.begin(), columnEnds.end()), columnEnds.end());
      grid.ColumnCount = columnEnds.size();
      grid.ColumnEnds = columnEnds;
      for (auto &rowGroup : grid.RowGroups)
      {
        for (auto &cell : rowGroup.Cells)
        {
          // A cell starts where another ends (or at 0), and ends at an effective column's end.
          auto start =
            static_cast<size_t>(std::ranges::upper_bound(columnEnds, cell.Column) - columnEnds.begin());
          auto end = static_cast<size_t>(std::ranges::lower_bound(columnEnds, cell.Column + cell.ColumnSpan)
                                         - columnEnds.begin());
          cell.Column = start;
          cell.ColumnSpan = end - start + 1;
        }
        rowGroup.Slots.assign(rowGroup.Rows.size(), List<Maybe<size_t>>(grid.ColumnCount));
        for (size_t index = 0; index < rowGroup.Cells.size(); ++index)
        {
          const auto &cell = rowGroup.Cells[index];
          for (auto row = cell.Row; row < cell.Row + cell.RowSpan; ++row)
          {
            for (auto column = cell.Column; column < cell.Column + cell.ColumnSpan; ++column)
            {
              if (!rowGroup.Slots[row][column])
              {
                rowGroup.Slots[row][column] = index;
              }
            }
          }
        }
      }
      return grid;
    }

    /// @brief The column or column group with no columns that column @p column (counting each column) is in,
    /// and whether it's at its start or end, as the render tree finds it.
    struct TableColumnPosition
    {
      size_t Index {0};
      bool IsStart {false};
      bool IsEnd {false};
    };

    KRYS_NODISCARD Maybe<TableColumnPosition> TableColumnAt(const TableGrid &grid, size_t column) noexcept
    {
      size_t count = 0;
      for (size_t index = 0; index < grid.Columns.size(); ++index)
      {
        const auto &entry = grid.Columns[index];
        if (entry.IsGroupWithColumns)
        {
          continue;
        }
        auto start = count;
        count += entry.Span;
        if (count > column)
        {
          return TableColumnPosition {index, start == column, start + entry.Span - 1 == column};
        }
      }
      return {};
    }

    /// @brief The effective column that column @p column is in.
    KRYS_NODISCARD size_t TableEffectiveColumnOf(const TableGrid &grid, size_t column) noexcept
    {
      return static_cast<size_t>(std::ranges::upper_bound(grid.ColumnEnds, column) - grid.ColumnEnds.begin());
    }

    /// @brief How many columns the effective column @p column spans.
    KRYS_NODISCARD size_t TableEffectiveColumnSpan(const TableGrid &grid, size_t column) noexcept
    {
      return grid.ColumnEnds[column] - (column ? grid.ColumnEnds[column - 1] : 0);
    }

    enum class TableColumnWidthType : uint8
    {
      Auto,
      Fixed,
      Percent,
    };

    /// @brief The width a cell or column asks for: a fixed width (its used value) or a percentage, or auto.
    struct TableCellWidth
    {
      TableColumnWidthType Type {TableColumnWidthType::Auto};
      float Value {0};
      bool IsCalculated {false};
    };

    /// @brief The width @p box, a cell's or column's, asks for along its table's inline axis, within its
    /// fixed minimum and maximum widths, or for a percentage, its maximum percentage.
    /// @see https://drafts.csswg.org/css-tables-3/#outer-max-content
    /// @see https://drafts.csswg.org/css-tables-3/#percentage-contribution
    KRYS_NODISCARD TableCellWidth TableWidthOf(const Box &box) noexcept
    {
      const auto &style = box.Style();
      const auto &width = BlockLayoutFlowWidth(box);
      const auto &maximumWidth = BlockLayoutFlowMaxWidth(box);
      if (auto fixed = width.TryFixed())
      {
        auto zoom = style.UsedZoomForLength();
        auto used = css::ToUsed<float>(*fixed, zoom);
        if (auto maximum = maximumWidth.TryFixed())
        {
          used = std::min(used, css::ToUsed<float>(*maximum, zoom));
        }
        if (auto minimum = BlockLayoutFlowMinWidth(box).TryFixed())
        {
          used = std::max(used, css::ToUsed<float>(*minimum, zoom));
        }
        return {TableColumnWidthType::Fixed, used};
      }
      if (auto percentage = width.TryPercentage())
      {
        auto maximum = maximumWidth.TryPercentage();
        return {TableColumnWidthType::Percent,
                maximum ? std::min(percentage->Value, maximum->Value) : percentage->Value};
      }
      return {TableColumnWidthType::Auto, 0, width.IsCalculated()};
    }

    /// @brief The width @p cell asks for, as the render tree takes it: its own, or if that's auto, its
    /// columns', whose fixed widths are its border box's (@p borderAndPadding being its borders and padding).
    KRYS_NODISCARD TableCellWidth TableCellSpecifiedWidth(const TableGrid &grid, const TableGridCell &cell,
                                                          LayoutUnit borderAndPadding) noexcept
    {
      if (!BlockLayoutFlowWidth(*cell.Box).IsAuto())
      {
        return TableWidthOf(*cell.Box);
      }
      auto column = TableColumnAt(grid, cell.RealColumn);
      if (!column)
      {
        return {};
      }
      auto sum = 0_lu;
      for (size_t count = 0, index = column->Index;
           count < cell.ColSpanAttribute && index < grid.Columns.size(); ++count, ++index)
      {
        auto columnWidth = TableWidthOf(*grid.Columns[index].Box);
        if (columnWidth.Type != TableColumnWidthType::Fixed)
        {
          return cell.ColSpanAttribute > 1 ? TableCellWidth {} : columnWidth;
        }
        sum += LayoutUnit(columnWidth.Value);
      }
      return {TableColumnWidthType::Fixed,
              (sum > 0 ? std::max(0_lu, sum - borderAndPadding) : sum).ToFloat()};
    }

    /// @brief What an automatic table layout knows of a column: its cells' minimum and maximum widths, the
    /// width they ask for, and the width it gets.
    /// @see https://www.w3.org/TR/CSS2/tables.html#auto-table-layout
    struct TableColumnLayout
    {
      /// @brief What the cells that span only it need and ask for.
      float CellMinimum {0};
      float CellMaximum {0};
      TableColumnWidthType CellType {TableColumnWidthType::Auto};

      /// @brief A fixed width's border box width, or a percentage.
      float CellWidth {0};

      /// @brief The same, once the cells spanning it and others have their share.
      float Minimum {0};
      float Maximum {0};
      TableColumnWidthType Type {TableColumnWidthType::Auto};
      float Width {0};

      /// @brief Whether none of its cells has content, borders, padding or a background.
      bool EmptyCellsOnly {true};

      float Computed {0};
    };

    /// @brief A table's widths: its columns', and its own minimum and maximum border box widths.
    struct TableWidths
    {
      List<TableColumnLayout> Columns;
      IntrinsicWidths Widths;

      /// @brief Its borders, padding and border spacing across.
      LayoutUnit BordersPaddingAndSpacing;

      /// @brief The width its percentage columns would make it.
      LayoutUnit ScaledWidth;

      bool HasPercent {false};
    };

    /// @brief A table's horizontal and vertical border spacing.
    KRYS_NODISCARD LayoutSize TableBorderSpacing(const css::ComputedStyle &style) noexcept
    {
      if (style.BorderCollapse() == css::computed::BorderCollapse::Collapse)
      {
        return {};
      }
      auto zoom = style.UsedZoomForLength();
      return {css::ToUsed<LayoutUnit>(style.BorderSpacing()->Width(), zoom),
              css::ToUsed<LayoutUnit>(style.BorderSpacing()->Height(), zoom)};
    }

    /// @brief The height a table row asks for, as the render tree takes it: its own, or the largest of its
    /// single-row cells' fixed heights or percentages, a percentage winning over a fixed height.
    struct TableRowHeight
    {
      Maybe<float> Fixed;
      Maybe<float> Percent;

      KRYS_NODISCARD bool IsAuto() const noexcept
      {
        return !Fixed && !Percent;
      }
    };

    KRYS_NODISCARD TableRowHeight TableRowSpecifiedHeight(const ElementBox &row,
                                                          const List<const ElementBox *> &cells) noexcept
    {
      auto height = TableRowHeight {};
      const auto &rowHeight = row.Style().LogicalHeight();
      if (auto fixed = rowHeight.TryFixed())
      {
        height.Fixed = css::ToUsed<float>(*fixed, row.Style().UsedZoomForLength());
      }
      else if (auto percentage = rowHeight.TryPercentage())
      {
        height.Percent = percentage->Value;
      }
      for (const auto *cell : cells)
      {
        const auto &cellHeight = BlockLayoutFlowHeight(*cell);
        if (auto percentage = cellHeight.TryPercentage(); percentage && percentage->Value > 0)
        {
          if (!height.Percent || *height.Percent < percentage->Value)
          {
            height.Percent = percentage->Value;
          }
        }
        else if (auto fixed = cellHeight.TryFixed(); fixed && fixed->IsPositive())
        {
          auto value = css::ToUsed<float>(*fixed, cell->Style().UsedZoomForLength());
          if (height.IsAuto() || (height.Fixed && !height.Percent && *height.Fixed < value))
          {
            height.Fixed = value;
          }
        }
      }
      return height;
    }

    /// @brief Gives a row group's rows @p extra height as the render tree does: rows with percentages first,
    /// up to their share of the row group's new height, then rows with auto heights equally, then all the
    /// rows in proportion to their heights. @p rowPositions are where each row starts, and the last where
    /// they end.
    void DistributeExtraTableRowHeight(List<LayoutUnit> &rowPositions, const List<TableRowHeight> &rowHeights,
                                       LayoutUnit extra, bool hasNextSibling) noexcept
    {
      auto rowCount = rowHeights.size();
      if (!extra || !rowCount || (!rowPositions[rowCount] && hasNextSibling))
      {
        return;
      }
      size_t autoCount = 0;
      auto totalPercent = 0;
      for (const auto &height : rowHeights)
      {
        if (height.IsAuto())
        {
          ++autoCount;
        }
        else if (height.Percent)
        {
          totalPercent += static_cast<int32>(*height.Percent);
        }
      }

      if (totalPercent)
      {
        auto totalHeight = rowPositions[rowCount] + extra;
        auto added = 0_lu;
        totalPercent = std::min(totalPercent, 100);
        auto rowHeight = rowPositions[1] - rowPositions[0];
        for (size_t row = 0; row < rowCount; ++row)
        {
          if (auto percent = rowHeights[row].Percent; totalPercent > 0 && percent)
          {
            // A row never shrinks.
            auto toAdd =
              std::max(0_lu, std::min(extra, LayoutUnit((totalHeight * *percent / 100) - rowHeight)));
            added += toAdd;
            extra -= toAdd;
            totalPercent -= static_cast<int32>(*percent);
          }
          if (row < rowCount - 1)
          {
            rowHeight = rowPositions[row + 2] - rowPositions[row + 1];
          }
          rowPositions[row + 1] += added;
        }
      }

      if (autoCount)
      {
        auto added = 0_lu;
        for (size_t row = 0; row < rowCount; ++row)
        {
          if (autoCount > 0 && rowHeights[row].IsAuto())
          {
            auto toAdd = extra / static_cast<int32>(autoCount);
            added += toAdd;
            extra -= toAdd;
            --autoCount;
          }
          rowPositions[row + 1] += added;
        }
      }

      if (extra > 0 && rowPositions[rowCount])
      {
        auto totalRowHeight = rowPositions[rowCount];
        auto added = 0_lu;
        auto previousPosition = rowPositions[0];
        for (size_t row = 0; row < rowCount; ++row)
        {
          added += extra * (rowPositions[row + 1] - previousPosition) / totalRowHeight;
          previousPosition = rowPositions[row + 1];
          rowPositions[row + 1] += added;
        }
      }
    }

    /// @brief Whether @p cell hides its backgrounds and borders for `empty-cells: hide`, in the separated
    /// borders model: it has no boxes but white space that collapses away, as the render tree has no
    /// renderers for it.
    /// @see https://www.w3.org/TR/CSS2/tables.html#empty-cells
    KRYS_NODISCARD bool TableCellHidesEmptyCell(const ElementBox &cell, bool collapsed) noexcept
    {
      if (collapsed || cell.Style().EmptyCells() != css::computed::EmptyCells::Hide)
      {
        return false;
      }
      for (auto *child = cell.FirstChild(); child; child = child->NextSibling())
      {
        auto *text = DynamicDowncast<InlineTextBox>(*child);
        if (!text || !css::computed::CollapsesWhiteSpace(text->Style().WhiteSpaceCollapse())
            || !std::ranges::all_of(text->Content(),
                                    [](char8_t character)
                                    {
                                      return character == u8' ' || character == u8'\t' || character == u8'\n'
                                             || character == u8'\r' || character == u8'\f';
                                    }))
        {
          return false;
        }
      }
      return true;
    }

    /// @brief Moves everything in @p fragment down by @p offset.
    void MoveTableCellContent(BoxFragment &fragment, LayoutUnit offset) noexcept
    {
      for (auto &child : fragment.Children)
      {
        child.BorderBoxRect.Move(0_lu, offset);
        if (child.ColumnRowTop)
        {
          *child.ColumnRowTop += offset;
        }
      }
      for (auto &columnSet : fragment.ColumnSets)
      {
        columnSet.Top += offset;
      }
      for (auto &line : fragment.Lines)
      {
        line.LineBoxRect.Move(0_lu, offset);
        line.RootInlineBoxRect.Move(0_lu, offset);
        line.ScrollableOverflow.Move(0_lu, offset);
        line.ContentTop += offset;
        line.ContentBottom += offset;
        if (line.EllipsisRect)
        {
          line.EllipsisRect->Move(0_lu, offset);
        }
        for (auto &item : line.Items)
        {
          item.Rect.Move(0_lu, offset);
          item.InkOverflow.Move(0_lu, offset);
          item.TextTop += offset.ToFloat();
        }
      }
    }

    enum class TableBorderSide : uint8
    {
      Top,
      Right,
      Bottom,
      Left,
    };

    KRYS_NODISCARD const css::computed::BorderSide &TableBorderSideOf(const css::ComputedStyle &style,
                                                                      TableBorderSide side) noexcept
    {
      switch (side)
      {
        case TableBorderSide::Top:    return style.BorderTop();
        case TableBorderSide::Right:  return style.BorderRight();
        case TableBorderSide::Bottom: return style.BorderBottom();
        case TableBorderSide::Left:   return style.BorderLeft();
      }
      return style.BorderTop();
    }

    /// @brief The border @p box has on @p side, competing in a border conflict as a box of @p precedence.
    KRYS_NODISCARD CollapsedBorder TableCollapsedBorderOf(const ElementBox &box, TableBorderSide side,
                                                          BorderPrecedence precedence) noexcept
    {
      const auto &style = box.Style();
      constexpr Array<css::PropertyId, 4> colourProperties {
        css::PropertyId::BorderTopColor, css::PropertyId::BorderRightColor,
        css::PropertyId::BorderBottomColor, css::PropertyId::BorderLeftColor};
      return {TableBorderSideOf(style, side),
              style.ColorResolvingCurrentColor(colourProperties[static_cast<size_t>(side)]), precedence,
              style.UsedZoomForLength()};
    }

    /// @brief Whether @p first loses a border conflict to @p second: `hidden` wins, `none` loses, then the
    /// wider border, then the style earlier in `double`, `solid`, `dashed`, `dotted`, `ridge`, `outset`,
    /// `groove`, `inset`, then the box nearer the cell.
    /// @see https://www.w3.org/TR/CSS2/tables.html#border-conflict-resolution
    KRYS_NODISCARD bool CollapsedBorderLoses(const CollapsedBorder &first,
                                             const CollapsedBorder &second) noexcept
    {
      if (!second.Exists())
      {
        return false;
      }
      if (!first.Exists())
      {
        return true;
      }
      if (first.Style() == css::computed::BorderStyle::Hidden)
      {
        return false;
      }
      if (second.Style() == css::computed::BorderStyle::Hidden)
      {
        return true;
      }
      if (second.Style() == css::computed::BorderStyle::None)
      {
        return false;
      }
      if (first.Style() == css::computed::BorderStyle::None)
      {
        return true;
      }
      if (first.Width() != second.Width())
      {
        return first.Width() < second.Width();
      }
      if (first.Style() != second.Style())
      {
        return first.Style() < second.Style();
      }
      return first.Precedence() < second.Precedence();
    }

    /// @brief The border that wins between @p first and @p second (@p first on a tie), or none if it's
    /// `hidden`.
    KRYS_NODISCARD CollapsedBorder ChooseCollapsedBorder(const CollapsedBorder &first,
                                                         const CollapsedBorder &second) noexcept
    {
      const auto &border = CollapsedBorderLoses(first, second) ? second : first;
      return border.Style() == css::computed::BorderStyle::Hidden ? CollapsedBorder() : border;
    }

    /// @brief The borders that win at a cell's sides in the collapsing border model.
    struct TableCellCollapsedBorders
    {
      CollapsedBorder Top;
      CollapsedBorder Right;
      CollapsedBorder Bottom;
      CollapsedBorder Left;

      /// @brief The part of each inside the cell, which its border box takes.
      BlockLayoutEdges Border;
    };

    /// @brief A table's borders in the collapsing border model.
    struct TableCollapsedBorders
    {
      /// @brief Each row group's cells' borders, in tree order.
      List<List<TableCellCollapsedBorders>> Cells;

      /// @brief The part of the borders at the table's sides inside it, which its border box takes.
      BlockLayoutEdges TableBorder;
    };

    /// @brief The borders that win at each cell's sides in @p table's collapsing border model, and how much
    /// of them the cells and the table take, as the render tree resolves them: each competing with its
    /// neighbouring cell's, then its row's and row group's and the table's at the table's sides. Nothing if
    /// @p table's borders are separate.
    /// @see https://www.w3.org/TR/CSS2/tables.html#collapsing-borders
    KRYS_NODISCARD Maybe<TableCollapsedBorders> ResolveTableCollapsedBorders(const ElementBox &table,
                                                                             const TableGrid &grid) noexcept
    {
      const auto &style = table.Style();
      if (style.BorderCollapse() != css::computed::BorderCollapse::Collapse)
      {
        return {};
      }
      // The conflicts are resolved by the grid's sides: Top and Bottom below are its block start and end,
      // Left and Right its inline start and end, which the table's writing mode puts on the boxes' sides.
      auto writingMode = style.GetWritingMode();
      auto rightToLeft = !writingMode.IsBidiLTR();
      auto physical = [&](TableBorderSide side)
      {
        auto logicalSide = side == TableBorderSide::Top      ? LogicalBoxSide::BlockStart
                           : side == TableBorderSide::Bottom ? LogicalBoxSide::BlockEnd
                           : side == TableBorderSide::Left   ? LogicalBoxSide::InlineStart
                                                             : LogicalBoxSide::InlineEnd;
        switch (MapSideLogicalToPhysical(writingMode, logicalSide))
        {
          case BoxSide::Top:    return TableBorderSide::Top;
          case BoxSide::Right:  return TableBorderSide::Right;
          case BoxSide::Bottom: return TableBorderSide::Bottom;
          case BoxSide::Left:   break;
        }
        return TableBorderSide::Left;
      };
      // Whether the half of a border on the box side @p side, a logical side of block layout's, is on its
      // physical top or left, where a cell rounds it up and the table down.
      auto onTopOrLeft = [&](LogicalBoxSide side)
      {
        auto physicalSide = BlockLayoutPhysicalSide(writingMode, side);
        return physicalSide == BoxSide::Top || physicalSide == BoxSide::Left;
      };
      auto borderOf = [&](const ElementBox &box, TableBorderSide side, BorderPrecedence precedence)
      {
        return TableCollapsedBorderOf(box, physical(side), precedence);
      };
      auto deviceScaleFactor = style.DeviceScaleFactor();
      auto half = [&](const CollapsedBorder &border, bool roundUp)
      {
        return border.Exists() ? CollapsedBorder::AdjustedCollapsedBorderWidth(border.Width().ToFloat(),
                                                                               deviceScaleFactor, roundUp)
                               : 0_lu;
      };
      auto cellAt = [&](size_t group, size_t row, size_t column) -> const TableGridCell *
      {
        const auto &rowGroup = grid.RowGroups[group];
        if (row >= rowGroup.Rows.size() || column >= grid.ColumnCount)
        {
          return nullptr;
        }
        auto index = rowGroup.Slots[row][column];
        return index ? &rowGroup.Cells[*index] : nullptr;
      };
      auto groupAbove = [&](size_t group) -> Maybe<size_t>
      {
        while (group-- > 0)
        {
          if (!grid.RowGroups[group].Rows.empty())
          {
            return group;
          }
        }
        return {};
      };
      auto groupBelow = [&](size_t group) -> Maybe<size_t>
      {
        for (++group; group < grid.RowGroups.size(); ++group)
        {
          if (!grid.RowGroups[group].Rows.empty())
          {
            return group;
          }
        }
        return {};
      };

      // Each border competes with the next in turn, until a hidden one ends it.
      struct Conflict
      {
        CollapsedBorder Result;

        /// @brief Competes with @p other, which wins a tie if @p otherFirst is set.
        void Against(const CollapsedBorder &other, bool otherFirst = false) noexcept
        {
          if (Result.Exists())
          {
            Result = otherFirst ? ChooseCollapsedBorder(other, Result) : ChooseCollapsedBorder(Result, other);
          }
        }
      };

      auto columnEntry = [&](size_t column) -> Pair<const TableGridColumn *, Maybe<TableColumnPosition>>
      {
        auto position = TableColumnAt(grid, column);
        return {position ? &grid.Columns[position->Index] : nullptr, position};
      };
      // The column's border on @p side, and its column group's if it's on its edge, or a column group's with
      // no columns if @p side is its edge.
      auto againstColumn = [&](Conflict &conflict, size_t column, TableBorderSide side, bool otherFirst)
      {
        auto [entry, position] = columnEntry(column);
        if (!entry)
        {
          return;
        }
        auto isStartSide = side == TableBorderSide::Left;
        if (entry->IsGroup)
        {
          if (isStartSide ? position->IsStart : position->IsEnd)
          {
            conflict.Against(borderOf(*entry->Box, side, BorderPrecedence::ColumnGroup), otherFirst);
          }
          return;
        }
        conflict.Against(borderOf(*entry->Box, side, BorderPrecedence::Column), otherFirst);
        if (entry->Group && !(isStartSide ? entry->HasPreviousSibling : entry->HasNextSibling))
        {
          conflict.Against(borderOf(*entry->Group, side, BorderPrecedence::ColumnGroup), otherFirst);
        }
      };
      // At the table's top or bottom, its column's and column group's.
      auto againstColumnEnds = [&](Conflict &conflict, size_t column, TableBorderSide side)
      {
        auto [entry, position] = columnEntry(column);
        if (entry)
        {
          conflict.Against(borderOf(*entry->Box, side, BorderPrecedence::Column));
          if (entry->Group)
          {
            conflict.Against(borderOf(*entry->Group, side, BorderPrecedence::ColumnGroup));
          }
        }
      };

      // A cell's left border competes with the cell before's right one, which wins a tie, then at the table's
      // left its row's and row group's, its column's, the column before's, and the table's.
      auto left = [&](size_t group, const TableGridCell &cell)
      {
        const auto &rowGroup = grid.RowGroups[group];
        auto conflict = Conflict {borderOf(*cell.Box, TableBorderSide::Left, BorderPrecedence::Cell)};
        const auto *before = cell.Column ? cellAt(group, cell.Row, cell.Column - 1) : nullptr;
        if (before)
        {
          conflict.Against(borderOf(*before->Box, TableBorderSide::Right, BorderPrecedence::Cell), true);
        }
        auto isAtTable = !cell.Column;
        if (isAtTable)
        {
          conflict.Against(borderOf(*rowGroup.Rows[cell.Row], TableBorderSide::Left, BorderPrecedence::Row));
          conflict.Against(borderOf(*rowGroup.RowGroup, TableBorderSide::Left, BorderPrecedence::RowGroup));
        }
        againstColumn(conflict, cell.RealColumn, TableBorderSide::Left, false);
        if (before)
        {
          againstColumn(conflict, cell.RealColumn - 1, TableBorderSide::Right, true);
        }
        if (isAtTable)
        {
          conflict.Against(borderOf(table, TableBorderSide::Left, BorderPrecedence::Table));
        }
        return conflict.Result;
      };
      auto right = [&](size_t group, const TableGridCell &cell)
      {
        const auto &rowGroup = grid.RowGroups[group];
        auto conflict = Conflict {borderOf(*cell.Box, TableBorderSide::Right, BorderPrecedence::Cell)};
        auto isAtTable = cell.Column + cell.ColumnSpan >= grid.ColumnCount;
        if (const auto *after = isAtTable ? nullptr : cellAt(group, cell.Row, cell.Column + cell.ColumnSpan))
        {
          conflict.Against(borderOf(*after->Box, TableBorderSide::Left, BorderPrecedence::Cell));
        }
        if (isAtTable)
        {
          conflict.Against(borderOf(*rowGroup.Rows[cell.Row], TableBorderSide::Right, BorderPrecedence::Row));
          conflict.Against(borderOf(*rowGroup.RowGroup, TableBorderSide::Right, BorderPrecedence::RowGroup));
        }
        againstColumn(conflict, cell.RealColumn + cell.ColSpanAttribute - 1, TableBorderSide::Right, false);
        if (!isAtTable)
        {
          againstColumn(conflict, cell.RealColumn + cell.ColSpanAttribute, TableBorderSide::Left, false);
        }
        if (isAtTable)
        {
          conflict.Against(borderOf(table, TableBorderSide::Right, BorderPrecedence::Table));
        }
        return conflict.Result;
      };
      // A cell's top border competes with the cell above's bottom one, then its row's top, the row above's
      // bottom and, in its row group's first row, its row group's top and the row group above's bottom, or
      // its column's top and the table's. The ones above win a tie.
      auto top = [&](size_t group, const TableGridCell &cell)
      {
        const auto &rowGroup = grid.RowGroups[group];
        auto conflict = Conflict {borderOf(*cell.Box, TableBorderSide::Top, BorderPrecedence::Cell)};
        const TableGridCell *above = nullptr;
        const ElementBox *rowAbove = nullptr;
        if (cell.Row)
        {
          above = cellAt(group, cell.Row - 1, cell.Column);
          rowAbove = rowGroup.Rows[cell.Row - 1];
        }
        else if (auto previous = groupAbove(group))
        {
          above = cellAt(*previous, grid.RowGroups[*previous].Rows.size() - 1, cell.Column);
          rowAbove = grid.RowGroups[*previous].Rows.back();
        }
        if (above)
        {
          conflict.Against(borderOf(*above->Box, TableBorderSide::Bottom, BorderPrecedence::Cell), true);
        }
        conflict.Against(borderOf(*rowGroup.Rows[cell.Row], TableBorderSide::Top, BorderPrecedence::Row));
        if (above)
        {
          conflict.Against(borderOf(*rowAbove, TableBorderSide::Bottom, BorderPrecedence::Row), true);
        }
        if (cell.Row)
        {
          return conflict.Result;
        }
        conflict.Against(borderOf(*rowGroup.RowGroup, TableBorderSide::Top, BorderPrecedence::RowGroup));
        if (auto previous = groupAbove(group))
        {
          conflict.Against(borderOf(*grid.RowGroups[*previous].RowGroup, TableBorderSide::Bottom,
                                    BorderPrecedence::RowGroup),
                           true);
          return conflict.Result;
        }
        againstColumnEnds(conflict, cell.RealColumn, TableBorderSide::Top);
        conflict.Against(borderOf(table, TableBorderSide::Top, BorderPrecedence::Table));
        return conflict.Result;
      };
      auto bottom = [&](size_t group, const TableGridCell &cell)
      {
        const auto &rowGroup = grid.RowGroups[group];
        auto conflict = Conflict {borderOf(*cell.Box, TableBorderSide::Bottom, BorderPrecedence::Cell)};
        const TableGridCell *below = nullptr;
        const ElementBox *rowBelow = nullptr;
        auto isInLastRow = cell.Row + cell.RowSpan >= rowGroup.Rows.size();
        if (!isInLastRow)
        {
          below = cellAt(group, cell.Row + cell.RowSpan, cell.Column);
          rowBelow = below ? rowGroup.Rows[below->Row] : nullptr;
        }
        else if (auto next = groupBelow(group))
        {
          below = cellAt(*next, 0, cell.Column);
          rowBelow = below ? grid.RowGroups[*next].Rows[below->Row] : nullptr;
        }
        if (below)
        {
          conflict.Against(borderOf(*below->Box, TableBorderSide::Top, BorderPrecedence::Cell));
        }
        // The bottom of the last row it spans, where its bottom edge is. (The render tree takes its first
        // row's.)
        conflict.Against(borderOf(*rowGroup.Rows[cell.Row + cell.RowSpan - 1], TableBorderSide::Bottom,
                                  BorderPrecedence::Row));
        if (below)
        {
          conflict.Against(borderOf(*rowBelow, TableBorderSide::Top, BorderPrecedence::Row));
        }
        if (!isInLastRow)
        {
          return conflict.Result;
        }
        conflict.Against(borderOf(*rowGroup.RowGroup, TableBorderSide::Bottom, BorderPrecedence::RowGroup));
        if (auto next = groupBelow(group))
        {
          conflict.Against(
            borderOf(*grid.RowGroups[*next].RowGroup, TableBorderSide::Top, BorderPrecedence::RowGroup));
          return conflict.Result;
        }
        againstColumnEnds(conflict, cell.RealColumn, TableBorderSide::Bottom);
        conflict.Against(borderOf(table, TableBorderSide::Bottom, BorderPrecedence::Table));
        return conflict.Result;
      };

      auto borders = TableCollapsedBorders {};
      for (size_t group = 0; group < grid.RowGroups.size(); ++group)
      {
        auto &cells = borders.Cells.emplace_back();
        for (const auto &cell : grid.RowGroups[group].Cells)
        {
          auto &cellBorders = cells.emplace_back();
          cellBorders.Top = top(group, cell);
          cellBorders.Right = right(group, cell);
          cellBorders.Bottom = bottom(group, cell);
          cellBorders.Left = left(group, cell);
          // Its left and right are its line-left and line-right.
          if (rightToLeft)
          {
            std::swap(cellBorders.Left, cellBorders.Right);
          }
          // A cell takes the larger half of the borders at its physical top and left.
          cellBorders.Border = {half(cellBorders.Top, onTopOrLeft(LogicalBoxSide::BlockStart)),
                                half(cellBorders.Right, onTopOrLeft(LogicalBoxSide::LogicalRight)),
                                half(cellBorders.Bottom, onTopOrLeft(LogicalBoxSide::BlockEnd)),
                                half(cellBorders.Left, onTopOrLeft(LogicalBoxSide::LogicalLeft))};
        }
      }

      // The table takes the smaller half of the widest border on each of its sides, of its own, its first or
      // last row group's and row's, and their cells', unless one is hidden.
      auto widest = 0.f;
      auto widen = [&](const ElementBox &box, TableBorderSide side)
      {
        const auto &border = TableBorderSideOf(box.Style(), physical(side));
        if (border.HasVisibleStyle())
        {
          widest = std::max(widest, css::ToUsed<float>(border.Width, box.Style().UsedZoomForLength()));
        }
        return !border.HasHiddenStyle();
      };
      // At its left and right, the first row's first and last cells'.
      auto horizontal = [&](TableBorderSide side, bool roundUp)
      {
        widest = 0.f;
        if (!grid.ColumnCount || !widen(table, side))
        {
          return 0_lu;
        }
        // The render tree takes the last effective column's index as a column's here.
        if (auto column = TableColumnAt(grid, side == TableBorderSide::Left ? 0 : grid.ColumnCount - 1);
            column && !widen(*grid.Columns[column->Index].Box, side))
        {
          return 0_lu;
        }
        auto first =
          std::ranges::find_if(grid.RowGroups, [](const auto &rowGroup) { return !rowGroup.Rows.empty(); });
        if (first != grid.RowGroups.end())
        {
          if (!widen(*first->RowGroup, side))
          {
            return 0_lu;
          }
          auto group = static_cast<size_t>(first - grid.RowGroups.begin());
          if (const auto *cell = cellAt(group, 0, side == TableBorderSide::Left ? 0 : grid.ColumnCount - 1))
          {
            if (!widen(*cell->Box, side) || !widen(*first->Rows[cell->Row], side))
            {
              return 0_lu;
            }
          }
        }
        return CollapsedBorder::AdjustedCollapsedBorderWidth(widest, deviceScaleFactor, roundUp);
      };
      // At its top and bottom, the first and last row groups' first and last rows' cells', unless all of
      // those are hidden.
      auto vertical = [&](TableBorderSide side)
      {
        auto isTop = side == TableBorderSide::Top;
        auto rowGroupHalf = 0_lu;
        if (!grid.RowGroups.empty())
        {
          auto group = isTop ? size_t {0} : grid.RowGroups.size() - 1;
          const auto &rowGroup = grid.RowGroups[group];
          if (!rowGroup.Rows.empty() && grid.ColumnCount)
          {
            widest = 0.f;
            auto row = isTop ? size_t {0} : rowGroup.Rows.size() - 1;
            if (!widen(*rowGroup.RowGroup, side) || !widen(*rowGroup.Rows[row], side))
            {
              return 0_lu;
            }
            auto allHidden = true;
            for (size_t column = 0; column < grid.ColumnCount; ++column)
            {
              const auto *cell = cellAt(group, row, column);
              if (!cell || cell->Column != column)
              {
                continue;
              }
              // As at the sides, the effective column's index is taken as a column's.
              auto position = TableColumnAt(grid, column);
              const auto *columnBox = position ? grid.Columns[position->Index].Box : nullptr;
              if (TableBorderSideOf(cell->Box->Style(), physical(side)).HasHiddenStyle()
                  || (columnBox && TableBorderSideOf(columnBox->Style(), physical(side)).HasHiddenStyle()))
              {
                continue;
              }
              allHidden = false;
              if (columnBox)
              {
                widen(*columnBox, side);
              }
              widen(*cell->Box, side);
            }
            if (allHidden)
            {
              return 0_lu;
            }
            rowGroupHalf = CollapsedBorder::AdjustedCollapsedBorderWidth(widest, deviceScaleFactor, !isTop);
          }
        }
        const auto &border = TableBorderSideOf(style, side);
        if (border.HasHiddenStyle())
        {
          return 0_lu;
        }
        if (!border.HasVisibleStyle())
        {
          return rowGroupHalf;
        }
        auto width = css::ToUsed<float>(border.Width, style.UsedZoomForLength());
        auto tableHalf = LayoutUnit((isTop ? width : width + 1 / deviceScaleFactor) / 2);
        return LayoutUnit(FloorToDevicePixel(std::max(rowGroupHalf, tableHalf), deviceScaleFactor));
      };
      // The table rounds the half at its physical right or bottom up, whichever side is its start.
      borders.TableBorder = {vertical(TableBorderSide::Top),
                             horizontal(rightToLeft ? TableBorderSide::Left : TableBorderSide::Right,
                                        !onTopOrLeft(LogicalBoxSide::LogicalRight)),
                             vertical(TableBorderSide::Bottom),
                             horizontal(rightToLeft ? TableBorderSide::Right : TableBorderSide::Left,
                                        !onTopOrLeft(LogicalBoxSide::LogicalLeft))};
      return borders;
    }

    /// @brief A table's margins, borders and padding; in the collapsing border model, the parts of the
    /// collapsed borders inside it and no padding.
    KRYS_NODISCARD BlockLayoutBoxEdges TableBoxEdges(const Box &table, LayoutUnit containingBlockWidth,
                                                     const Maybe<TableCollapsedBorders> &collapsed) noexcept
    {
      auto edges = ResolveBlockLayoutBoxEdges(table, containingBlockWidth);
      if (collapsed)
      {
        edges.Border = collapsed->TableBorder;
        edges.Padding = {};
      }
      return edges;
    }

    /// @brief A table cell's margins, borders and padding; in the collapsing border model, its borders are
    /// its parts of the collapsed ones.
    KRYS_NODISCARD BlockLayoutBoxEdges TableCellBoxEdges(const ElementBox &cell,
                                                         LayoutUnit containingBlockWidth,
                                                         const Maybe<TableCollapsedBorders> &collapsed,
                                                         size_t group, size_t index) noexcept
    {
      // An orthogonal cell's borders and padding are on its own sides, and taken on its table's.
      auto edges = ResolveBlockLayoutBoxEdges(cell, containingBlockWidth);
      edges.Border = BlockLayoutEdgesOnFlowSides(cell, edges.Border);
      edges.Padding = BlockLayoutEdgesOnFlowSides(cell, edges.Padding);
      if (collapsed)
      {
        edges.Border = collapsed->Cells[group][index].Border;
      }
      return edges;
    }

    /// @brief Adds the lines a table paints for @p borders, the collapsed borders of a cell whose border box
    /// is @p rect in the table, that are @p border (ignoring colour), as the render tree does: centred on
    /// the grid lines, the larger half outside at the physical right and bottom, which the table's writing
    /// mode @p writingMode puts on the cell's logical sides.
    void AddCollapsedBorderLines(List<CollapsedBorderLine> &lines, const TableCellCollapsedBorders &borders,
                                 const LayoutRect &rect, const CollapsedBorder &border,
                                 WritingMode writingMode, float deviceScaleFactor) noexcept
    {
      auto topWidth = borders.Top.Width();
      auto rightWidth = borders.Right.Width();
      auto bottomWidth = borders.Bottom.Width();
      auto leftWidth = borders.Left.Width();
      auto outside = [&](LayoutUnit width, LogicalBoxSide side)
      {
        auto physicalSide = BlockLayoutPhysicalSide(writingMode, side);
        return CollapsedBorder::AdjustedCollapsedBorderWidth(width.ToFloat(), deviceScaleFactor,
                                                             physicalSide == BoxSide::Right
                                                               || physicalSide == BoxSide::Bottom);
      };
      auto left = outside(leftWidth, LogicalBoxSide::LogicalLeft);
      auto top = outside(topWidth, LogicalBoxSide::BlockStart);
      auto right = outside(rightWidth, LogicalBoxSide::LogicalRight);
      auto bottom = outside(bottomWidth, LogicalBoxSide::BlockEnd);
      auto borderRect = LayoutRect(rect.X() - left, rect.Y() - top, rect.Width() + left + right,
                                   rect.Height() + top + bottom);
      auto add = [&](const CollapsedBorder &side, LayoutUnit width, const LayoutRect &line, BoxSide boxSide)
      {
        auto style = CollapsedBorderStyle(side.Style());
        if (side.Exists() && style > css::computed::BorderStyle::Hidden && !side.IsTransparent()
            && FloorToDevicePixel(width, deviceScaleFactor) && side.IsSameIgnoringColor(border))
        {
          lines.push_back({line, side.GetColor(), style, boxSide});
        }
      };
      add(borders.Top, topWidth, LayoutRect(borderRect.X(), borderRect.Y(), borderRect.Width(), topWidth),
          BoxSide::Top);
      add(borders.Bottom, bottomWidth,
          LayoutRect(borderRect.X(), borderRect.MaxY() - bottomWidth, borderRect.Width(), bottomWidth),
          BoxSide::Bottom);
      add(borders.Left, leftWidth, LayoutRect(borderRect.X(), borderRect.Y(), leftWidth, borderRect.Height()),
          BoxSide::Left);
      add(borders.Right, rightWidth,
          LayoutRect(borderRect.MaxX() - rightWidth, borderRect.Y(), rightWidth, borderRect.Height()),
          BoxSide::Right);
    }

    /// @brief The floats of the block formatting context @p root establishes, placed from the line-left edge
    /// as everything in it is.
    KRYS_NODISCARD UniquePtr<PlacedFloats> CreateBlockLayoutFloats(const ElementBox &root) noexcept
    {
      return CreateUnique<PlacedFloats>(root, true);
    }

    /// @brief Whether @p box floats to the line-left side of its containing block, rather than the line-right
    /// one.
    KRYS_NODISCARD bool FloatsToLineLeft(const Box &box) noexcept
    {
      auto side = box.Style().UsedFloat();
      auto isLeftToRight = FormattingContext::ContainingBlock(box).Style().GetWritingMode().IsBidiLTR();
      return side == css::computed::Float::Left
             || side == (isLeftToRight ? css::computed::Float::InlineStart : css::computed::Float::InlineEnd);
    }

    /// @brief The floats @p box clears, those on the line-left side of its containing block being its floats'
    /// start ones.
    KRYS_NODISCARD Maybe<css::computed::Clear> ClearedFloats(const Box &box) noexcept
    {
      auto isLeftToRight = FormattingContext::ContainingBlock(box).Style().GetWritingMode().IsBidiLTR();
      switch (box.Style().Clear())
      {
        case css::computed::Clear::Left:  return css::computed::Clear::InlineStart;
        case css::computed::Clear::Right: return css::computed::Clear::InlineEnd;
        case css::computed::Clear::InlineStart:
          return isLeftToRight ? css::computed::Clear::InlineStart : css::computed::Clear::InlineEnd;
        case css::computed::Clear::InlineEnd:
          return isLeftToRight ? css::computed::Clear::InlineEnd : css::computed::Clear::InlineStart;
        case css::computed::Clear::Both: return css::computed::Clear::Both;
        default:                         return null;
      }
    }

    /// @brief Where a grid container's content box is, from its border box's top left, which way its columns
    /// run, and an absolutely positioned child's grid area in it.
    struct GridOutOfFlowArea
    {
      LayoutPoint ContentOrigin;
      LayoutUnit ContentWidth;
      bool LeftToRight {true};
      GridOutOfFlowItem Item;
    };

    /// @brief A multi-column container whose flow is being laid out.
    struct BlockLayoutColumns
    {
      const ElementBox *Container {nullptr};

      /// @brief Where the flow starts: the container's content box's top, from its border box's.
      LayoutUnit ContentTop;

      LayoutUnit ColumnWidth;
      LayoutUnit ColumnGap;

      /// @brief The spanner before each column set, if one is.
      List<const ElementBox *> Spanners;

      ColumnFlow Flow;

      /// @brief Where the flow's layout has put what's in it.
      ColumnPlacements Placements {};

      /// @brief How many layouts balancing has taken before this one, and whether it takes another.
      uint32 PassCount {0};
      bool NeedsAnotherPass {false};

      /// @brief The columns the container is itself in, if they can break it, and how much room what comes
      /// first in each of its column sets needs in one of those, if it was more than there was.
      BlockLayoutColumns *Outer {nullptr};
      List<LayoutUnit> NeededRoom {};

      /// @brief Whether the container's auto scrollbars changed, which takes laying it out afresh.
      bool ScrollbarsChanged {false};

      /// @brief The floats, flex and grid items and table cells and captions whose content is being laid out
      /// in the flow, most of them parallel to what's around them, each in the one before.
      List<const Box *> ParallelBoxes {};

      /// @brief Where the border boxes of the absolutely positioned boxes, and the spanners of columns in the
      /// flow, whose content is being laid out in it start.
      HashMap<const Box *, LayoutUnit> DetachedTops {};
    };

    /// @brief The lines of a block container as they come to a column flow, each once it's laid out. How many
    /// come after one, which `widows` goes by, is only known at their end, when they come to the flow again
    /// as they first did.
    /// @see https://drafts.csswg.org/css-break-3/#widows-orphans
    class BlockLayoutColumnLines
    {
    private:
      /// @brief A line where it was laid out, which may not have been where it went.
      struct Attempt
      {
        size_t Index {0};
        LayoutUnit Offset;
        LayoutUnit Height;
        bool IsBelowFloats {false};
        LayoutUnit LessRoomBefore;
      };

      /// @brief A float that a line met, which only counts once the line has been placed.
      struct NewFloat
      {
        const Box *FloatBox {nullptr};
        ColumnFlow::FloatExtent Extent;
      };

      ColumnFlow &_flow;
      const PlacedFloats &_placedFloats;

      /// @brief Whether the first line of each column has its start trimmed, and the last its end.
      bool _trimsStarts {false};
      bool _trimsEnds {false};

      /// @brief Where a line that only has room in its column with its end trimmed is.
      Maybe<LayoutUnit> _trimmedEnd {};
      LayoutUnit _untrimmedHeight;

      /// @brief The last line laid out trimmed only to see how much that takes off it, for balancing, and
      /// whether it's being laid out like that.
      Maybe<LayoutUnit> _measured {};
      bool _isMeasuring {false};

      /// @brief How much is trimmed off the last line of a column, and how much more of it than of the first
      /// line of the next: how much less room the lines after a break need before it.
      LayoutUnit _endTrim;
      LayoutUnit _lessRoomBefore;

      /// @brief Where the block container's border box starts in the flow.
      LayoutUnit _top;

      size_t _orphans;
      size_t _widows;

      /// @brief Where the flow was before the lines, and whether a block came right before them.
      ColumnFlow::Position _start;
      bool _areAfterBlock {false};

      List<Attempt> _attempts;
      List<NewFloat> _newFloats;
      List<ColumnFlow::FloatExtent> _floats;
      size_t _lineCount {0};

      /// @brief The first line in the column they've got to, and in the one before it if they started there.
      size_t _firstInColumn {0};
      size_t _firstInColumnBefore {0};

      /// @brief The column that each line, on either side of the blocks between them, went to.
      List<ColumnFlow::Column> _columns;

    public:
      BlockLayoutColumnLines(ColumnFlow &flow, const PlacedFloats &placedFloats, LayoutUnit top,
                             const css::ComputedStyle &style) noexcept
          : _flow(flow), _placedFloats(placedFloats), _top(top), _orphans(style.Orphans().Value),
            _widows(style.Widows().Value)
      {
        Begin(false);
      }

      /// @brief Starts lines that have no block between them, but for one before the first if
      /// @p areAfterBlock.
      void Begin(bool areAfterBlock) noexcept
      {
        _start = _flow.CurrentPosition();
        _areAfterBlock = areAfterBlock;
        _attempts.clear();
        _floats.clear();
        _lineCount = 0;
        _firstInColumn = 0;
        _firstInColumnBefore = 0;
      }

      /// @brief Adds @p floatBox, which the line being laid out has met and which reaches as far as
      /// @p extent, or replaces where it was before.
      void AddFloat(const Box &floatBox, const ColumnFlow::FloatExtent &extent) noexcept
      {
        std::erase_if(_newFloats, [&](const NewFloat &added) { return added.FloatBox == &floatBox; });
        _newFloats.push_back({&floatBox, extent});
      }

      /// @brief Has the first line of each column after the first trimmed at its start, if @p starts, and the
      /// last at its end, if @p ends.
      void TrimColumns(bool starts, bool ends) noexcept
      {
        _trimsStarts = starts;
        _trimsEnds = ends;
      }

      /// @brief Whether a line at @p top in the block container's border box has its start trimmed.
      KRYS_NODISCARD bool TrimsStartAt(LayoutUnit top) const noexcept
      {
        return _trimsStarts && (_isMeasuring || _flow.IsFirstLineOfLaterColumn(_flow.Continue(_top + top)));
      }

      /// @brief Whether a line at @p top in the block container's border box has its end trimmed.
      KRYS_NODISCARD bool TrimsEndAt(LayoutUnit top) const noexcept
      {
        return _trimmedEnd == top || (_isMeasuring && _trimsEnds);
      }

      /// @brief Finds where @p line goes, from the top of the block container's border box, as laid out
      /// there, or null for it to be laid out there again, trimmed.
      KRYS_NODISCARD Maybe<LayoutUnit> Place(const BlockLayoutState::LineExtent &line) noexcept
      {
        if (auto isMeasured = _measured == line.Top; (_trimsStarts || _trimsEnds) && line.HasContent
                                                     && (_isMeasuring || !isMeasured)
                                                     && !_flow.HasColumnHeightAt(_top + line.Top))
        {
          _isMeasuring = !isMeasured;
          if (isMeasured)
          {
            _lessRoomBefore = _untrimmedHeight - line.Height;
          }
          else
          {
            _untrimmedHeight = line.Height;
          }
          _measured = line.Top;
          _newFloats.clear();
          return null;
        }
        // A line that only fits in its column trimmed is the last in it.
        // @see https://drafts.csswg.org/css-inline-3/#text-box-trim
        if (auto offset = _top + line.Top; _trimsEnds && line.HasContent && _trimmedEnd != line.Top
                                           && !_flow.IsRestarting() && _flow.Continue(offset) == offset
                                           && !_flow.IsAtColumnTop(offset)
                                           && offset + line.Height > _flow.EndOfColumnAt(offset))
        {
          _trimmedEnd = line.Top;
          _untrimmedHeight = line.Height;
          _newFloats.clear();
          return null;
        }
        auto top = line.HasContent ? PlaceContent(line) : line.Top;
        if (top == line.Top)
        {
          TakeNewFloats();
        }
        _newFloats.clear();
        return top;
      }

      KRYS_NODISCARD const List<ColumnFlow::Column> &Columns() const noexcept
      {
        return _columns;
      }

      /// @brief Ends them; whether there were any.
      bool End() noexcept
      {
        TakeNewFloats();
        _newFloats.clear();
        if (_widows > 1 && !_attempts.empty() && !_flow.IsRestarting())
        {
          auto lineCount = _lineCount;
          _firstInColumn = 0;
          _firstInColumnBefore = 0;
          _flow.GoBackTo(_start);
          for (const auto &attempt : _attempts)
          {
            (void)Take(attempt, lineCount);
            if (_flow.IsRestarting())
            {
              break;
            }
          }
          for (const auto &extent : _floats)
          {
            _flow.TakeFloat(extent);
          }
        }
        return !_attempts.empty();
      }

    private:
      /// @brief Takes the floats met since the last line that have been placed into the flow.
      void TakeNewFloats() noexcept
      {
        for (const auto &added : _newFloats)
        {
          if (std::ranges::any_of(_placedFloats.GetList(),
                                  [&](const auto &item) { return item.LayoutBox() == added.FloatBox; }))
          {
            _flow.TakeFloat(added.Extent);
            _floats.push_back(added.Extent);
          }
        }
      }

      KRYS_NODISCARD LayoutUnit PlaceContent(const BlockLayoutState::LineExtent &line) noexcept
      {
        // The margin above it ends with its column.
        auto offset = _top + line.Top;
        if (auto top = _flow.EndOfMargin(offset - line.MarginBefore, offset); top < offset)
        {
          return top - _top;
        }
        if (_trimmedEnd == line.Top)
        {
          _endTrim = _untrimmedHeight - line.Height;
        }
        else if (_trimmedEnd && _trimsEnds)
        {
          // It's in the next column now, with its start trimmed if that has it so.
          _lessRoomBefore = _endTrim - (TrimsStartAt(line.Top) ? _untrimmedHeight - line.Height : 0_lu);
          _trimmedEnd = null;
        }

        auto attempt = Attempt {_lineCount, offset, line.Height, line.IsBelowFloats, _lessRoomBefore};
        _attempts.push_back(attempt);
        auto placed = Take(attempt, null);
        if (placed == offset)
        {
          _columns.push_back(_flow.CurrentColumn());
        }
        return placed - _top;
      }

      LayoutUnit Take(const Attempt &attempt, Maybe<size_t> lineCount) noexcept
      {
        // The column before has lines enough already for the first of this one to go back there alone.
        auto offset =
          _flow.TryPlace(attempt.Offset, attempt.Height, AppealBefore(attempt, lineCount, _firstInColumn),
                         AppealBefore(attempt, lineCount, _firstInColumnBefore), attempt.LessRoomBefore);
        if (offset == attempt.Offset)
        {
          _lineCount = attempt.Index + 1;
          _flow.TakeLine();
          if (_flow.StartsColumn(offset))
          {
            _firstInColumnBefore = _firstInColumn;
            _firstInColumn = attempt.Index;
          }
        }
        return offset;
      }

      /// @brief How well the flow breaks before the line of @p attempt, of @p lineCount, or of any number if
      /// that's null, in a column whose first is at @p firstInColumn.
      KRYS_NODISCARD BreakAppeal AppealBefore(const Attempt &attempt, Maybe<size_t> lineCount,
                                              size_t firstInColumn) const noexcept
      {
        auto index = attempt.Index;
        if (!index)
        {
          // Columns can break in the gap that floats leave above it.
          // @see https://drafts.csswg.org/css-break-3/#possible-breaks
          return _areAfterBlock || attempt.IsBelowFloats ? BreakAppeal::Allowed : BreakAppeal::LastResort;
        }
        auto linesBefore = index - firstInColumn;
        if (linesBefore >= _orphans && (!lineCount || index + _widows <= *lineCount))
        {
          return BreakAppeal::Allowed;
        }
        // With enough lines before it but too few after it, `widows` has it come sooner, as far as `orphans`
        // allows.
        auto last =
          lineCount ? std::max(*lineCount - std::min(_widows, *lineCount), firstInColumn + _orphans) : index;

        auto isLateEnough = linesBefore >= (firstInColumn ? std::max(_orphans, _widows) : _orphans);
        return index > last && isLateEnough ? BreakAppeal::LastResort : BreakAppeal::TooFewLines;
      }
    };

    /// @brief @p box, or the text box in the tree it stands for on a first line.
    KRYS_NODISCARD const Box &BoxInTree(const Box &box) noexcept
    {
      const auto *text = DynamicDowncast<InlineTextBox>(box);
      return text ? text->TextInTree() : box;
    }

    /// @brief Whether @p box is a block-level table's, which holds its captions too.
    KRYS_NODISCARD bool IsBlockLayoutTable(const Box &box) noexcept
    {
      return box.Style().Display() == css::computed::Display::Table;
    }

    /// @brief Whether @p box, @p element's if it's one's, is monolithic: a column never breaks in it. It's
    /// replaced, or a control or math, scrolls its overflow, clips it to a height of its own, has size
    /// containment, or is in another writing mode than its parent.
    /// @see https://drafts.csswg.org/css-break-3/#monolithic
    KRYS_NODISCARD bool IsMonolithic(const ElementBox &box, const Element *element) noexcept
    {
      if (box.IsReplacedBox() || box.IsAtomicInlineBox() || box.IsMathBox())
      {
        return true;
      }
      const auto &style = box.Style();
      if (element)
      {
        const auto *htmlElement = DynamicDowncast<HTMLElement>(*element);
        if (css::used::ShouldApplySizeContainment(style, *element)
            || (htmlElement && Is<HTMLFormControlElement>(*htmlElement)
                && !Is<HTMLFieldSetElement>(*htmlElement) && !Is<HTMLOutputElement>(*htmlElement))
            || ThemedProgressBarOf(element, style))
        {
          return true;
        }
      }
      if (style.GetWritingMode().ComputedWritingMode()
          != box.Parent().Style().GetWritingMode().ComputedWritingMode())
      {
        return true;
      }
      // Rows and row groups have no overflow of their own.
      if (box.IsInternalTableBox() && !box.IsTableCell())
      {
        return false;
      }
      switch (BlockLayoutBlockOverflow(style))
      {
        case css::computed::Overflow::Auto:
        case css::computed::Overflow::Scroll: return true;
        case css::computed::Overflow::Hidden:
          return !style.LogicalHeight().IsAuto() && style.LogicalMaxHeight().IsNone();
        default: return false;
      }
    }

    /// @brief Lays out block boxes in normal flow, and the floats among them, recording each box's geometry
    /// in a `LayoutState` as the inline formatting context and the float placement read it.
    class BlockLayout
    {
      KRYS_NON_COPY_MOVABLE(BlockLayout);

    private:
      const BoxTree &_tree;
      UniquePtr<LayoutState> _layoutState;

      /// @brief The floats and atomic inline-level boxes in inline content that the inline formatting
      /// context had laid out, for their fragments once it places them.
      HashMap<const Box *, LaidOutBlockBox> _inlineContentLayouts;

      /// @brief How much further out than their lines' list items' the outside markers on them that belong to
      /// items further up go, for the inline formatting context about to lay those lines out.
      HashMap<const ElementBox *, LayoutUnit> _nestedListMarkerOffsets;

      /// @brief The content height of each box being laid out or measured, if it's definite, for the
      /// percentage heights of what's in it.
      HashMap<const Box *, Maybe<LayoutUnit>> _definiteContentHeights;

      /// @brief The heights that something other than its style says a box has while it's measured: its
      /// containing block's (a grid item's is its grid area), and its content's, which it may be stretched
      /// to.
      struct BlockLayoutKnownHeights
      {
        Maybe<LayoutUnit> ContainingBlock;
        Maybe<LayoutUnit> Content;

        /// @brief Whether its minimum and maximum heights don't limit it.
        bool IgnoresLimits {false};
      };

      HashMap<const Box *, BlockLayoutKnownHeights> _knownHeights;

      /// @brief The definite height each block container was last measured with, which its inline content's
      /// widths, kept once they're measured, may come from.
      HashMap<const Box *, Maybe<LayoutUnit>> _measuredHeights;

      /// @brief The boxes being laid out for their content's height, as if their heights were auto and
      /// nothing limited them.
      HashSet<const Box *> _autoHeightBoxes;

      /// @brief The root element's writing mode, which the viewport's sizes follow.
      WritingMode _rootWritingMode;

      LayoutUnit _viewportWidth;
      LayoutUnit _viewportHeight;

      /// @brief Where the content box of the block container whose inline content is being laid out starts,
      /// for the blocks inside its inline boxes.
      LayoutPoint _inlineContentTopLeft;

      /// @brief How far that content has got, as far as those blocks go.
      BlockFlow *_inlineContentFlow {nullptr};

      /// @brief That content's lines, if it's in a column flow.
      BlockLayoutColumnLines *_inlineContentColumnLines {nullptr};

      /// @brief The `line-clamp` the content being laid out is under: how many more lines may show, and
      /// whether what's after them is discarded.
      /// @see https://drafts.csswg.org/css-overflow-4/#line-clamp
      Maybe<BlockLayoutState::LineClamp> _lineClamp;

      /// @brief The `text-box-trim` the content being laid out is under: whether its first formatted line is
      /// still to be trimmed at its start, and the block container whose inline content holds the last
      /// formatted line to trim at its end.
      /// @see https://drafts.csswg.org/css-inline-3/#text-box-trim
      struct BlockLayoutTextBoxTrim
      {
        bool TrimsFirstFormattedLine {false};
        const Box *LastFormattedLineRoot {nullptr};

        /// @brief The multi-column containers that trim the first line of each of their columns, and the
        /// last.
        const Box *StartsOfColumns {nullptr};
        const Box *EndsOfColumns {nullptr};
      };

      Maybe<BlockLayoutTextBoxTrim> _textBoxTrim;

      /// @brief The block containers with block children being laid out again to trim their last formatted
      /// line's end, and that line's block container.
      HashMap<const Box *, const Box *> _textBoxTrimEndRoots;

      /// @brief The auto scrollbars each scroll container with an `auto` axis was last laid out with.
      HashMap<const Box *, BlockLayoutScrollbarAxes> _autoScrollbars;
      // The content heights a text field gives the parts of its shadow tree while it fits them in it, and the
      // baseline of each text control's text.
      HashMap<const Box *, LayoutUnit> _textControlPartHeights;
      HashMap<const Box *, Maybe<LayoutUnit>> _innerTextBaselines;

      /// @brief The scroll containers being laid out again for a change in their auto scrollbars, and how
      /// many times so far.
      HashMap<const Box *, int32> _scrollbarRelayouts;

      /// @brief How large the border box of each absolutely positioned box is if it fills what its insets, or
      /// its static position, leave of its containing block.
      HashMap<const Box *, LayoutSize> _outOfFlowSpace;

      /// @brief The absolutely positioned scroll containers being sized again for a change in their auto
      /// scrollbars.
      HashSet<const Box *> _outOfFlowScrollbarRelayouts;

      /// @brief Where the padding box, or grid area, that absolutely positioned boxes are being placed in
      /// starts in the column flow, if it's in one.
      Maybe<LayoutUnit> _outOfFlowContainingBlockFlowTop {};

      /// @brief How far down relative positioning moves what's between the absolutely positioned box being
      /// laid out and its containing block.
      LayoutUnit _relativeOffsetAround;

      /// @brief The multi-column container whose columns' content is being measured, without its spanners.
      const ElementBox *_measuredMulticol {nullptr};

      /// @brief The block boxes whose top margins their containers' `margin-trim` trims, as they're laid out.
      HashSet<const Box *> _trimmedTopMargins;

      /// @brief The blocks whose margins collapsed through them, and those whose bottom margins have their
      /// last children's in them.
      HashSet<const Box *> _collapsedThrough;
      HashSet<const Box *> _endsWithChildrensMargins;

      /// @brief What the last row of each flex container and grid in a column flow asks for after it.
      HashMap<const Box *, ColumnBreak> _breaksAfterRows;

      /// @brief Where the rows of flex containers in a column flow end in their border boxes.
      HashMap<const Box *, LayoutUnit> _endsOfRows;

      /// @brief What the first rows of flex containers and grids ask for before them, where that's not what
      /// their first items do.
      HashMap<const Box *, ColumnBreak> _breaksBeforeRows;

      /// @brief The edges of the boxes in orthogonal flows being laid out in their own writing modes: their
      /// margins on their own sides, percentages of their containing blocks' inline sizes.
      HashMap<const Box *, BlockLayoutBoxEdges> _orthogonalEdges;

      /// @brief The edges of absolutely positioned boxes whose containing block's inline axis is their own
      /// flow's block axis, which their percentages are of.
      HashMap<const Box *, BlockLayoutBoxEdges> _outOfFlowEdges;

      /// @brief How far down `align-content` has the content of each box being laid out again in columns.
      HashMap<const Box *, LayoutUnit> _alignedContentOffsets;

      /// @brief The box whose own width is being found from its content, and how wide its containing block
      /// is.
      Pair<const Box *, LayoutUnit> _sizedByContent {nullptr, 0_lu};

      /// @brief How far each flex or grid container's content alignment pushes its content past its start
      /// edges: a flex container's along its main axis and across its lines, a grid's along its rows and
      /// down its columns, which its scrollable overflow takes in.
      HashMap<const Box *, LayoutSize> _alignmentStartOverflows;

      /// @brief Where each grid container's last column and row end, from its content box's top left, which
      /// with its end padding its scrollable overflow takes in.
      HashMap<const Box *, LayoutSize> _gridTrackExtents;

      /// @brief The grid items whose margins their containers' `margin-trim` trims, and which.
      HashMap<const Box *, GridItemTrimmedMargins> _trimmedGridItemMargins;

      /// @brief Each grid container's absolutely positioned children's grid areas, for placing them when it's
      /// their containing block.
      HashMap<const ElementBox *, GridOutOfFlowArea> _gridOutOfFlowAreas;

      /// @brief What each subgrid takes from its parent grid, which keeps it current as it sizes its tracks.
      NodeHashMap<const ElementBox *, GridSubgridParent> _gridSubgridParents;

      /// @brief The flex items given heights their children's percentage heights don't resolve against: those
      /// flexed from an indefinite basis in a column with no definite height.
      HashSet<const Box *> _indefiniteFlexedHeights;

      /// @brief What each stretchy operator is stretched to cover, by the row or script element it's in.
      HashMap<const Box *, MathStretch> _mathStretches;

      /// @brief The static positions of the absolutely positioned boxes table cells contain, in their
      /// parents, for placing them again once the cells' rows have stretched them.
      HashMap<const Box *, LayoutRect> _staticRectsInCells;

      /// @brief The multi-column container whose flow is being laid out.
      BlockLayoutColumns *_columns {nullptr};

    public:
      /// @brief Lays out what's in @p root, an initial containing block in @p tree.
      /// @brief Lays out what's in @p root. Boxes keep the geometry of a primary layout, which they only go
      /// through once.
      BlockLayout(const BoxTree &tree, const InitialContainingBlock &root,
                  LayoutState::Type type = LayoutState::Type::Primary) noexcept
          : _tree(tree)
      {
        _layoutState = CreateUnique<LayoutState>(
          tree.GetDocument(), root, type,
          [this](const ElementBox &box, Maybe<LayoutUnit> widthConstraint, Maybe<LayoutUnit>, LayoutState &)
          {
            LayoutBoxInInlineContent(box, widthConstraint);
            SetInlineContentEdgeOrder(_layoutState->EnsureGeometryForBox(box), box);
          },
          [this](const ElementBox &box, layout_integration::LogicalWidthType type)
          {
            auto widths = BorderBoxIntrinsicWidths(box);
            return type == layout_integration::LogicalWidthType::MinContent
                       || type == layout_integration::LogicalWidthType::PreferredMinimum
                     ? widths.Minimum
                     : widths.Maximum;
          },
          [](const ElementBox &, layout_integration::LogicalHeightType) { return 0_lu; },
          [this](const ElementBox &block, LayoutPoint lineTopLeft, InlineLayoutState &inlineLayoutState,
                 LayoutState &) { LayoutBlockInInlineContent(block, lineTopLeft, inlineLayoutState); });
      }

      /// @brief Where the text chunks in @p container's inline content start, before it's laid out.
      void SetTextChunkStarts(const ElementBox &container, TextChunkStarts starts) noexcept
      {
        _layoutState->GetInlineContentCache(container).SetTextChunkStarts(krys::move(starts));
      }

      /// @brief Lays out @p root, which is @p size in size, in a viewport @p viewportSize in size.
      KRYS_NODISCARD BoxFragment Layout(const InitialContainingBlock &root, LayoutSize size,
                                        LayoutSize viewportSize) noexcept
      {
        // It's in the root element's writing mode.
        const auto *rootElement = root.FirstChild();
        auto writingMode = rootElement ? rootElement->Style().GetWritingMode() : WritingMode {};
        auto physicalSize = size;
        if (writingMode.IsVertical())
        {
          size = size.TransposedSize();
          viewportSize = viewportSize.TransposedSize();
        }
        _rootWritingMode = writingMode;
        _viewportWidth = viewportSize.Width();
        _viewportHeight = viewportSize.Height();
        auto &rootGeometry = _layoutState->EnsureGeometryForBox(root);
        rootGeometry.SetContentBoxSize(size);
        auto placedFloats = CreateBlockLayoutFloats(root);
        BoxFragment fragment;
        fragment.GeneratingBox = ShareCheckedPtr<const Box>(&root);
        fragment.BorderBoxRect = LayoutRect(LayoutPoint {}, size);
        for (auto *child = root.FirstChild(); child; child = child->NextSibling())
        {
          const auto &childBox = Downcast<ElementBox>(*child);
          // The root element's margins don't collapse.
          auto top = ResolveBlockLayoutBoxEdges(childBox, size.Width()).Margin.Top;
          auto laidOut = LayoutBlockBox(childBox, size.Width(), size.Height(), 0_lu, top, *placedFloats);
          if (childBox.Style().UsedFloat() == css::computed::Float::Right)
          {
            auto margin = ResolveBlockLayoutBoxEdges(childBox, size.Width()).Margin;
            auto &rect = laidOut.Fragment.BorderBoxRect;
            rect.SetX(size.Width() - margin.Right - rect.Width());
          }
          laidOut.Fragment.BorderBoxRect.Move(RelativePositionOffset(childBox, size.Width(), size.Height()));
          fragment.Children.push_back(krys::move(laidOut.Fragment));
        }
        PlaceOutOfFlowBoxes(root, fragment, LayoutRect(LayoutPoint {}, size));
        RecordMargins(fragment);
        // The document scrolls as far as its content reaches from the viewport.
        fragment.ScrollableOverflow = ScrollableOverflowRect(root, fragment, {}, 0_lu);
        fragment.BorderBoxRect = LayoutRect(LayoutPoint {}, physicalSize);
        ConvertBlockLayoutFragmentToPhysical(fragment, writingMode);
        return fragment;
      }

    private:
      /// @brief The auto scrollbars @p box was last laid out with.
      KRYS_NODISCARD BlockLayoutScrollbarAxes AutoScrollbars(const Box &box) const noexcept
      {
        auto it = _autoScrollbars.find(&box);
        return it == _autoScrollbars.end() ? BlockLayoutScrollbarAxes {} : it->second;
      }

      /// @brief The room @p box's scrollbars take on each side, as the render tree makes it: a vertical
      /// scrollbar's at the end of its lines (on the left unless its lines run left to right), and a
      /// horizontal one's at the bottom; with `scrollbar-gutter: stable`, a vertical scrollbar's whether or
      /// not it shows, at both sides with `both-edges` (where the top takes a horizontal one's too).
      /// @see https://drafts.csswg.org/css-overflow-3/#scrollbar-gutter-property
      KRYS_NODISCARD BlockLayoutEdges ScrollbarSpace(const ElementBox &box) const noexcept
      {
        const auto &style = box.Style();
        if (ListBoxOf(_tree.GeneratingElement(box)))
        {
          // Always there, at the end of its rows.
          auto space = BlockLayoutEdges {};
          (css::computed::ShouldPlaceVerticalScrollbarOnLeft(style) ? space.Left : space.Right) =
            BlockLayoutScrollbarThickness(style);
          return space;
        }
        if (!box.IsScrollContainer())
        {
          return {};
        }
        auto thickness = BlockLayoutScrollbarThickness(style);
        auto autoShown = AutoScrollbars(box);
        auto horizontalWritingMode = style.GetWritingMode().IsHorizontal();
        auto gutter = !style.ScrollbarGutter().IsAuto();
        auto vertical = style.OverflowY() == css::computed::Overflow::Scroll || autoShown.Vertical
                            || (gutter && horizontalWritingMode)
                          ? thickness
                          : 0_lu;
        auto horizontal = style.OverflowX() == css::computed::Overflow::Scroll || autoShown.Horizontal
                              || (gutter && !horizontalWritingMode)
                            ? thickness
                            : 0_lu;
        auto space = BlockLayoutEdges {};
        space.Bottom = horizontal;
        if (style.ScrollbarGutter().IsStableBothEdges())
        {
          space.Left = space.Right = vertical;
          space.Top = horizontal;
        }
        else if (css::computed::ShouldPlaceVerticalScrollbarOnLeft(style))
        {
          space.Left = vertical;
        }
        else
        {
          space.Right = vertical;
        }
        return BlockLayoutLogicalEdges(space, style.GetWritingMode());
      }

      /// @brief Where @p fragment's content reaches, relative to its border box, for its parent's scrollable
      /// overflow: its border box, and its own scrollable overflow unless it clips that (along an axis it
      /// clips), or contains its layout.
      KRYS_NODISCARD static LayoutRect OverflowForPropagation(const BoxFragment &fragment) noexcept
      {
        auto rect = LayoutRect(LayoutPoint {}, fragment.BorderBoxRect.Size());
        const auto &box = *fragment.GeneratingBox;
        if (box.IsLayoutContainmentBox())
        {
          return rect;
        }
        // Its own overflow is in its own writing mode's coordinates, and its border box in its parent's.
        auto writingMode = box.Style().GetWritingMode();
        auto flowWritingMode = BlockLayoutParentWritingMode(box);
        auto ownSize = writingMode.IsVertical() == flowWritingMode.IsVertical()
                         ? rect.Size()
                         : rect.Size().TransposedSize();
        auto inFlow = [&](const LayoutRect &ownRect)
        {
          return BlockLayoutRectInFlow(ownRect, writingMode, flowWritingMode, ownSize);
        };
        if (!box.ClipsOverflow())
        {
          rect.Unite(inFlow(fragment.ScrollableOverflow));
          return rect;
        }
        const auto &style = box.Style();
        auto clipped = fragment.ScrollableOverflow;
        auto inlineOverflow = BlockLayoutInlineOverflow(style);
        auto blockOverflow = BlockLayoutBlockOverflow(style);
        if (inlineOverflow == css::computed::Overflow::Clip
            && blockOverflow == css::computed::Overflow::Visible)
        {
          clipped.SetX(0_lu);
          clipped.SetWidth(ownSize.Width());
          rect.Unite(inFlow(clipped));
        }
        else if (blockOverflow == css::computed::Overflow::Clip
                 && inlineOverflow == css::computed::Overflow::Visible)
        {
          clipped.SetY(0_lu);
          clipped.SetHeight(ownSize.Height());
          rect.Unite(inFlow(clipped));
        }
        return rect;
      }

      /// @brief The client box of @p fragment, a block container's: its padding box less its scrollbars,
      /// relative to its border box, as the render tree has it (a gutter on both sides leaves the left one
      /// in), worked out physically, where the scrollbars go.
      KRYS_NODISCARD static LayoutRect ClientBoxRect(const ElementBox &box, const BoxFragment &fragment,
                                                     const BlockLayoutBoxEdges &edges) noexcept
      {
        return ClientBoxRect(box, fragment.BorderBoxRect.Size(), edges);
      }

      /// @brief The same for a box whose border box is @p size in its own logical axes.
      KRYS_NODISCARD static LayoutRect ClientBoxRect(const ElementBox &box, LayoutSize size,
                                                     const BlockLayoutBoxEdges &edges) noexcept
      {
        auto writingMode = box.Style().GetWritingMode();
        auto physicalEdges = [&](const BlockLayoutEdges &logical)
        {
          return BlockLayoutPhysicalEdges({logical.Top, logical.Right, logical.Bottom, logical.Left},
                                          writingMode);
        };
        auto border = physicalEdges(edges.Border);
        auto scrollbar = physicalEdges(edges.Scrollbar);
        auto vertical = std::max(scrollbar.Left(), scrollbar.Right());
        auto onLeft = !box.Style().ScrollbarGutter().IsStableBothEdges() && scrollbar.Left() > 0;
        if (writingMode.IsVertical())
        {
          size = size.TransposedSize();
        }
        auto client =
          LayoutRect(border.Left() + (onLeft ? vertical : 0_lu), border.Top(),
                     std::max(0_lu, size.Width() - border.Left() - border.Right() - vertical),
                     std::max(0_lu, size.Height() - border.Top() - border.Bottom() - scrollbar.Bottom()));
        return BlockLayoutLogicalRect(client, writingMode, size);
      }

      /// @brief @p fragment's scrollable overflow rectangle, relative to its border box, as the render tree
      /// adds it up: its client box, and what reaches past it of its in-flow children, its lines, the floats
      /// in it if it contains them, the absolutely positioned boxes it's the containing block of, and if it
      /// clips its overflow, its padding below its content (@p clientBottom). A scroll container's grows
      /// only towards its end and bottom, which scrolling can reach.
      /// @see https://drafts.csswg.org/css-overflow-3/#scrollable
      KRYS_NODISCARD LayoutRect ScrollableOverflowRect(const ElementBox &box, const BoxFragment &fragment,
                                                       const BlockLayoutBoxEdges &edges,
                                                       LayoutUnit clientBottom) const noexcept
      {
        return ScrollableOverflowRect(box, fragment, fragment.BorderBoxRect.Size(), edges, clientBottom);
      }

      /// @brief The same for a box whose border box is @p size in its own logical axes.
      KRYS_NODISCARD LayoutRect ScrollableOverflowRect(const ElementBox &box, const BoxFragment &fragment,
                                                       LayoutSize size, const BlockLayoutBoxEdges &edges,
                                                       LayoutUnit clientBottom) const noexcept
      {
        const auto &style = box.Style();
        auto client = ClientBoxRect(box, size, edges);
        auto overflow = client;
        auto limited = box.IsScrollContainer() || Is<InitialContainingBlock>(box);
        // A flex or grid container's reaches past its start edges as far as its content alignment pushes it,
        // as the render tree has it.
        auto startOverflow = LayoutSize {};
        if (auto found = _alignmentStartOverflows.find(&box); found != _alignmentStartOverflows.end())
        {
          startOverflow = found->second;
        }
        auto isColumn = box.IsFlexBox() && css::computed::IsColumnDirection(style.FlexDirection());
        auto topAllowance = isColumn ? startOverflow.Width() : startOverflow.Height();
        auto inlineAllowance = isColumn ? startOverflow.Height() : startOverflow.Width();
        // The viewport's writing mode is the root element's.
        const auto *root = Is<InitialContainingBlock>(box) ? box.FirstChild() : nullptr;
        auto writingMode =
          root && root->IsDocumentBox() ? root->Style().GetWritingMode() : style.GetWritingMode();
        auto add = [&](LayoutRect rect)
        {
          if (rect.IsEmpty() || client.Contains(rect))
          {
            return;
          }
          if (limited)
          {
            // Past the block start and the inline start (the line-left, left to right), scrolling can't
            // reach.
            rect.ShiftYEdgeTo(std::max(rect.Y(), client.Y() - topAllowance));
            if (writingMode.IsBidiLTR())
            {
              rect.ShiftXEdgeTo(std::max(rect.X(), client.X() - inlineAllowance));
            }
            else
            {
              rect.ShiftMaxXEdgeTo(std::min(rect.MaxX(), client.MaxX() + inlineAllowance));
            }
            if (rect.IsEmpty() || client.Contains(rect))
            {
              return;
            }
          }
          overflow.Unite(rect);
        };

        // A left-to-right grid's tracks, with its end padding after them, as the render tree has it.
        if (auto extents = _gridTrackExtents.find(&box);
            extents != _gridTrackExtents.end() && limited && writingMode.IsBidiLTR())
        {
          add(LayoutRect(
            LayoutPoint {},
            LayoutSize(fragment.ContentBoxRect.X() + extents->second.Width() + edges.Padding.Right,
                       fragment.ContentBoxRect.Y() + extents->second.Height() + edges.Padding.Bottom)));
        }

        // A multi-column container's columns, as far as each set's last.
        for (const auto &set : fragment.ColumnSets)
        {
          auto step = (fragment.ColumnWidth + fragment.ColumnGap) * static_cast<int32>(set.ColumnCount - 1);
          auto left = style.GetWritingMode().IsLogicalLeftInlineStart()
                        ? step
                        : fragment.ContentBoxRect.Width() - fragment.ColumnWidth - step;
          add(
            LayoutRect(fragment.ContentBoxRect.X() + left, set.Top, fragment.ColumnWidth, set.ColumnHeight));
        }
        // In-flow children, and atomic inline-level boxes on its lines.
        auto containsFloats = IsBlockFormattingContextRoot(box);
        for (const auto &child : fragment.Children)
        {
          const auto &childBox = *child.GeneratingBox;
          if (childBox.IsOutOfFlowPositioned() || (childBox.IsFloatingPositioned() && !containsFloats))
          {
            continue;
          }
          auto rect = OverflowForPropagation(child);
          rect.MoveBy(child.BorderBoxRect.Location());
          add(rect);
        }
        // The floats in the blocks in it that don't contain their own.
        if (containsFloats)
        {
          AddFloatsOverflow(fragment, LayoutPoint {}, add, true);
        }
        for (const auto &line : fragment.Lines)
        {
          add(line.ScrollableOverflow);
        }
        AddOutOfFlowOverflow(box, fragment, LayoutPoint {}, add);
        if (box.ClipsOverflow())
        {
          add(LayoutRect(client.X(), client.Y(), 1_lu, std::max(0_lu, clientBottom - client.Y())));
        }
        return overflow;
      }

      /// @brief The scrollable overflow of @p fragment, a table's, row group's or row's: its border box, and
      /// what reaches past it of its children and the absolutely positioned boxes it contains.
      KRYS_NODISCARD static LayoutRect TablePartOverflow(const BoxFragment &fragment) noexcept
      {
        auto overflow = LayoutRect(LayoutPoint {}, fragment.BorderBoxRect.Size());
        auto add = [&](const LayoutRect &rect)
        {
          overflow.Unite(rect);
        };
        for (const auto &child : fragment.Children)
        {
          if (!child.GeneratingBox->IsOutOfFlowPositioned())
          {
            auto rect = OverflowForPropagation(child);
            rect.MoveBy(child.BorderBoxRect.Location());
            add(rect);
          }
        }
        AddOutOfFlowOverflow(Downcast<ElementBox>(*fragment.GeneratingBox), fragment, LayoutPoint {}, add);
        return overflow;
      }

      /// @brief The scrollable overflow of @p fragment, one of a box that columns break.
      KRYS_NODISCARD LayoutRect BrokenBoxOverflow(const BoxFragment &fragment) const noexcept
      {
        const auto &box = Downcast<ElementBox>(*fragment.GeneratingBox);
        if (box.IsTableBox() || (box.IsInternalTableBox() && !box.IsTableCell()))
        {
          return TablePartOverflow(fragment);
        }
        auto edges = ResolveBlockLayoutBoxEdges(box, 0_lu);
        if (!fragment.IsFirstForBox)
        {
          edges.Border.Top = 0_lu;
        }
        if (!fragment.IsLastForBox)
        {
          edges.Border.Bottom = 0_lu;
        }
        return ScrollableOverflowRect(box, fragment, edges,
                                      fragment.BorderBoxRect.Height() - edges.Border.Bottom);
      }

      template <typename TAdd>
      static void AddFloatsOverflow(const BoxFragment &parent, LayoutPoint offset, TAdd &add,
                                    bool top) noexcept
      {
        for (const auto &child : parent.Children)
        {
          const auto *childBox = DynamicDowncast<ElementBox>(*child.GeneratingBox);
          if (!childBox || childBox->IsOutOfFlowPositioned())
          {
            continue;
          }
          auto childOffset = offset;
          childOffset.MoveBy(child.BorderBoxRect.Location());
          if (childBox->IsFloatingPositioned())
          {
            if (!top)
            {
              auto rect = OverflowForPropagation(child);
              rect.MoveBy(childOffset);
              add(rect);
            }
            continue;
          }
          if (childBox->IsBlockLevelBox() && !IsBlockFormattingContextRoot(*childBox))
          {
            AddFloatsOverflow(child, childOffset, add, false);
          }
        }
      }

      template <typename TAdd>
      static void AddOutOfFlowOverflow(const ElementBox &containingBlock, const BoxFragment &parent,
                                       LayoutPoint offset, TAdd &add) noexcept
      {
        for (const auto &child : parent.Children)
        {
          auto childOffset = offset;
          childOffset.MoveBy(child.BorderBoxRect.Location());
          const auto &childBox = *child.GeneratingBox;
          // Fixed boxes in the initial containing block don't scroll with the content.
          if (childBox.IsOutOfFlowPositioned() && &childBox.OutOfFlowContainingBlock() == &containingBlock
              && !(childBox.IsFixedPositioned() && Is<InitialContainingBlock>(containingBlock)))
          {
            auto rect = OverflowForPropagation(child);
            rect.MoveBy(childOffset);
            add(rect);
          }
          AddOutOfFlowOverflow(containingBlock, child, childOffset, add);
        }
      }

      /// @brief Whether @p box's content overflows its client box, vertically and horizontally (physically,
      /// as its scrollbars go), rounded to whole pixels. A box with no room across a scrollbar doesn't show
      /// it, as in Chrome.
      KRYS_NODISCARD static BlockLayoutScrollbarAxes
        ContentOverflows(const ElementBox &box, const BoxFragment &fragment,
                         const BlockLayoutBoxEdges &edges) noexcept
      {
        auto client = ClientBoxRect(box, fragment, edges);
        const auto &overflow = fragment.ScrollableOverflow;
        const auto &size = fragment.BorderBoxRect.Size();
        auto alongBlockAxis = RoundToInt(overflow.Height()) > RoundToInt(client.Height())
                              && size.Width() > edges.Border.Left + edges.Border.Right;
        auto alongInlineAxis = RoundToInt(overflow.Width()) > RoundToInt(client.Width())
                               && size.Height() > edges.Border.Top + edges.Border.Bottom;
        if (box.Style().GetWritingMode().IsVertical())
        {
          return {alongInlineAxis, alongBlockAxis};
        }
        return {alongBlockAxis, alongInlineAxis};
      }

      /// @brief Records the used margins of @p fragment and those under it.
      void RecordMargins(BoxFragment &fragment) const noexcept
      {
        if (!Is<InitialContainingBlock>(*fragment.GeneratingBox)
            && _layoutState->HasBoxGeometry(*fragment.GeneratingBox))
        {
          const auto &geometry = _layoutState->GeometryForBox(*fragment.GeneratingBox);
          auto fromRight = HasEdgesFromLineRight(*fragment.GeneratingBox);
          auto fromBottom = HasMarginsFromBottom(*fragment.GeneratingBox);
          fragment.Margin = {fromBottom ? geometry.MarginAfter() : geometry.MarginBefore(),
                             fromRight ? geometry.MarginStart() : geometry.MarginEnd(),
                             fromBottom ? geometry.MarginBefore() : geometry.MarginAfter(),
                             fromRight ? geometry.MarginEnd() : geometry.MarginStart()};
        }
        for (auto &child : fragment.Children)
        {
          RecordMargins(child);
        }
      }

      /// @brief Whether @p box, whose height is auto, passes its containing block's height on to its
      /// children's percentage heights, as an anonymous block does, and in quirks mode most blocks.
      /// @see https://www.w3.org/TR/CSS2/visuren.html#anonymous-block-level
      /// @see https://quirks.spec.whatwg.org/#the-percentage-height-calculation-quirk
      KRYS_NODISCARD bool PassesPercentageBasisThrough(const ElementBox &box) const noexcept
      {
        auto isAnonymousBlock = box.IsAnonymous() && box.Style().Display() == css::computed::Display::Block;
        return (isAnonymousBlock || _tree.GetDocument().InQuirksMode())
               && box.Style().LogicalHeight().IsAuto() && !box.IsTableCell() && !box.IsFlexBox()
               && !box.IsGridFormattingContext() && !box.IsOutOfFlowPositioned()
               && !box.IsInitialContainingBlock() && !box.Parent().IsTableCell();
      }

      /// @brief The height of @p box's containing block that percentages of its heights are of, if that's
      /// definite: past anonymous blocks, and as that's being laid out or measured.
      KRYS_NODISCARD Maybe<LayoutUnit> ContainingBlockHeight(const ElementBox &box) const noexcept
      {
        if (auto known = _knownHeights.find(&box);
            known != _knownHeights.end() && known->second.ContainingBlock)
        {
          return known->second.ContainingBlock;
        }
        // A grid item's is its grid area's; and along its own axes, a box in an orthogonal flow has its
        // containing block's width.
        if (box.IsInitialContainingBlock() || box.IsGridItem() || _orthogonalEdges.contains(&box))
        {
          return null;
        }
        const auto *container = &FormattingContext::ContainingBlock(box);
        while (container->IsAnonymous() && container->IsBlockBox() && !container->IsInitialContainingBlock())
        {
          container = &container->Parent();
        }
        auto height = _definiteContentHeights.find(container);
        return height == _definiteContentHeights.end() ? null : height->second;
      }

      /// @brief Whether @p box is a form control whose min-content height is 0, for a height or maximum
      /// height that's a percentage.
      /// @see https://drafts.csswg.org/css-sizing-3/#min-content-zero
      KRYS_NODISCARD bool IsCompressedInHeight(const ElementBox &box) const noexcept
      {
        const auto *element = _tree.GeneratingElement(box);
        const auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
        const auto &style = box.Style();
        return htmlElement && Is<HTMLFormControlElement>(*htmlElement)
               && (style.LogicalHeight().IsPercentOrCalculated()
                   || style.LogicalMaxHeight().IsPercentOrCalculated());
      }

      /// @brief How far `align-content` moves the content of @p box down in it, if it's a block container
      /// with @p space around its content. A cell's is aligned by its row.
      /// @see https://drafts.csswg.org/css-align-3/#distribution-block
      KRYS_NODISCARD LayoutUnit BlockContentAlignmentOffset(const ElementBox &box,
                                                            LayoutUnit space) const noexcept
      {
        const auto &style = box.Style();
        if (style.AlignContent().IsNormal() || !box.IsBlockContainer() || box.IsFlexBox()
            || box.IsGridFormattingContext() || box.IsTableCell() || box.IsTableBox() || box.IsMathBox()
            || box.IsReplacedBox() || TextControlOf(_tree.GeneratingElement(box)))
        {
          return 0_lu;
        }
        auto alignment = css::ToUsed<css::used::ContentAlignment>(
          style.AlignContent(), css::used::ContentPosition::Normal,
          css::used::ContentAlignmentContext {LogicalBoxAxis::Block, style.GetWritingMode()});
        if (alignment.IsNormal() || alignment.IsStartward())
        {
          return 0_lu;
        }
        // By default it's safe, but in a scroll container, which can reach what overflows its start.
        if (space <= 0
            && (alignment.Overflow() == css::used::OverflowAlignment::Safe
                || (alignment.Overflow() == css::used::OverflowAlignment::Default && !box.IsScrollContainer())
                || alignment.Position() == css::used::ContentPosition::Normal))
        {
          return 0_lu;
        }
        return alignment.IsCentered() ? space / 2 : space;
      }

      /// @brief The content height @p box is given while it's measured, by what lays it out.
      KRYS_NODISCARD Maybe<LayoutUnit> GivenContentHeight(const ElementBox &box) const noexcept
      {
        auto known = _knownHeights.find(&box);
        return known == _knownHeights.end() ? null : known->second.Content;
      }

      /// @brief The box whose content height percentages of @p box's heights are of: the one it's in, past
      /// inline boxes and anonymous blocks.
      KRYS_NODISCARD static const ElementBox &PercentageHeightContainer(const ElementBox &box) noexcept
      {
        const auto *container = &box.Parent();
        while (
          container->IsInlineBox()
          || (container->IsAnonymous() && container->IsBlockBox() && !container->IsInitialContainingBlock()))
        {
          container = &container->Parent();
        }
        return *container;
      }

      /// @brief How much of its containing block's height the margins of @p box, @p margin on its flow's
      /// sides, leave out when it fills it: not that of a block in normal flow next to an edge of its
      /// containing block that margins would collapse through, as in Chrome.
      /// @see https://drafts.csswg.org/css-sizing-3/#stretch-fit-sizing
      KRYS_NODISCARD LayoutUnit StretchMargins(const ElementBox &box,
                                               const BlockLayoutEdges &margin) const noexcept
      {
        const auto &container = PercentageHeightContainer(box);
        if (!box.IsBlockLevelBox() || !box.IsInFlow() || box.IsFlexItem() || box.IsGridItem()
            || IsBlockFormattingContextRoot(container))
        {
          return margin.Top + margin.Bottom;
        }
        auto edges = ResolveBlockLayoutBoxEdges(container, _viewportWidth);
        auto top = edges.Border.Top > 0 || edges.Padding.Top > 0 ? margin.Top : 0_lu;
        auto bottom = edges.Border.Bottom > 0 || edges.Padding.Bottom > 0 ? margin.Bottom : 0_lu;
        return top + bottom;
      }

      /// @brief How high @p box's border box is, with the margins @p margin, if it fills its containing
      /// block, @p containingBlockHeight high, as `stretch` makes it; nothing if that's indefinite, or only
      /// passed on by its containing block in quirks mode. (In an orthogonal flow, being laid out along its
      /// own axes, its containing block's height is its width there, which all its margins take room from.)
      /// @see https://drafts.csswg.org/css-sizing-4/#sizing-values
      KRYS_NODISCARD Maybe<LayoutUnit> StretchedHeight(const ElementBox &box,
                                                       Maybe<LayoutUnit> containingBlockHeight,
                                                       const BlockLayoutEdges &margin) const noexcept
      {
        if (auto space = _outOfFlowSpace.find(&box); space != _outOfFlowSpace.end())
        {
          return space->second.Height();
        }
        auto alongOwnAxes = _orthogonalEdges.contains(&box);
        if (!containingBlockHeight
            || (!alongOwnAxes && PassesPercentageBasisThrough(PercentageHeightContainer(box))))
        {
          return null;
        }
        return *containingBlockHeight
               - (alongOwnAxes ? margin.Top + margin.Bottom : StretchMargins(box, margin));
      }

      /// @brief The same for its width.
      KRYS_NODISCARD LayoutUnit StretchedWidth(const ElementBox &box, LayoutUnit containingBlockWidth,
                                               const BlockLayoutEdges &margin) const noexcept
      {
        if (auto space = _outOfFlowSpace.find(&box); space != _outOfFlowSpace.end())
        {
          return space->second.Width();
        }
        return containingBlockWidth
               - (_orthogonalEdges.contains(&box)
                    ? StretchMargins(box, BlockLayoutEdgesOnFlowSides(box, margin))
                    : margin.Left + margin.Right);
      }

      /// @brief The content height that @p size, @p box's height or a limit on it, gives it, less the room
      /// its scrollbars take, in a containing block @p containingBlockHeight high if that's definite; nothing
      /// if it acts as auto, or its content's height, which isn't known yet.
      template <typename TSize>
      KRYS_NODISCARD Maybe<LayoutUnit> ContentHeightFromStyle(const ElementBox &box, const TSize &size,
                                                              Maybe<LayoutUnit> containingBlockHeight,
                                                              const BlockLayoutBoxEdges &edges) const noexcept
      {
        auto scrollbars = edges.Scrollbar.Top + edges.Scrollbar.Bottom;
        if (size.IsFillAvailable())
        {
          auto stretched = StretchedHeight(box, containingBlockHeight, edges.Margin);
          return stretched
                   ? Maybe<LayoutUnit>(std::max(-scrollbars, *stretched - edges.VerticalBorderAndPadding()))
                   : null;
        }
        return BlockLayoutSizeLessScrollbars(size, containingBlockHeight, edges.VerticalBorderAndPadding(),
                                             scrollbars, box.Style());
      }

      /// @brief @p box's content height, if that's definite before its content is laid out: the one it's
      /// given, or its style's.
      KRYS_NODISCARD Maybe<LayoutUnit> DefiniteContentHeight(const ElementBox &box) const noexcept
      {
        // A cell's is up to its row.
        if (box.IsTableCell() || _indefiniteFlexedHeights.contains(&box))
        {
          return null;
        }
        if (auto given = GivenContentHeight(box))
        {
          return given;
        }
        auto basis = ContainingBlockHeight(box);
        auto orthogonal = _orthogonalEdges.find(&box);
        auto edges =
          orthogonal == _orthogonalEdges.end() ? ResolveBlockLayoutBoxEdges(box, 0_lu) : orthogonal->second;
        edges.Scrollbar = ScrollbarSpace(box);
        const auto &style = box.Style();
        auto contentHeight = [&](const auto &size)
        {
          return BlockLayoutNonNegative(ContentHeightFromStyle(box, size, basis, edges));
        };
        if (auto height = contentHeight(style.LogicalHeight()))
        {
          return BlockLayoutClamp(*height, contentHeight(style.LogicalMinHeight()),
                                  contentHeight(style.LogicalMaxHeight()));
        }
        return PassesPercentageBasisThrough(box) ? basis : null;
      }

      /// @brief What @p measure gives of @p box while its heights are @p heights.
      KRYS_NODISCARD auto WithKnownHeights(const ElementBox &box, const BlockLayoutKnownHeights &heights,
                                           const auto &measure) noexcept
      {
        auto previous = std::exchange(_knownHeights[&box], heights);
        auto restore = MakeScopeExit([&] { _knownHeights.insert_or_assign(&box, previous); });
        return measure();
      }

      /// @brief Whether the height of a box with @p style, or a limit on it, depends on its containing
      /// block's height: it's a percentage or `stretch`.
      KRYS_NODISCARD static bool HasHeightOfContainingBlock(const css::ComputedStyle &style) noexcept
      {
        auto isOfContainingBlock = [](const auto &size)
        {
          return size.IsPercentOrCalculated() || size.IsFillAvailable();
        };
        return isOfContainingBlock(style.LogicalHeight()) || isOfContainingBlock(style.LogicalMinHeight())
               || isOfContainingBlock(style.LogicalMaxHeight());
      }

      /// @brief Whether the height of something in @p box depends on its: a percentage of it, or `stretch`.
      KRYS_NODISCARD static bool HoldsHeightsOfContainingBlock(const ElementBox &box) noexcept
      {
        for (auto *child = box.FirstChild(); child; child = child->NextSibling())
        {
          const auto *childBox = DynamicDowncast<ElementBox>(*child);
          if (childBox && !childBox->IsOutOfFlowPositioned()
              && (HasHeightOfContainingBlock(childBox->Style())
                  || (childBox->IsAnonymous() && HoldsHeightsOfContainingBlock(*childBox))))
          {
            return true;
          }
        }
        return false;
      }

      /// @brief Whether @p box's minimum and maximum widths may depend on its height: with a height in it
      /// that's a percentage or `stretch`, a box in an orthogonal flow, or a flex item or stretched grid item
      /// with a ratio.
      KRYS_NODISCARD static bool WidthsMayDependOnHeight(const ElementBox &box) noexcept
      {
        const auto &style = box.Style();
        auto hasRatio = box.IsReplacedBox() || style.AspectRatio().HasRatio();
        if (BlockLayoutIsOrthogonal(box) || HasHeightOfContainingBlock(style)
            || (hasRatio && box.IsFlexItem())
            || (hasRatio && box.IsGridItem()
                && GridItemAlignment(box.Parent(), box, false).Position()
                     == css::used::SelfPosition::Stretch))
        {
          return true;
        }
        for (auto *child = box.FirstChild(); child; child = child->NextSibling())
        {
          const auto *childBox = DynamicDowncast<ElementBox>(*child);
          if (childBox && !childBox->IsOutOfFlowPositioned() && WidthsMayDependOnHeight(*childBox))
          {
            return true;
          }
        }
        return false;
      }

      /// @brief @p cell's content height if its style says a fixed one, whatever height its row gives it.
      KRYS_NODISCARD Maybe<LayoutUnit> FixedTableCellHeight(const ElementBox &cell) const noexcept
      {
        const auto &style = cell.Style();
        // In quirks mode, it's all for what's in it, as the render tree has it.
        auto borderAndPadding = _tree.GetDocument().InQuirksMode()
                                  ? 0_lu
                                  : ResolveBlockLayoutBoxEdges(cell, 0_lu).VerticalBorderAndPadding();
        auto contentHeight = [&](const auto &size)
        {
          return BlockLayoutContentSize(size, null, borderAndPadding, style);
        };
        return style.LogicalHeight().TryFixed()
                 ? Maybe<LayoutUnit>(BlockLayoutClamp(*contentHeight(style.LogicalHeight()),
                                                      contentHeight(style.LogicalMinHeight()),
                                                      contentHeight(style.LogicalMaxHeight())))
                 : null;
      }

      /// @brief What the sizes of @p box, a replaced box with the edges @p edges, are of in a containing
      /// block
      /// @p containingBlockWidth wide and @p containingBlockHeight high, each if that's definite; or in a
      /// table cell with a fixed height, for its heights, that height, so that the row the cell is in, which
      /// it may size, doesn't resize it. In quirks mode, percentages of its minimum and maximum heights don't
      /// reach past blocks with auto heights, as in Chrome.
      KRYS_NODISCARD ReplacedSizeBasis ReplacedSizeBasisOf(const ElementBox &box,
                                                           Maybe<LayoutUnit> containingBlockWidth,
                                                           Maybe<LayoutUnit> containingBlockHeight,
                                                           const BlockLayoutBoxEdges &edges) const noexcept
      {
        auto heightLimits = containingBlockHeight;
        if (const auto &container = PercentageHeightContainer(box); !box.IsOutOfFlowPositioned())
        {
          auto cellHeight = container.IsTableCell() ? FixedTableCellHeight(container) : null;
          containingBlockHeight = cellHeight ? cellHeight : containingBlockHeight;
          heightLimits = PassesPercentageBasisThrough(container) ? null : containingBlockHeight;
        }
        return {containingBlockWidth, containingBlockHeight, heightLimits,
                containingBlockWidth
                  ? Maybe<LayoutUnit>(StretchedWidth(box, *containingBlockWidth, edges.Margin))
                  : null,
                StretchedHeight(box, containingBlockHeight, edges.Margin)};
      }

      /// @brief Whether @p box, the root or the body, fills the viewport, as in quirks mode they do with auto
      /// heights in flow.
      /// @see https://quirks.spec.whatwg.org/#the-html-element-fills-the-viewport-quirk
      /// @see https://quirks.spec.whatwg.org/#the-body-element-fills-the-html-element-quirk
      KRYS_NODISCARD bool StretchesToViewport(const ElementBox &box) const noexcept
      {
        return _tree.GetDocument().InQuirksMode() && (box.IsDocumentBox() || box.IsBodyBox())
               && box.Style().LogicalHeight().IsAuto() && !box.IsFloatingPositioned()
               && !box.IsOutOfFlowPositioned() && box.IsBlockLevelBox();
      }

      /// @brief The extent of the viewport along the block axis of a box in writing mode @p writingMode.
      KRYS_NODISCARD LayoutUnit ViewportBlockExtent(WritingMode writingMode) const noexcept
      {
        // The viewport sizes are along the root element's axes.
        auto rootIsVertical = _rootWritingMode.IsVertical();
        auto physicalWidth = rootIsVertical ? _viewportHeight : _viewportWidth;
        auto physicalHeight = rootIsVertical ? _viewportWidth : _viewportHeight;
        return writingMode.IsVertical() ? physicalWidth : physicalHeight;
      }

      /// @brief The inline size @p box, whose writing mode is perpendicular to its flow's, has available
      /// where its containing block's block size isn't definite: the viewport's, or if they're smaller and
      /// definite, its containing block's limit, or the nearest scroll container's size or limit.
      /// @see https://drafts.csswg.org/css-writing-modes-4/#orthogonal-auto
      KRYS_NODISCARD LayoutUnit AvailableOrthogonalSize(const ElementBox &box) const noexcept
      {
        auto writingMode = BlockLayoutFlowWritingMode(box);
        auto available = ViewportBlockExtent(writingMode);
        auto isContainingBlock = true;
        for (const auto *ancestor = &FormattingContext::ContainingBlock(box);
             !ancestor->IsInitialContainingBlock(); ancestor = &FormattingContext::ContainingBlock(*ancestor))
        {
          auto isScrollContainer = ancestor->IsScrollContainer();
          // A cell's height is only the least that it has.
          if ((std::exchange(isContainingBlock, false) || isScrollContainer) && !ancestor->IsTableCell())
          {
            const auto &style = ancestor->Style();
            auto edges = ResolveBlockLayoutBoxEdges(*ancestor, 0_lu);
            auto isParallel = style.GetWritingMode().IsVertical() == writingMode.IsVertical();
            auto fixed = [&](const auto &size) -> Maybe<LayoutUnit>
            {
              return isParallel
                       ? ContentHeightFromStyle(*ancestor, size, null, edges)
                       : BlockLayoutContentSize(size, null, edges.HorizontalBorderAndPadding(), style);
            };
            auto size = isParallel ? fixed(style.LogicalHeight()) : fixed(style.LogicalWidth());
            auto minimum = isParallel ? fixed(style.LogicalMinHeight()) : fixed(style.LogicalMinWidth());
            auto maximum = isParallel ? fixed(style.LogicalMaxHeight()) : fixed(style.LogicalMaxWidth());
            if (size || maximum)
            {
              available =
                std::min(available, BlockLayoutClamp(size.value_or(LayoutUnit::Max()), minimum, maximum));
            }
          }
          if (isScrollContainer)
          {
            break;
          }
        }
        return available;
      }

      /// @brief Lays out @p box, whose writing mode is perpendicular to its flow's, as `LayoutBlockBox` does
      /// (@p insetContentWidth and @p insetContentHeight along its flow's axes): in its own writing mode, as
      /// wide (along its inline axis) as its containing block is high if that's definite, or else as
      /// `AvailableOrthogonalSize` says; and places it in its flow, its border box
      /// turned into the flow's axes. While it's measured, @p definiteContainingBlockWidth is null.
      /// @see https://drafts.csswg.org/css-writing-modes-4/#orthogonal-flows
      KRYS_NODISCARD LaidOutBlockBox LayoutOrthogonalBlockBox(
        const ElementBox &box, Maybe<LayoutUnit> definiteContainingBlockWidth,
        Maybe<LayoutUnit> containingBlockHeight, LayoutUnit contentLeft, LayoutUnit top,
        PlacedFloats &placedFloats, Maybe<LayoutUnit> insetContentWidth = null,
        Maybe<LayoutUnit> insetContentHeight = null, Maybe<BlockLayoutEdges> borders = null) noexcept
      {
        auto containingBlockWidth = definiteContainingBlockWidth.value_or(0_lu);
        auto flowWritingMode = BlockLayoutFlowWritingMode(box);
        auto ownWritingMode = box.Style().GetWritingMode();
        auto flowEdges = ResolveBlockLayoutBoxEdges(box, containingBlockWidth);
        auto availableInlineSize =
          containingBlockHeight ? *containingBlockHeight : AvailableOrthogonalSize(box);
        // Borders it's given (a cell's collapsed ones) are on its flow's sides.
        auto ownEdges = ResolveBlockLayoutBoxEdges(box.Style(), containingBlockWidth, ownWritingMode);
        if (borders)
        {
          ownEdges.Border = BlockLayoutEdgesInFlow(*borders, flowWritingMode, ownWritingMode);
        }
        _orthogonalEdges.insert_or_assign(&box, ownEdges);
        // The sizes a flex or grid container gives it are along its flow's axes.
        auto laidOut = LayoutBlockBox(box, availableInlineSize, definiteContainingBlockWidth, 0_lu, 0_lu,
                                      placedFloats, null, insetContentHeight, insetContentWidth);
        _orthogonalEdges.erase(&box);

        // Its margins are on its flow's sides there, and its border box turned.
        auto margin = flowEdges.Margin;
        auto ownSize = laidOut.Fragment.BorderBoxRect.Size();
        if (!box.IsFloatingPositioned() && box.IsBlockLevelBox() && !box.IsFlexItem() && !box.IsGridItem())
        {
          SolveBlockLayoutInlineMargins(box, margin, containingBlockWidth, ownSize.Height());
        }
        laidOut.Fragment.BorderBoxRect =
          LayoutRect(LayoutPoint(contentLeft + margin.Left, top), ownSize.TransposedSize());
        // Its geometry, which the inline formatting context places floats and atomic inline-level boxes by,
        // is on the flow's sides too.
        ownEdges.Scrollbar = ScrollbarSpace(box);
        auto inFlow = [&](const BlockLayoutEdges &edges)
        {
          return BlockLayoutEdgesInFlow(edges, ownWritingMode, flowWritingMode);
        };
        auto edges = BlockLayoutBoxEdges {margin, inFlow(ownEdges.Border), inFlow(ownEdges.Padding),
                                          inFlow(ownEdges.Scrollbar)};
        auto flowSize = ownSize.TransposedSize();
        auto &geometry = _layoutState->EnsureGeometryForBox(box);
        SetBlockLayoutGeometryEdges(geometry, edges);
        geometry.SetSpaceForScrollbar(LayoutSize(edges.Scrollbar.Left + edges.Scrollbar.Right,
                                                 edges.Scrollbar.Top + edges.Scrollbar.Bottom));
        geometry.SetContentBoxWidth(std::max(0_lu, flowSize.Width() - edges.HorizontalBorderAndPadding()));
        geometry.SetContentBoxHeight(std::max(0_lu, flowSize.Height() - edges.VerticalBorderAndPadding()));
        geometry.SetTopLeft(laidOut.Fragment.BorderBoxRect.Location());
        laidOut.Margin = margin;
        laidOut.TopMargins = AdjoiningMargins {};
        laidOut.TopMargins.Add(margin.Top);
        laidOut.BottomMargins = AdjoiningMargins {};
        laidOut.BottomMargins.Add(margin.Bottom);
        laidOut.CollapsesThrough = false;
        auto across = [&](const Maybe<LayoutUnit> &baseline) -> Maybe<LayoutUnit>
        {
          if (!baseline)
          {
            return null;
          }
          return BlockLayoutRectInFlow(LayoutRect(0_lu, *baseline, 0_lu, 0_lu), ownWritingMode,
                                       flowWritingMode, ownSize)
            .X();
        };
        laidOut.FirstBaselineAcross = across(laidOut.FirstBaseline);
        laidOut.LastBaselineAcross = across(laidOut.LastBaseline);
        laidOut.Baseline = null;
        laidOut.FirstBaseline = null;
        laidOut.LastBaseline = null;
        laidOut.ContentHeight = laidOut.Fragment.ContentBoxRect.Width();
        return laidOut;
      }

      /// @brief Lays out a block box in a containing block @p containingBlockWidth wide, and
      /// @p containingBlockHeight high if that's definite, expecting it at @p top in its parent, whose
      /// content box starts at @p contentLeft. Floats are placed in @p placedFloats, those of the block
      /// formatting context it's in. The fragment comes back at that position. An absolutely positioned box's
      /// @p insetContentWidth, and @p insetContentHeight if it's definite, come from its insets.
      KRYS_NODISCARD LaidOutBlockBox LayoutBlockBox(
        const ElementBox &box, LayoutUnit containingBlockWidth, Maybe<LayoutUnit> containingBlockHeight,
        LayoutUnit contentLeft, LayoutUnit top, PlacedFloats &placedFloats,
        Maybe<LayoutUnit> borderBoxWidthBesideFloats = null, Maybe<LayoutUnit> insetContentWidth = null,
        Maybe<LayoutUnit> insetContentHeight = null, Maybe<BlockLayoutEdges> borders = null) noexcept
      {
        // A box in an orthogonal flow is laid out in its own writing mode, its inline size from its flow's
        // block size.
        if (BlockLayoutIsOrthogonal(box) && !_orthogonalEdges.contains(&box))
        {
          return LayoutOrthogonalBlockBox(box, containingBlockWidth, containingBlockHeight, contentLeft, top,
                                          placedFloats, insetContentWidth, insetContentHeight, borders);
        }
        const auto &style = box.Style();
        auto placedFloatCount = placedFloats.GetList().size();
        auto columnFlowPosition = _columns ? _columns->Flow.CurrentPosition() : ColumnFlow::Position {};
        auto layOutAgain = [&, borderBoxWidthBesideFloats, insetContentWidth, insetContentHeight, borders,
                            columns = _columns, lineClamp = _lineClamp, textBoxTrim = _textBoxTrim]
        {
          if (columns)
          {
            columns->Flow.GoBackTo(columnFlowPosition);
          }
          _lineClamp = lineClamp;
          _textBoxTrim = textBoxTrim;
          return LayoutBlockBox(box, containingBlockWidth, containingBlockHeight, contentLeft, top,
                                placedFloats, borderBoxWidthBesideFloats, insetContentWidth,
                                insetContentHeight, borders);
        };
        if (style.Display() == css::computed::Display::Table || box.IsInlineTableBox())
        {
          // A flex or grid item's sizes are its border box's, less its borders and padding.
          auto itemEdges = ItemBoxEdges(box, containingBlockWidth);
          auto givenWidth = (box.IsFlexItem() || box.IsGridItem()) && insetContentWidth
                              ? Maybe<LayoutUnit>(*insetContentWidth + itemEdges.HorizontalBorderAndPadding())
                              : null;
          auto givenHeight = (box.IsFlexItem() || box.IsGridItem()) && insetContentHeight
                               ? Maybe<LayoutUnit>(*insetContentHeight + itemEdges.VerticalBorderAndPadding())
                               : null;
          auto laidOut = LayoutTableBox(box, containingBlockWidth, containingBlockHeight, contentLeft, top,
                                        borderBoxWidthBesideFloats, givenWidth, givenHeight);
          if (IsMathTable(box))
          {
            // An `<mtable>` is centred on the math axis.
            // @see https://w3c.github.io/mathml-core/#table-or-matrix-mtable
            laidOut.FirstBaseline =
              LayoutUnit((laidOut.Fragment.BorderBoxRect.Height() / 2 + MathAxisHeight(style)).ToInt());
          }
          return laidOut;
        }
        auto edges = ResolveBlockLayoutBoxEdges(box, containingBlockWidth);
        if (auto orthogonal = _orthogonalEdges.find(&box); orthogonal != _orthogonalEdges.end())
        {
          edges = orthogonal->second;
        }
        else if (auto outOfFlow = _outOfFlowEdges.find(&box); outOfFlow != _outOfFlowEdges.end())
        {
          edges = outOfFlow->second;
        }
        if (borders)
        {
          edges.Border = *borders;
        }
        // Its scrollbars take room from its content: from a width or height its caller gives too.
        edges.Scrollbar = ScrollbarSpace(box);
        auto &[margin, border, padding, scrollbar] = edges;
        // Its container's `margin-trim` may trim its top margin.
        auto topIsTrimmed = _trimmedTopMargins.contains(&box);
        if (topIsTrimmed)
        {
          margin.Top = 0_lu;
        }
        auto horizontalScrollbars = scrollbar.Left + scrollbar.Right;
        auto verticalScrollbars = scrollbar.Top + scrollbar.Bottom;
        if (insetContentWidth)
        {
          insetContentWidth = std::max(0_lu, *insetContentWidth) - horizontalScrollbars;
        }
        if (insetContentHeight)
        {
          insetContentHeight = std::max(0_lu, *insetContentHeight) - verticalScrollbars;
        }
        auto horizontalBorderAndPadding = edges.HorizontalBorderAndPadding();
        auto verticalBorderAndPadding = edges.VerticalBorderAndPadding();
        auto legendSpace = 0_lu;
        auto contentWidthFromStyle = [&](const auto &length, Maybe<LayoutUnit> basis)
        {
          return BlockLayoutSizeLessScrollbars(length, basis, horizontalBorderAndPadding,
                                               horizontalScrollbars, style);
        };
        auto contentHeightFromStyle = [&](const auto &length, Maybe<LayoutUnit> basis)
        {
          // What a rendered legend adds to the border takes room from the content, and doesn't add to a
          // height that leaves the border out.
          auto height = ContentHeightFromStyle(box, length, basis, edges);
          return height && style.BoxSizing() == css::computed::BoxSizing::ContentBox
                     && !length.IsFillAvailable()
                   ? Maybe<LayoutUnit>(*height - legendSpace)
                   : height;
        };
        auto isFloat = box.IsFloatingPositioned();
        // Floats, inline-blocks, ruby annotations and boxes in orthogonal flows shrink to fit, and their auto
        // margins are 0. A form control does too, a block-level one with its auto margins solved.
        // @see https://drafts.csswg.org/css-writing-modes-4/#orthogonal-auto
        // @see https://www.w3.org/TR/CSS2/visudet.html#float-width
        // @see https://www.w3.org/TR/CSS2/visudet.html#inlineblock-width
        auto shrinksToFit =
          (isFloat || box.IsInlineBlockBox() || box.IsRubyAnnotationBox()
           || style.Display() == css::computed::Display::InlineFlex
           || style.Display() == css::computed::Display::InlineGrid
           || style.Display() == css::computed::Display::InlineGridLanes || _orthogonalEdges.contains(&box)
           || ShrinksToFitAsControl(box) || ShrinksToFitAsMath(box))
          && !box.IsReplacedBox();
        // A replaced box's size comes from its content. A flex or grid item given only one of them takes the
        // other from it.
        auto replacedSizer = [&]
        {
          auto basis = ReplacedSizeBasisOf(box, containingBlockWidth, containingBlockHeight, edges);
          if (borderBoxWidthBesideFloats)
          {
            basis.StretchedWidth = borderBoxWidthBesideFloats;
          }
          return ReplacedBoxSizer(box, basis, edges, _tree.MissingImage(box));
        };
        auto replacedSize =
          box.IsReplacedBox()
              && (!insetContentWidth || ((box.IsFlexItem() || box.IsGridItem()) && !insetContentHeight))
            ? Maybe<LayoutSize>(replacedSizer().UsedSize(insetContentWidth, insetContentHeight))
            : null;
        if (replacedSize && ImageCollapsesToEmpty(box))
        {
          replacedSize = LayoutSize {};
        }
        if (replacedSize)
        {
          insetContentWidth = replacedSize->Width();
          insetContentHeight = replacedSize->Height();
        }

        // Its height if it's definite before its content is laid out, which what's in it may take its width
        // from.
        auto heightBeforeContent = [&]
        {
          if (insetContentHeight)
          {
            return insetContentHeight;
          }
          auto height = contentHeightFromStyle(style.LogicalHeight(), containingBlockHeight);
          return height && !box.IsTableCell()
                   ? Maybe<LayoutUnit>(BlockLayoutClamp(
                       *height, contentHeightFromStyle(style.LogicalMinHeight(), containingBlockHeight),
                       contentHeightFromStyle(style.LogicalMaxHeight(), containingBlockHeight)))
                   : null;
        };
        auto withKnownHeights = [&](const auto &measure)
        {
          return WithKnownHeights(box, {containingBlockHeight, BlockLayoutNonNegative(heightBeforeContent())},
                                  measure);
        };

        // Width: the specified one, or else what's left of the containing block (or for a float, as much as
        // its content needs of that), then clamped by min and max.
        auto available = std::max(-horizontalScrollbars, containingBlockWidth - margin.Left - margin.Right
                                                           - horizontalBorderAndPadding);
        // A percentage of an orthogonal cell's shares its table's height once its rows are sized; until then
        // it's auto.
        auto widthBasis = box.IsTableCell() ? Maybe<LayoutUnit> {} : Maybe<LayoutUnit>(containingBlockWidth);
        auto width =
          insetContentWidth ? insetContentWidth : contentWidthFromStyle(style.LogicalWidth(), widthBasis);
        // A float avoider has what's beside the floats available.
        auto outerSizedByContent =
          std::exchange(_sizedByContent, Pair<const Box *, LayoutUnit> {&box, containingBlockWidth});
        auto restoreSizedByContent = MakeScopeExit([&] { _sizedByContent = outerSizedByContent; });
        auto keywordWidth = [&](const auto &size)
        {
          if (box.IsReplacedBox() || box.IsTableBox())
          {
            return Maybe<LayoutUnit> {};
          }
          auto fillsWidth = size.IsFillAvailable();
          auto keywordAvailable =
            borderBoxWidthBesideFloats ? *borderBoxWidthBesideFloats - horizontalBorderAndPadding
            : fillsWidth ? StretchedWidth(box, containingBlockWidth, margin) - horizontalBorderAndPadding
                         : available;
          return withKnownHeights([&] { return IntrinsicKeywordWidth(box, size, keywordAvailable); });
        };
        // With a ratio, an auto width comes from a definite height, before the containing block or the
        // content sizes it; and an auto height from the width.
        // @see https://drafts.csswg.org/css-sizing-4/#aspect-ratio
        auto aspectRatio = BlockLayoutAspectRatioOf(box, edges);
        auto widthIsSpecified = !insetContentWidth && width.has_value();
        // Math is as wide as it comes to, unless its style or what it's in says otherwise.
        auto mathType = MathTypeOf(box);
        auto fitsMath = mathType != MathLayoutType::None && mathType != MathLayoutType::Token && !width
                        && style.LogicalWidth().IsAuto() && !aspectRatio && ShrinksToFitAsMath(box)
                        && !SizeContainment(box).first && !SizeContainment(box).second;
        auto widthFromRatio = false;
        if (!width && !insetContentWidth)
        {
          width = keywordWidth(style.LogicalWidth());
          widthFromRatio =
            BlockLayoutIsContentSize(style.LogicalWidth()) && aspectRatio && heightBeforeContent();
        }
        if (!width && aspectRatio)
        {
          if (auto height = heightBeforeContent())
          {
            width = std::max(-horizontalScrollbars, aspectRatio->WidthFor(*height + verticalBorderAndPadding)
                                                      - horizontalBorderAndPadding);
            widthFromRatio = true;
          }
        }
        if (!width && shrinksToFit)
        {
          auto intrinsic = withKnownHeights([&] { return ContentIntrinsicWidths(box); });
          width = std::min(std::max(intrinsic.Minimum, available), intrinsic.Maximum);
        }
        if (!width && borderBoxWidthBesideFloats)
        {
          // A float avoider narrowed to fit beside floats.
          width = std::max(-horizontalScrollbars, *borderBoxWidthBesideFloats - horizontalBorderAndPadding);
        }
        auto minWidth = contentWidthFromStyle(style.LogicalMinWidth(), widthBasis);
        auto maxWidth = contentWidthFromStyle(style.LogicalMaxWidth(), widthBasis);
        if (!minWidth)
        {
          minWidth = keywordWidth(style.LogicalMinWidth());
        }
        if (!maxWidth)
        {
          maxWidth = keywordWidth(style.LogicalMaxWidth());
        }
        if (aspectRatio && !insetContentWidth)
        {
          // The automatic minimum width of a width from the ratio is its minimum content width: the width
          // from the ratio, or the content's if wider. Unspecified limits come from the height's.
          auto isAutomatic = widthFromRatio && style.LogicalMinWidth().IsAuto()
                             && BlockLayoutInlineOverflow(style) == css::computed::Overflow::Visible;
          auto limits =
            BlockLayoutSizeLimits {minWidth ? *minWidth + horizontalBorderAndPadding : 0_lu,
                                   maxWidth ? *maxWidth + horizontalBorderAndPadding : LayoutUnit::Max()};
          if (isAutomatic)
          {
            auto content = box.FirstChild() ? withKnownHeights([&] { return ContentIntrinsicWidths(box); })
                                            : IntrinsicWidths {};
            limits.Minimum = std::max(*width, content.Minimum) + horizontalBorderAndPadding;
          }
          limits = ConstrainLimitsByAspectRatio(
            limits,
            TransferredAspectRatioLimits(
              *aspectRatio, contentHeightFromStyle(style.LogicalMinHeight(), containingBlockHeight),
              contentHeightFromStyle(style.LogicalMaxHeight(), containingBlockHeight),
              verticalBorderAndPadding, true),
            width.value_or(available) + horizontalBorderAndPadding, isAutomatic, widthIsSpecified,
            minWidth.has_value(), maxWidth.has_value());
          minWidth = std::max(-horizontalScrollbars, limits.Minimum - horizontalBorderAndPadding);
          maxWidth = limits.Maximum == LayoutUnit::Max()
                       ? null
                       : Maybe<LayoutUnit>(
                           std::max(-horizontalScrollbars, limits.Maximum - horizontalBorderAndPadding));
        }
        auto usedWidth = insetContentWidth ? *insetContentWidth
                                           : BlockLayoutClamp(width.value_or(available), minWidth, maxWidth);
        if (usedWidth < 0)
        {
          // Its scrollbars don't fit in it: they take what room there is, and its content none.
          horizontalBorderAndPadding += usedWidth;
          horizontalScrollbars += usedWidth;
          usedWidth = 0_lu;
        }

        // Auto margins of a block-level box in normal flow take what's left: shared if both are auto.
        // Over-constrained, the end margin gives way: the right one, which doesn't move the box, or in a
        // right-to-left containing block the left one, which does. A float's and an inline-level box's are 0.
        // @see https://www.w3.org/TR/CSS2/visudet.html#blockwidth
        auto solvesMargins = !isFloat && !box.IsFlexItem() && !box.IsGridItem() && !IsMathItem(box)
                             && (box.IsBlockLevelBox() || box.IsTableCaption())
                             && (!insetContentWidth || replacedSize);
        if (solvesMargins)
        {
          SolveBlockLayoutInlineMargins(box, margin, containingBlockWidth,
                                        horizontalBorderAndPadding + usedWidth);
        }

        // A box whose content is skipped (`content-visibility: hidden`, or `auto` while it's not relevant to
        // the user) lays out none of it, its size containment sizing it.
        // @see https://drafts.csswg.org/css-contain-2/#skips-its-contents
        const auto *skippingElement = _tree.GeneratingElement(box);
        auto skipsContent = skippingElement && css::used::IsSkippedContentRoot(style, *skippingElement);

        // A fieldset's rendered legend is laid out before its content, which starts after it: what's left of
        // it past the border is added to that.
        auto legend = Maybe<RenderedLegendLayout> {};
        if (const auto *legendBox = skipsContent ? nullptr : RenderedLegendOf(box))
        {
          legend = LayoutRenderedLegend(box, *legendBox, edges, usedWidth,
                                        BlockLayoutNonNegative(heightBeforeContent()), placedFloats);
          legendSpace = legend->Space;
          border.Top += legendSpace;
          verticalBorderAndPadding += legendSpace;
          if (insetContentHeight)
          {
            *insetContentHeight -= legendSpace;
          }
        }

        // Height: the specified one if it resolves, which children's percentages resolve against too; or
        // else the children's.
        // In an orthogonal flow, its containing block's height along its axes is only unknown while it's
        // measured, when percentages in its minimum height are of zero.
        auto minHeightBasis =
          _orthogonalEdges.contains(&box) ? containingBlockHeight.value_or(0_lu) : containingBlockHeight;
        auto minHeight = contentHeightFromStyle(style.LogicalMinHeight(), minHeightBasis);
        auto maxHeight = contentHeightFromStyle(style.LogicalMaxHeight(), containingBlockHeight);
        auto definiteHeight = contentHeightFromStyle(style.LogicalHeight(), containingBlockHeight);
        if (box.IsTableCell())
        {
          // A cell's height is its content's: its row sizes it, from its specified height too.
          minHeight = maxHeight = definiteHeight = null;
        }
        if (auto partHeight = _textControlPartHeights.find(&box); partHeight != _textControlPartHeights.end())
        {
          insetContentHeight = partHeight->second;
        }
        auto measuresContentHeight = _autoHeightBoxes.contains(&box);
        if (measuresContentHeight)
        {
          minHeight = maxHeight = definiteHeight = null;
        }
        // A minimum or maximum height that's its content's is its ratio's from its width, if it has one; or
        // what a flex or grid container's items come to in an auto height, before they're laid out in its
        // own; or else its content's once that's laid out.
        // @see https://drafts.csswg.org/css-sizing-3/#sizing-values
        auto minIsContentHeight = BlockLayoutIsContentSize(style.LogicalMinHeight())
                                  && !(style.LogicalMinHeight().IsMinContent() && IsCompressedInHeight(box));
        auto maxIsContentHeight = BlockLayoutIsContentSize(style.LogicalMaxHeight());
        auto isLimitedByContent = (minIsContentHeight || maxIsContentHeight) && !insetContentHeight
                                  && !measuresContentHeight && !box.IsTableCell();
        auto limitByContent = [&](LayoutUnit height)
        {
          minHeight = minIsContentHeight ? Maybe<LayoutUnit>(height) : minHeight;
          maxHeight = maxIsContentHeight ? Maybe<LayoutUnit>(height) : maxHeight;
        };
        if (isLimitedByContent && aspectRatio)
        {
          limitByContent(aspectRatio->HeightFor(usedWidth + horizontalBorderAndPadding)
                         - verticalBorderAndPadding);
          isLimitedByContent = false;
        }
        // The height what's in it comes to in an auto height that nothing limits.
        auto measureContentHeight = [&]
        {
          _autoHeightBoxes.insert(&box);
          auto measured = LayoutBlockBox(box, containingBlockWidth, containingBlockHeight, contentLeft, top,
                                         placedFloats, null, usedWidth + horizontalScrollbars, null, borders);
          _autoHeightBoxes.erase(&box);
          return measured.ContentHeight;
        };
        if (isLimitedByContent && !skipsContent && (box.IsFlexBox() || box.IsGridFormattingContext()))
        {
          limitByContent(measureContentHeight());
          isLimitedByContent = false;
        }
        if (insetContentHeight)
        {
          definiteHeight = insetContentHeight;
        }
        else if (definiteHeight)
        {
          definiteHeight = BlockLayoutClamp(*definiteHeight, minHeight, maxHeight);
        }
        else if (!containingBlockHeight && !measuresContentHeight && LeavesTableRowUnsized(box))
        {
          definiteHeight = minHeight.value_or(0_lu);
        }
        // As with its width, scrollbars that don't fit in its height take what room there is.
        auto heightLimit = isLimitedByContent && minIsContentHeight ? null
                           : definiteHeight                         ? definiteHeight
                           : maxHeight ? Maybe<LayoutUnit>(BlockLayoutClamp(*maxHeight, minHeight, null))
                                       : null;
        auto minBorderBoxHeight = minHeight ? *minHeight + verticalBorderAndPadding : 0_lu;
        auto maxBorderBoxHeight = maxHeight ? *maxHeight + verticalBorderAndPadding : LayoutUnit::Max();
        if (heightLimit && *heightLimit < 0)
        {
          verticalBorderAndPadding += *heightLimit;
          verticalScrollbars = std::max(0_lu, verticalScrollbars + *heightLimit);
        }
        definiteHeight = BlockLayoutNonNegative(definiteHeight);
        maxHeight = BlockLayoutNonNegative(maxHeight);
        // The height its children's percentage heights resolve against: its own if definite, or in quirks
        // mode, past an auto height, its containing block's, less the body's and the root's margins, borders
        // and padding; but not past a table cell, an absolutely positioned box or the initial containing
        // block.
        auto percentageBasis = _indefiniteFlexedHeights.contains(&box) ? null : definiteHeight;
        // With a ratio, an auto height comes from the width, which children's percentages resolve against
        // (by the ratio rounded to a 64th, as the render tree has it).
        auto heightFromRatio = Maybe<LayoutUnit> {};
        if (aspectRatio && !definiteHeight && !insetContentHeight && !measuresContentHeight)
        {
          heightFromRatio = aspectRatio->HeightFor(usedWidth + horizontalBorderAndPadding);
          percentageBasis = std::max(0_lu, aspectRatio->HeightFor(usedWidth + horizontalBorderAndPadding,
                                                                  LayoutUnit(aspectRatio->Ratio).ToDouble())
                                             - verticalBorderAndPadding);
        }
        // The automatic minimum height lets the content make it taller; unspecified limits come from the
        // width's.
        auto growsPastRatio = style.LogicalMinHeight().IsAuto()
                              && BlockLayoutBlockOverflow(style) == css::computed::Overflow::Visible;
        auto heightByRatio = [&](LayoutUnit content)
        {
          auto limits = BlockLayoutSizeLimits {minBorderBoxHeight, maxBorderBoxHeight};
          if (growsPastRatio)
          {
            limits.Minimum = box.FirstChild() ? std::max(*heightFromRatio, content + verticalBorderAndPadding)
                                              : *heightFromRatio;
          }
          limits = ConstrainLimitsByAspectRatio(
            limits,
            TransferredAspectRatioLimits(*aspectRatio,
                                         contentWidthFromStyle(style.LogicalMinWidth(), containingBlockWidth),
                                         contentWidthFromStyle(style.LogicalMaxWidth(), containingBlockWidth),
                                         horizontalBorderAndPadding, false),
            *heightFromRatio, growsPastRatio, false, minHeight.has_value(), maxHeight.has_value());
          return std::max(std::min(*heightFromRatio, limits.Maximum), limits.Minimum)
                 - verticalBorderAndPadding;
        };
        if (!percentageBasis && containingBlockHeight && PassesPercentageBasisThrough(box))
        {
          percentageBasis = *containingBlockHeight;
          if (box.IsBodyBox() || box.IsDocumentBox())
          {
            *percentageBasis =
              std::max(0_lu, *percentageBasis - margin.Top - margin.Bottom - verticalBorderAndPadding);
          }
        }

        // A multi-column container lays its flow out in columns: once per column height balancing tries.
        auto inColumnPass = _columns && _columns->Container == &box;
        if (!inColumnPass && IsBlockLayoutMulticol(box))
        {
          auto relayouts = _scrollbarRelayouts.contains(&box) ? _scrollbarRelayouts.at(&box) : 0;
          auto scrollbarsChanged = false;
          auto laidOut = LayoutMulticolBox(box, usedWidth, definiteHeight, maxHeight, edges, layOutAgain,
                                           scrollbarsChanged);
          // Its auto scrollbars changed its room: it's laid out afresh with them.
          if (scrollbarsChanged)
          {
            laidOut = layOutAgain();
            if (!relayouts)
            {
              _scrollbarRelayouts.erase(&box);
            }
          }
          return laidOut;
        }
        // The boxes in its flow are laid out in one column.
        auto flowWidth = inColumnPass ? _columns->ColumnWidth : usedWidth;
        // An operator's text has space on both sides.
        auto mathOperator = mathType == MathLayoutType::Operator
                              ? Maybe<MathOperatorLayout>(MathOperatorOf(box))
                              : Maybe<MathOperatorLayout> {};
        if (mathOperator)
        {
          flowWidth = std::max(0_lu, flowWidth - mathOperator->LeadingSpace - mathOperator->TrailingSpace);
        }

        // The float placement and the inline formatting context read the geometry of the boxes containing
        // what they lay out, from the top left of each in its containing block up.
        auto &geometry = _layoutState->EnsureGeometryForBox(box);
        SetBlockLayoutGeometryEdges(geometry, edges);
        geometry.SetSpaceForScrollbar(LayoutSize(horizontalScrollbars, verticalScrollbars));
        geometry.SetContentBoxWidth(flowWidth);
        geometry.SetContentBoxHeight(definiteHeight.value_or(0_lu));
        geometry.SetTopLeft({contentLeft + margin.Left, top});
        _definiteContentHeights.insert_or_assign(&box, percentageBasis);

        // A block formatting context root contains its floats, and its children's margins don't collapse with
        // its own. Otherwise margins collapse with the children's unless border or padding separates them.
        auto establishesBlockFormattingContext = IsBlockFormattingContextRoot(box);
        UniquePtr<PlacedFloats> ownFloats;
        // A flex container's items hold their own floats.
        if (establishesBlockFormattingContext && !box.IsFlexBox() && !box.IsGridFormattingContext())
        {
          ownFloats = CreateBlockLayoutFloats(box);
        }
        auto &childFloats = ownFloats ? *ownFloats : placedFloats;
        auto topAdjoinsChildren = !establishesBlockFormattingContext && border.Top == 0 && padding.Top == 0;
        auto bottomAdjoinsChildren =
          !establishesBlockFormattingContext && border.Bottom == 0 && padding.Bottom == 0;
        // The column flow its content is in, if it's in one: a multi-column container's own once it's laid
        // out in columns.
        auto *columns = PaginatingColumns(box);
        auto *columnFlow = columns ? &columns->Flow : nullptr;
        auto columnFlowTop = columns ? FlowTopOf(box) : 0_lu;
        auto flow = BlockFlow {};
        flow.TopMargins.Add(margin.Top);
        flow.TopAdjoins = topAdjoinsChildren;
        if (bottomAdjoinsChildren && !definiteHeight)
        {
          flow.BottomAdjoinsFrom = minHeight.value_or(0_lu);
        }
        // `margin-trim: block-start` trims the top margins of the children at the top, and of those in them
        // that collapse with theirs, as the render tree has it.
        flow.TrimsTop = style.MarginTrim().Contains(css::computed::MarginTrimSide::BlockStart)
                        || (topIsTrimmed && topAdjoinsChildren);
        auto bottomMargins = AdjoiningMargins {};
        bottomMargins.Add(margin.Bottom);

        BoxFragment fragment;
        fragment.GeneratingBox = ShareCheckedPtr<const Box>(&box);
        fragment.GeneratedImage = _tree.GeneratedImage(box);
        if (const auto *missingImage = _tree.MissingImage(box))
        {
          fragment.MissingImage = *missingImage;
        }
        auto contentBoxLeft = border.Left + scrollbar.Left + padding.Left;
        // A multi-column container's flow is laid out in its first column, at its inline start.
        auto childContentLeft = contentBoxLeft;
        if (inColumnPass && !style.GetWritingMode().IsLogicalLeftInlineStart())
        {
          childContentLeft += usedWidth - flowWidth;
        }
        auto operatorSpaceLeft = !mathOperator                        ? 0_lu
                                 : style.GetWritingMode().IsBidiLTR() ? mathOperator->LeadingSpace
                                                                      : mathOperator->TrailingSpace;
        childContentLeft += operatorSpaceLeft;
        auto contentTop = border.Top + scrollbar.Top + padding.Top;
        // Where its top border and padding overflow their column, its content starts in the next, which is
        // higher in the flow than they reach.
        auto overflowAbove = columnFlow && !inColumnPass
                               ? columnFlowTop + contentTop - columnFlow->Continue(columnFlowTop + contentTop)
                               : 0_lu;
        // In a column flow its content is laid out where `align-content` has it, once that's known.
        auto alignedContent = _alignedContentOffsets.find(&box);
        auto alignmentOffset = alignedContent == _alignedContentOffsets.end() ? 0_lu : alignedContent->second;
        flow.Height = alignmentOffset - overflowAbove;
        auto contentHeight = flow.Height;
        // A text control's placeholder is laid out over its text, once that is.
        const auto *textControl = box.IsReplacedBox() ? nullptr : TextControlOf(_tree.GeneratingElement(box));
        const auto *placeholderBox =
          textControl ? BoxOfPart(box, textControl->PlaceholderElement()) : nullptr;
        auto placeholderIndex = size_t {0};
        // The baseline of the last line box in normal flow: the last line with content's, or else that of the
        // last in-flow child that has one.
        auto baseline = Maybe<LayoutUnit> {};
        auto firstBaseline = Maybe<LayoutUnit> {};
        auto lastBaseline = Maybe<LayoutUnit> {};
        auto flexItemsBottom = Maybe<LayoutUnit> {};
        if (skipsContent)
        {
        }
        else if (box.IsFlexBox())
        {
          // With size containment, its items are laid out in its contained height, which the render tree
          // gives it before it aligns them.
          auto flexHeight = definiteHeight;
          if (!flexHeight && SizeContainment(box).first)
          {
            flexHeight = std::max(
              0_lu, BlockLayoutClamp(ExplicitIntrinsicInnerSize(box, false).value_or(0_lu) - legendSpace,
                                     minHeight, maxHeight));
          }
          // A slider's container has room for its ticks, whatever it holds.
          auto ticksHeight = flexHeight ? null : SliderContainerTicksHeight(box);
          if (ticksHeight)
          {
            flexHeight = BlockLayoutClamp(*ticksHeight, minHeight, maxHeight);
          }
          // Its ratio gives its items a definite height, unless what they come to in that makes it taller.
          auto layOutItemsIn = [&](Maybe<LayoutUnit> height, BoxFragment &itemsFragment)
          {
            return LayoutFlexItems(box, usedWidth, height, minHeight, maxHeight,
                                   LayoutPoint(childContentLeft, contentTop), childFloats, itemsFragment);
          };
          if (heightFromRatio)
          {
            auto setHeight = [&](LayoutUnit height)
            {
              flexHeight = std::max(0_lu, height);
              geometry.SetContentBoxHeight(*flexHeight);
              _definiteContentHeights.insert_or_assign(&box, flexHeight);
            };
            setHeight(heightByRatio(0_lu));
            if (growsPastRatio)
            {
              BoxFragment trial;
              setHeight(heightByRatio(layOutItemsIn(flexHeight, trial).Height));
            }
            definiteHeight = flexHeight;
            heightFromRatio = null;
          }
          auto flex = layOutItemsIn(flexHeight, fragment);
          contentHeight = ticksHeight ? *flexHeight : flex.Height;
          MoveSliderThumb(box, fragment);
          baseline = lastBaseline = flex.LastBaseline;
          firstBaseline = flex.FirstBaseline;
          flexItemsBottom = flex.ItemsBottom;
        }
        else if (box.IsGridFormattingContext())
        {
          // Its height from its ratio is at least as high as its rows stretch, the content making it taller.
          auto gridMinHeight = minHeight;
          if (!definiteHeight && heightFromRatio)
          {
            gridMinHeight =
              std::max(minHeight.value_or(0_lu), std::max(0_lu, *heightFromRatio - verticalBorderAndPadding));
          }
          auto grid = LayoutGridItems(box, usedWidth, definiteHeight, gridMinHeight, maxHeight,
                                      LayoutPoint(childContentLeft, contentTop), childFloats, fragment);
          contentHeight = grid.Height;
          baseline = lastBaseline = grid.LastBaseline;
          firstBaseline = grid.FirstBaseline;
          flexItemsBottom = grid.ItemsBottom;
        }
        else if (LaysOutMathContent(mathType))
        {
          auto math =
            LayoutMathChildren(box, usedWidth, fitsMath, minWidth, maxWidth, percentageBasis, definiteHeight,
                               LayoutPoint(childContentLeft, contentTop), childFloats, fragment);
          usedWidth = math.Width;
          contentHeight = math.Height;
          flow.IsAtTop = false;
          baseline = firstBaseline = lastBaseline = math.Baseline;
        }
        else if (HasInlineContent(box))
        {
          flow.Height -= alignmentOffset;
          auto textBoxTrim = EnterTextBoxTrim(box, edges.Border.Top + edges.Padding.Top);
          auto lineClamp = EnterLineClamp(box);
          auto inlineContent = LayoutInlineContent(
            box, flowWidth, percentageBasis, LayoutPoint(childContentLeft, contentTop + alignmentOffset),
            childFloats, flow, fragment);
          flow.Height += alignmentOffset;
          LeaveLineClamp(lineClamp, inlineContent.LineCount);
          LeaveTextBoxTrim(textBoxTrim, fragment);
          contentHeight = flow.Height;
          baseline = lastBaseline = inlineContent.Baseline;
          firstBaseline = inlineContent.FirstBaseline;
        }
        else
        {
          auto textBoxTrim = EnterTextBoxTrim(box, edges.Border.Top + edges.Padding.Top);
          auto lineClamp = EnterLineClamp(box);
          for (auto *child = box.FirstChild(); child; child = child->NextSibling())
          {
            const auto &childBox = Downcast<ElementBox>(*child);
            if (_textBoxTrim && EndsFormattedLines(childBox) && !SpannedMulticol(childBox))
            {
              _textBoxTrim->TrimsFirstFormattedLine = false;
            }
            if (&childBox == placeholderBox)
            {
              placeholderIndex = fragment.Children.size();
              continue;
            }
            if (childBox.IsRenderedLegend())
            {
              legend->Index = fragment.Children.size();
              continue;
            }
            if (childBox.IsOutOfFlowPositioned())
            {
              // An absolutely positioned box's static position is where its top margin edge would be in flow,
              // after the content so far and the margins below it (its own don't collapse with them). It's
              // placed once its containing block is laid out.
              BoxFragment placeholder;
              placeholder.GeneratingBox = ShareCheckedPtr<const Box>(&childBox);
              // It spans the content box, as a block would in flow, for its static position's line-right end.
              placeholder.BorderBoxRect =
                LayoutRect(childContentLeft, contentTop + flow.NextTop(), flowWidth, 0_lu);
              if (css::computed::IsInlineType(childBox.Style().OriginalDisplay()))
              {
                placeholder.BorderBoxRect =
                  EmptyLineContentRect(box, childBox, placeholder.BorderBoxRect, childFloats);
              }
              fragment.Children.push_back(krys::move(placeholder));
              continue;
            }
            if (columns && childBox.Style().ColumnSpan() == css::computed::ColumnSpan::All
                && SpannedMulticol(childBox) == columns->Container)
            {
              // The spanner is laid out with the column sets.
              PassColumnSpanner(childBox, box, contentTop, childFloats, *columns, flow);
              continue;
            }
            if (childBox.IsFloatingPositioned())
            {
              // A float's static position is where the content so far ends.
              auto staticTop = contentTop + flow.NextTop();
              if (columnFlow && !flow.CollapsesWithTop())
              {
                staticTop =
                  columnFlow->EndOfMargin(columnFlowTop + contentTop + flow.Height, columnFlowTop + staticTop)
                  - columnFlowTop;
              }
              PlaceFloat(childBox, box, flowWidth, percentageBasis, childContentLeft, staticTop, childFloats,
                         fragment);
              if (columnFlow && columnFlow->IsRestarting())
              {
                break;
              }
              continue;
            }

            auto laidOut = LayoutBlockInFlow(childBox, box, flowWidth, percentageBasis,
                                             LayoutPoint(childContentLeft, contentTop), childFloats, flow);
            auto rect = laidOut.Fragment.BorderBoxRect;
            auto finalTop = rect.Y();
            _layoutState->EnsureGeometryForBox(childBox).SetTopLeft(rect.Location());
            // Relative positioning moves the box where it's painted, and not the boxes around it.
            auto relativeOffset = RelativePositionOffset(childBox, flowWidth, definiteHeight);
            laidOut.Fragment.BorderBoxRect.Move(relativeOffset);
            auto childBaselines = ColumnPlacements::Baselines {};
            // A child that holds lines but has none with content gives no baseline; otherwise a block scroll
            // container has its bottom margin edge as its baseline.
            // @see https://drafts.csswg.org/css-align-3/#baseline-export
            if (!HoldsLines(childBox) || laidOut.Baseline)
            {
              const auto *childControl = TextControlOf(_tree.GeneratingElement(childBox));
              if (childControl && !IsSingleLineTextControl(*childControl))
              {
                // A `textarea` gives no baseline.
              }
              else if (!childControl && !childBox.IsFieldset() && childBox.IsScrollContainer()
                       && !childBox.IsFlexBox() && !childBox.IsGridFormattingContext())
              {
                childBaselines.Inline = finalTop + rect.Height() + laidOut.Margin.Bottom;
              }
              else if (laidOut.Baseline)
              {
                childBaselines.Inline =
                  LayoutUnit(InlineFormattingUtils::SnapToInt((finalTop + *laidOut.Baseline).ToFloat(), box,
                                                              InlineFormattingUtils::SnapDirection::Floor));
              }
            }
            if (laidOut.FirstBaseline)
            {
              childBaselines.First = LayoutUnit(finalTop.ToInt()) + *laidOut.FirstBaseline;
            }
            if (laidOut.LastBaseline)
            {
              childBaselines.Last = LayoutUnit(finalTop.ToInt()) + *laidOut.LastBaseline;
            }
            baseline = childBaselines.Inline ? childBaselines.Inline : baseline;
            firstBaseline = firstBaseline ? firstBaseline : childBaselines.First;
            lastBaseline = childBaselines.Last ? childBaselines.Last : lastBaseline;
            if (columns)
            {
              columns->Placements.Blocks[&childBox].RelativeOffset = relativeOffset;
              PlaceBaselinesInColumns(childBox, childBaselines, columnFlowTop);
            }
            fragment.Children.push_back(krys::move(laidOut.Fragment));
            // Once the column flow restarts from before something, what's after that doesn't count.
            if (columnFlow && columnFlow->IsRestarting())
            {
              break;
            }
          }
          LeaveLineClamp(lineClamp, 0);
          LeaveTextBoxTrim(textBoxTrim, fragment);
          contentHeight = flow.Height;
        }

        // What can be edited is at least a line high, for its caret.
        if (!skipsContent && HasLineIfEmpty(box))
        {
          auto lineHeight = LayoutUnit::FromFloatCeil(box.FirstLineStyle().ComputedLineHeight());
          if (box.IsFlexBox() || box.IsGridFormattingContext())
          {
            contentHeight = std::max(contentHeight, lineHeight);
          }
          else if (flow.IsAtTop && HoldsLines(box))
          {
            auto lineTop = contentTop;
            if (columnFlow)
            {
              lineTop = columnFlow->Place(columnFlowTop + contentTop, lineHeight, BreakAppeal::LastResort)
                        - columnFlowTop;
            }
            flow.Height = contentHeight = lineTop - contentTop + lineHeight;
            flow.IsAtTop = false;
            baseline = firstBaseline = lastBaseline = EmptyLineBaseline(box, lineTop);
          }
        }

        // `margin-trim: block-end` trims the margins at the end of its content.
        if (style.MarginTrim().Contains(css::computed::MarginTrimSide::BlockEnd) && !box.IsFlexBox()
            && !box.IsGridFormattingContext())
        {
          flow.PendingMargins = {};
          if (!columnFlow)
          {
            MoveToTrimmedEnd(fragment, contentTop + contentHeight);
          }
        }
        // Margins of children that collapse through join the top margin if nothing comes after them, and the
        // last margins may join the bottom margin, or else end the content.
        if (flow.CollapsesWithTop())
        {
          flow.TopMargins.Add(flow.PendingMargins);
          flow.PendingMargins = {};
        }
        if (!bottomAdjoinsChildren)
        {
          auto marginTop = contentTop + contentHeight;
          auto bottom = marginTop + flow.PendingMargins.Collapsed();
          if (columnFlow)
          {
            bottom =
              columnFlow->EndOfMargin(columnFlowTop + marginTop, columnFlowTop + bottom) - columnFlowTop;
          }
          contentHeight = std::max(-overflowAbove, bottom - contentTop);
          flow.PendingMargins = {};
        }
        auto contentBottom = contentTop + contentHeight;
        // A block formatting context root's auto height reaches the bottom of its floats.
        // @see https://www.w3.org/TR/CSS2/visudet.html#root-height
        if (ownFloats)
        {
          if (auto lowest = ownFloats->LowestPositionOnBlockAxis())
          {
            contentHeight = std::max(contentHeight, *lowest - contentTop);
          }
        }

        if (mathOperator && !skipsContent && (mathOperator->Glyphs || mathOperator->IsInvisible))
        {
          auto drawing = MathDrawing {.HidesContent = true};
          drawing.HidesContent = true;
          if (const auto &glyphs = mathOperator->Glyphs)
          {
            // Its own glyphs, rather than its text, are its content.
            if (fitsMath)
            {
              usedWidth =
                BlockLayoutClamp(mathOperator->LeadingSpace + glyphs->Width() + mathOperator->TrailingSpace,
                                 minWidth, maxWidth);
            }
            contentHeight = glyphs->Ascent() + glyphs->Descent();
            baseline = firstBaseline = lastBaseline = contentTop + mathOperator->Baseline;
            drawing.Operator = *glyphs;
            drawing.OperatorOffset = LayoutPoint(contentBoxLeft + operatorSpaceLeft, contentTop);
          }
          fragment.Math = CreateRefPtr<const MathFragment>(krys::move(drawing));
        }

        // A multi-column container is as high as its columns, whatever its flow's height, once that's been
        // laid out in columns that are high enough.
        if (inColumnPass)
        {
          auto columnSets = columnFlow->IsRestarting()
                              ? Maybe<ColumnSetsLayout> {}
                              : LayoutColumnSets(box, usedWidth, percentageBasis, contentBoxLeft, contentTop,
                                                 contentHeight, fragment);
          if (!columnSets)
          {
            return {};
          }
          contentHeight = columnSets->Height;
          baseline = columnSets->Baselines.Inline;
          firstBaseline = columnSets->Baselines.First;
          lastBaseline = columnSets->Baselines.Last;
          if (legend)
          {
            legend->Index = 0;
          }
        }
        else if (columnFlow)
        {
          // What overflows its column counts all of its height, though the flow goes on in the next column.
          contentHeight += columnFlow->OverflowSince(columnFlowPosition) + overflowAbove;
        }

        const auto *listBox = ListBoxOf(_tree.GeneratingElement(box));
        if (listBox)
        {
          contentHeight = ListBoxVisibleHeight(*listBox, style);
        }

        // Its content's height for scrolling, if that's not what its height comes from.
        auto scrolledContentHeight = Maybe<LayoutUnit> {};
        // With size containment, its content's height is its explicit intrinsic height, or none, whatever
        // it holds (a grid sizing its tracks for it). A menu without one stays a line high, and a list box or
        // text control as many as it shows.
        auto explicitHeight = Maybe<LayoutUnit> {};
        if (auto [sizeContained, inlineSizeContained] = SizeContainment(box);
            sizeContained && !box.IsGridFormattingContext() && !box.IsReplacedBox() && !box.IsTableBox())
        {
          scrolledContentHeight = contentHeight;
          explicitHeight = ExplicitIntrinsicInnerSize(box, false);
          contentHeight = explicitHeight.value_or(
                            listBox || MenuListOf(_tree.GeneratingElement(box)) ? contentHeight : 0_lu)
                          - legendSpace;
        }

        auto placeholder = Maybe<LaidOutBlockBox> {};
        if (textControl)
        {
          const auto *innerText = BoxOfPart(box, textControl->InnerTextElement().get());
          if (placeholderBox)
          {
            // As wide as the text it stands in for.
            auto placeholderWidth = usedWidth;
            if (auto text = innerText ? FragmentUnder(fragment, *innerText) : null;
                text && IsSingleLineTextControl(*textControl))
            {
              placeholderWidth = text->Fragment->BorderBoxRect.Width();
            }
            auto placeholderEdges = ResolveBlockLayoutBoxEdges(*placeholderBox, placeholderWidth);
            placeholder = LayoutBlockBox(
              *placeholderBox, placeholderWidth, percentageBasis, childContentLeft, contentTop, childFloats,
              null, std::max(0_lu, placeholderWidth - placeholderEdges.HorizontalBorderAndPadding()));
          }
          if (style.FieldSizing() == css::computed::FieldSizing::Content)
          {
            if (placeholder)
            {
              contentHeight = std::max(contentHeight, placeholder->Fragment.BorderBoxRect.Height());
            }
          }
          else if (innerText && !explicitHeight)
          {
            // As high as its lines, with room for a horizontal scrollbar only if it always has one.
            auto innerEdges = ResolveBlockLayoutBoxEdges(*innerText, usedWidth);
            scrolledContentHeight = scrolledContentHeight.value_or(contentHeight);
            contentHeight = LayoutUnit::FromFloatCeil(innerText->FirstLineStyle().ComputedLineHeight())
                              * TextControlLineCount(*textControl)
                            + innerEdges.VerticalBorderAndPadding() + innerEdges.Margin.Top
                            + innerEdges.Margin.Bottom;
            if (AutoScrollbars(box).Horizontal && style.GetWritingMode().IsHorizontal())
            {
              contentHeight = std::max(0_lu, contentHeight - verticalScrollbars);
            }
          }
        }

        // Its content reaches its padding below it, for scrolling: the client box's bottom edge, with an
        // auto height; a flex container's, below its items' margin boxes, as the render tree has it.
        auto clientBottom = flexItemsBottom
                              ? *flexItemsBottom + padding.Bottom
                              : contentTop + scrolledContentHeight.value_or(contentHeight) + padding.Bottom;
        // A table cell given its row's height for its children's percentages is still as high as its
        // content, which its row aligns in it.
        auto height = definiteHeight && !box.IsTableCell() ? *definiteHeight : contentHeight;
        if (columns && definiteHeight && box.IsTableCell())
        {
          // In a column flow it takes up its row's height there, so that it breaks where its row does; and no
          // more than that for what's as high as it says.
          height = HoldsHeightsOfContainingBlock(box) ? *definiteHeight : std::max(height, *definiteHeight);
        }
        if (isLimitedByContent)
        {
          limitByContent(contentHeight);
        }
        if (!definiteHeight || box.IsTableCell() || isLimitedByContent)
        {
          height = BlockLayoutClamp(height, minHeight, maxHeight);
        }
        if (heightFromRatio)
        {
          height = heightByRatio(contentHeight);
        }
        if (height < 0)
        {
          // Scrollbars that don't fit in it take what room there is, and a rendered legend overflows it.
          verticalBorderAndPadding += height;
          geometry.SetBorder({{border.Left, border.Right},
                              {border.Top + std::min(0_lu, verticalScrollbars + height), border.Bottom}});
          verticalScrollbars = std::max(0_lu, verticalScrollbars + height);
          height = 0_lu;
        }
        if (ThemedProgressBarOf(_tree.GeneratingElement(box), style))
        {
          // As high as the bar the theme draws, whatever its style says.
          LayoutUnit barHeight(RenderTheme::Singleton().ProgressBarRectForBounds({}).Height());
          verticalScrollbars =
            std::clamp(barHeight - (verticalBorderAndPadding - verticalScrollbars), 0_lu, verticalScrollbars);
          verticalBorderAndPadding = std::min(verticalBorderAndPadding, barHeight);
          contentHeight = height = barHeight - verticalBorderAndPadding;
        }
        // The last children's bottom margins collapse with its own if its height is its content's: it's auto,
        // or acts as that, and no limit changes it. Otherwise they go, as in Chrome.
        // @see https://www.w3.org/TR/CSS2/box.html#collapsing-margins
        // @see https://drafts.csswg.org/css-sizing-4/#aspect-ratio-margin-collapse
        if (!definiteHeight && !heightFromRatio && height == contentHeight)
        {
          bottomMargins.Add(flow.PendingMargins);
          if (bottomAdjoinsChildren)
          {
            _endsWithChildrensMargins.insert(&box);
          }
        }
        else
        {
          _endsWithChildrensMargins.erase(&box);
        }
        // In quirks mode, the root and the body fill the viewport, less their margins, and the body's less
        // the root's margins, borders and padding.
        if (StretchesToViewport(box))
        {
          auto stretched = _viewportHeight - flow.TopMargins.Collapsed() - bottomMargins.Collapsed();
          if (box.IsBodyBox())
          {
            auto rootEdges = ResolveBlockLayoutBoxEdges(box.Parent(), _viewportWidth);
            stretched -= rootEdges.Margin.Top + rootEdges.Margin.Bottom + rootEdges.Border.Top
                         + rootEdges.Border.Bottom + rootEdges.Padding.Top + rootEdges.Padding.Bottom;
          }
          height = std::max(height, stretched - verticalBorderAndPadding);
        }
        if (columnFlow && !inColumnPass && !measuresContentHeight && !columnFlow->IsRestarting()
            && !_alignedContentOffsets.contains(&box))
        {
          // Content that isn't broken is aligned in the column that it starts in.
          auto contentStart = columnFlowTop + contentTop;
          auto room = std::min(height, columnFlow->EndOfColumnAt(contentStart) - contentStart);
          if (auto offset = BlockContentAlignmentOffset(box, room - contentHeight);
              offset != 0 && contentStart + contentHeight <= columnFlow->EndOfColumnAt(contentStart)
              && columnFlow->EndOfColumnAt(contentStart + offset) == columnFlow->EndOfColumnAt(contentStart)
              && columnFlow->LowestBottom() <= columnFlow->EndOfColumnAt(contentStart))
          {
            _alignedContentOffsets.insert_or_assign(&box, offset);
            auto aligned = layOutAgain();
            _alignedContentOffsets.erase(&box);
            return aligned;
          }
        }
        if (columnFlow && !inColumnPass)
        {
          // What's below its content comes to the flow after that: the rest of its height, where that can
          // break, and its bottom border and padding, which don't come apart from what's right above them.
          auto endOfContent = columnFlowTop + contentBottom;
          // A flex container's or grid's rows can reach further than its content does.
          if (auto rows = _endsOfRows.find(&box);
              rows != _endsOfRows.end() && (columnFlow->CloneCount() || box.IsGridFormattingContext()))
          {
            endOfContent = std::max(endOfContent, columnFlowTop + rows->second);
          }
          auto spaceBelow = border.Bottom + padding.Bottom;
          auto contentStart = columnFlowTop + contentTop - overflowAbove;
          // The height its content takes has what's cloned at the ends of columns in it; its own hasn't.
          auto clonedEnd =
            ClonesDecorations(box) && definiteHeight ? columnFlow->EndOfLastClone() : Maybe<LayoutUnit> {};
          auto unbrokenEnd = clonedEnd                 ? *clonedEnd
                             : height == contentHeight ? contentStart + height
                                                       : columnFlow->EndOfHeight(contentStart, height);
          auto end = columnFlow->OffsetLessOverflowSince(columnFlowPosition, unbrokenEnd);
          auto endWithSpaceBelow =
            columnFlow->OffsetLessOverflowSince(columnFlowPosition, unbrokenEnd + spaceBelow);
          auto overflowBelow = columnFlow->OverflowBelow(columnFlowPosition, unbrokenEnd);
          auto &placement = columns->Placements.Blocks[&box];
          placement.Overflow = unbrokenEnd - end + overflowAbove;
          if (!definiteHeight)
          {
            placement.Overflow -= columnFlow->RoomAfterOverflow(end);
          }
          placement.EndBeforeSpanner = null;
          auto hasGap = end > endOfContent;
          auto bottom = end;
          if (hasGap)
          {
            bottom =
              columnFlow->Fill(endOfContent, endOfContent + columnFlow->HeightBetween(endOfContent, end),
                               endOfContent == columnFlowTop + contentTop, spaceBelow);
          }
          else if (end < endOfContent)
          {
            bottom = columnFlow->ReturnTo(end);
          }
          // The last time, its decorations are just its own.
          if (ClonesDecorations(box) && columnFlow->CloneCount())
          {
            columnFlow->EndClones(columnFlow->CloneCount() - 1);
          }
          if (bottom > end && !hasGap)
          {
            // It ends before a spanner that its content reaches, and nothing of it but that comes after it.
            placement.EndBeforeSpanner = end + spaceBelow;
            bottom -= spaceBelow;
          }
          else if (spaceBelow > 0 && spaceBelow <= overflowBelow && endWithSpaceBelow < end + spaceBelow)
          {
            // They're beside what overflows its column, which they overflow no further.
            placement.Overflow += end + spaceBelow - endWithSpaceBelow;
            bottom = endWithSpaceBelow - spaceBelow;
          }
          else if (spaceBelow > 0 && ClonesDecorations(box)
                   && columnFlow->OverflowWithClonedSpace(bottom, spaceBelow))
          {
            // They'd be in its last column wherever that ends, so they're below what overflows it there.
            placement.Overflow += spaceBelow;
            bottom -= spaceBelow;
          }
          else if (spaceBelow > 0)
          {
            bottom =
              columnFlow->Place(bottom, spaceBelow, hasGap ? BreakAppeal::Allowed : BreakAppeal::LastResort);
          }
          if (BlockLayoutBlockOverflow(style) != css::computed::Overflow::Visible)
          {
            columnFlow->ClipSince(columnFlowPosition, bottom + spaceBelow);
          }
          height = bottom - columnFlowTop - contentTop;
        }
        if (textControl)
        {
          auto contentBox = LayoutRect(childContentLeft, contentTop, usedWidth, height);
          if (IsSingleLineTextControl(*textControl))
          {
            PlaceTextFieldContent(box, Downcast<HTMLInputElement>(*textControl), contentBox,
                                  height + verticalBorderAndPadding, percentageBasis, childFloats, fragment,
                                  baseline, firstBaseline, lastBaseline);
          }
          if (placeholder)
          {
            PlacePlaceholder(box, *textControl, contentBox, *placeholder, fragment);
            fragment.Children.insert(fragment.Children.begin() + static_cast<ptrdiff_t>(placeholderIndex),
                                     krys::move(placeholder->Fragment));
          }
        }
        if (auto offset = BlockContentAlignmentOffset(box, height - contentHeight);
            offset && !measuresContentHeight
            && (inColumnPass ? !IsBrokenByOuterColumns(box, height + verticalBorderAndPadding) : !columnFlow))
        {
          MoveTableCellContent(fragment, offset);
          for (auto *own : {&baseline, &firstBaseline, &lastBaseline})
          {
            if (*own)
            {
              **own += offset;
            }
          }
          clientBottom += offset;
          _alignmentStartOverflows.insert_or_assign(&box, LayoutSize(0_lu, std::max(0_lu, -offset)));
        }
        geometry.SetSpaceForScrollbar(LayoutSize(horizontalScrollbars, verticalScrollbars));
        geometry.SetContentBoxWidth(usedWidth);
        geometry.SetContentBoxHeight(std::max(height, 0_lu));
        fragment.BorderBoxRect =
          LayoutRect(contentLeft + margin.Left, top, usedWidth + horizontalBorderAndPadding,
                     height + verticalBorderAndPadding);
        fragment.ContentBoxRect = LayoutRect(contentBoxLeft, contentTop, usedWidth, height);
        if (legend)
        {
          PlaceRenderedLegend(krys::move(*legend), definiteHeight, fragment);
        }
        // The absolutely positioned boxes it contains are placed in its padding box, now that it's sized.
        if (box.IsContainingBlockForOutOfFlowPosition())
        {
          PlaceOutOfFlowBoxes(box, fragment,
                              LayoutRect(border.Left + scrollbar.Left, border.Top + scrollbar.Top,
                                         usedWidth + padding.Left + padding.Right,
                                         height + padding.Top + padding.Bottom));
        }
        // A text field, list box, menu or `input` button clips what's in it as a control, so nothing around
        // it scrolls to that.
        auto isMenuOrInputButton =
          box.IsImplicitFlexBox()
          && !Is<HTMLButtonElement>(Downcast<HTMLElement>(*_tree.GeneratingElement(box)));
        fragment.ScrollableOverflow =
          listBox
              || ((isMenuOrInputButton || (textControl && IsSingleLineTextControl(*textControl)))
                  && !box.ClipsOverflow())
            ? LayoutRect(LayoutPoint {}, fragment.BorderBoxRect.Size())
            : ScrollableOverflowRect(box, fragment, edges, clientBottom);
        fragment.ScrollbarSpace = {scrollbar.Top, scrollbar.Right, scrollbar.Bottom, scrollbar.Left};
        fragment.HasVerticalScrollbar = listBox;
        if (box.IsScrollContainer() && !measuresContentHeight)
        {
          // An auto scrollbar shows if the content overflows: laid out again if that changes its room, once.
          auto overflows = ContentOverflows(box, fragment, edges);
          auto shown = BlockLayoutScrollbarAxes {
            style.OverflowY() == css::computed::Overflow::Scroll
              || (style.OverflowY() == css::computed::Overflow::Auto && overflows.Vertical),
            style.OverflowX() == css::computed::Overflow::Scroll
              || (style.OverflowX() == css::computed::Overflow::Auto && overflows.Horizontal)};
          auto autoShown =
            BlockLayoutScrollbarAxes {shown.Vertical && style.OverflowY() == css::computed::Overflow::Auto,
                                      shown.Horizontal && style.OverflowX() == css::computed::Overflow::Auto};
          if (AutoScrollbars(box) != autoShown)
          {
            _autoScrollbars.insert_or_assign(&box, autoShown);
            // Up to three times, as a scrollbar's room can make the content overflow the other way.
            auto relayouts = _scrollbarRelayouts.contains(&box) ? _scrollbarRelayouts.at(&box) : 0;
            if (relayouts < 3)
            {
              _scrollbarRelayouts.insert_or_assign(&box, relayouts + 1);
              // A multi-column container's columns are laid out afresh.
              if (inColumnPass)
              {
                columns->ScrollbarsChanged = true;
                return LaidOutBlockBox {krys::move(fragment)};
              }
              auto relaidOut = layOutAgain();
              if (!relayouts)
              {
                _scrollbarRelayouts.erase(&box);
              }
              return relaidOut;
            }
          }
          fragment.HasVerticalScrollbar = shown.Vertical;
          fragment.HasHorizontalScrollbar = shown.Horizontal;
        }
        // Trimming the end of its last formatted line, in a block inside it, takes laying it out again once
        // that's found, as the render tree does, its floats placed afresh (and all of it, where the render
        // tree lays out only the way to that block).
        if (auto trim = style.TextBoxTrim();
            (trim == css::computed::TextBoxTrim::TrimEnd || trim == css::computed::TextBoxTrim::TrimBoth)
            && !_textBoxTrimEndRoots.contains(&box) && !EndsWithAnySpanner(box))
        {
          const auto *lastRoot = LastFormattedLineRoot(fragment);
          if (lastRoot && lastRoot->GeneratingBox.get() != &box
              && lastRoot->BorderBoxRect.Height() == lastRoot->ContentBoxRect.MaxY())
          {
            const auto *rootBox = lastRoot->GeneratingBox.get();
            auto floats = List<const Box *> {};
            for (auto index = placedFloatCount; index < placedFloats.GetList().size(); ++index)
            {
              floats.push_back(placedFloats.GetList()[index].LayoutBox());
            }
            for (const auto *floatBox : floats)
            {
              (void)placedFloats.Remove(*floatBox);
            }
            _textBoxTrimEndRoots.insert_or_assign(&box, rootBox);
            auto relaidOut = layOutAgain();
            _textBoxTrimEndRoots.erase(&box);
            return relaidOut;
          }
        }
        if (IsTextControlInnerText(box))
        {
          _innerTextBaselines.insert_or_assign(&box, baseline);
        }
        // With layout containment, it has no baselines to align with.
        // @see https://drafts.csswg.org/css-contain-2/#containment-layout
        if (box.IsLayoutContainmentBox())
        {
          baseline = firstBaseline = lastBaseline = null;
        }
        // They're from its top in the flow it's in, which is its bottom if their lines stack opposite ways.
        if (auto writingMode = style.GetWritingMode(), flowWritingMode = BlockLayoutFlowWritingMode(box);
            writingMode.IsHorizontal() == flowWritingMode.IsHorizontal()
            && writingMode.IsBlockFlipped() != flowWritingMode.IsBlockFlipped())
        {
          for (auto *own : {&baseline, &firstBaseline, &lastBaseline})
          {
            if (*own)
            {
              *own = fragment.BorderBoxRect.Height() - **own;
            }
          }
        }
        auto collapsesThrough = flow.CollapsesWithTop() && verticalBorderAndPadding == 0 && height == 0;
        return LaidOutBlockBox {krys::move(fragment),      margin,
                                flow.TopMargins,           bottomMargins,
                                collapsesThrough,          krys::move(baseline),
                                krys::move(firstBaseline), contentHeight,
                                krys::move(lastBaseline)};
      }

      /// @brief Lays out @p child, an in-flow block-level box in @p container's content, which is @p width
      /// wide and starts at @p contentTopLeft in its border box, the percentages of heights in it being of
      /// @p height, and moves @p flow past it. Its fragment is placed in @p container's border box, relative
      /// positioning aside.
      /// @see https://www.w3.org/TR/CSS2/visuren.html#block-formatting
      KRYS_NODISCARD LaidOutBlockBox LayoutBlockInFlow(const ElementBox &child, const ElementBox &container,
                                                       LayoutUnit width, Maybe<LayoutUnit> height,
                                                       LayoutPoint contentTopLeft, PlacedFloats &floats,
                                                       BlockFlow &flow) noexcept
      {
        auto *columns = PaginatingColumns(container);
        auto *columnFlow = columns ? &columns->Flow : nullptr;
        auto columnFlowTop = columns ? FlowTopOf(container) : 0_lu;
        if (columnFlow && flow.HasContentBefore
            && std::max(flow.BreakAfter, BreakBefore(child)) == ColumnBreak::Force)
        {
          // The margins above a forced break go, and those below it stay.
          // @see https://drafts.csswg.org/css-break-3/#break-margins
          auto bottom = columnFlowTop + contentTopLeft.Y() + flow.Height;
          if (!flow.BottomAdjoins() && !flow.CollapsesWithTop())
          {
            // Balancing makes room for them if they can't be the container's own too, as Chrome's does.
            bottom = columnFlow->EndOfMargin(bottom, bottom + flow.PendingMargins.Collapsed());
          }
          if (auto next = columnFlow->ForceBreak(bottom))
          {
            flow.MoveTo(*next - columnFlowTop - contentTopLeft.Y());
          }
        }
        auto trimsTop = flow.IsAtTop && flow.TrimsTop;
        if (trimsTop)
        {
          _trimmedTopMargins.insert(&child);
        }
        else
        {
          _trimmedTopMargins.erase(&child);
        }

        // Where its border box goes: at the top of the content box if its margins collapse with the
        // container's top margin, and otherwise after the content so far and the margins between. Clearance
        // moves it below the floats it clears, and its margins no longer collapse with those above.
        auto collapsesWithTop = flow.CollapsesWithTop();
        auto contentBottom = contentTopLeft.Y() + flow.Height;
        auto topBelow = [&](const AdjoiningMargins &margins)
        {
          return collapsesWithTop ? contentTopLeft.Y() : contentBottom + margins.Collapsed();
        };
        auto estimatedMargins = flow.PendingMargins;
        estimatedMargins.Add(trimsTop ? 0_lu : ResolveBlockLayoutBoxEdges(child, width).Margin.Top);
        auto estimatedTop = topBelow(estimatedMargins);
        auto hasClearance = false;
        if (auto cleared = ClearedFloats(child); cleared && !floats.IsEmpty())
        {
          if (auto lowest = floats.LowestPositionOnBlockAxis(*cleared))
          {
            auto floatBottom = *lowest - OffsetInBlockFormattingContext(container, floats).Y();
            if (floatBottom > estimatedTop)
            {
              hasClearance = true;
              estimatedTop = floatBottom;
            }
          }
        }

        // A float avoider's border box mustn't overlap the floats beside it: it's laid out as wide as the
        // line at its top allows, and then placed beside the floats over its height, or below them where it
        // doesn't fit.
        // @see https://www.w3.org/TR/CSS2/visuren.html#bfc-next-to-float
        auto avoidsFloats = AvoidsFloats(child) && !floats.IsEmpty();
        auto besideFloats = Maybe<FloatAvoidance> {};
        if (avoidsFloats)
        {
          besideFloats =
            AvoidFloats(container, child, null, width, contentTopLeft.X(), estimatedTop, 0_lu, floats);
        }
        auto widthBesideFloats = besideFloats ? besideFloats->BorderBoxWidth : null;
        // Laying it out again undoes what laying it out did.
        auto undo =
          [&, floatsBefore = floats.GetList().size(), lineClamp = _lineClamp, textBoxTrim = _textBoxTrim]
        {
          RemoveFloatsAfter(floats, floatsBefore);
          _lineClamp = lineClamp;
          _textBoxTrim = textBoxTrim;
        };
        auto position = columnFlow ? columnFlow->CurrentPosition() : ColumnFlow::Position {};
        auto breaks = columnFlow ? columnFlow->Breaks() : List<ColumnFlow::Break> {};
        auto isLaidOut = false;
        // Lays it out at @p childTop, or in a column flow, where that puts it from there on, which is where
        // its fragment is.
        auto layOutAt = [&](LayoutUnit childTop, Maybe<LayoutUnit> borderBoxWidth = null,
                            bool isBelowFloats = false, const List<ColumnFlow::Skip> &skips = {})
        {
          if (std::exchange(isLaidOut, true))
          {
            undo();
            if (columnFlow)
            {
              columnFlow->GoBackTo(position);
              columnFlow->RestoreBreaks(breaks);
            }
          }
          auto layOut = [&](LayoutUnit boxTop)
          {
            auto laidOutThere =
              LayoutBlockBox(child, width, height, contentTopLeft.X(), boxTop, floats, borderBoxWidth);
            AddBlockStep(child, laidOutThere);
            return laidOutThere;
          };
          if (!columnFlow)
          {
            return layOut(childTop);
          }
          if (hasClearance && childTop > contentBottom)
          {
            // Clearance takes up the flow, across breaks too.
            childTop =
              columnFlow->Fill(columnFlowTop + contentBottom, columnFlowTop + childTop, true) - columnFlowTop;
          }
          // Columns can break between it and what comes before, if that doesn't avoid it, or above it where
          // clearance leaves a gap.
          // @see https://drafts.csswg.org/css-break-3/#possible-breaks
          auto appeal = !flow.HasContentBefore
                          ? hasClearance || isBelowFloats ? BreakAppeal::Allowed : BreakAppeal::LastResort
                        : std::max(flow.BreakAfter, BreakBefore(child)) == ColumnBreak::Avoid
                          ? BreakAppeal::Avoided
                          : BreakAppeal::Allowed;
          return LayoutInColumns(*columnFlow, child, width, columnFlowTop, childTop, appeal, layOut, undo,
                                 0_lu, skips);
        };
        // In a column flow, the margins above it end with their column.
        auto endOfMargin = [&](LayoutUnit childTop)
        {
          return columnFlow && !hasClearance && !collapsesWithTop
                   ? columnFlow->EndOfMargin(columnFlowTop + contentBottom, columnFlowTop + childTop)
                       - columnFlowTop
                   : childTop;
        };
        auto laidOut = layOutAt(endOfMargin(estimatedTop), widthBesideFloats);
        auto marginsAbove = flow.PendingMargins;
        marginsAbove.Add(laidOut.TopMargins);
        auto top = hasClearance ? estimatedTop : topBelow(marginsAbove);
        if (top != estimatedTop && (!floats.IsEmpty() || columnFlow))
        {
          // Margins collapsing through it moved it, and floats (or columns) may sit differently there: lay it
          // out again where it is.
          if (columnFlow)
          {
            columnFlow->GoBackTo(position);
          }
          laidOut = layOutAt(endOfMargin(top));
          widthBesideFloats = null;
        }
        if (columnFlow)
        {
          top = laidOut.Fragment.BorderBoxRect.Y();
        }
        auto left = besideFloats ? besideFloats->Left : contentTopLeft.X() + laidOut.Margin.Left;
        auto goesAroundFloats = false;
        if (avoidsFloats && columnFlow)
        {
          // Those in later columns are in the way of it there, but not of where it starts.
          if (auto place =
                PlaceBeforeFloatsInLaterColumns(*columnFlow, container, child, width, contentTopLeft.X(),
                                                columnFlowTop, laidOut.Fragment.BorderBoxRect, top, floats))
          {
            auto around = layOutAt(top, place->BorderBoxWidth, false, place->Skips);
            goesAroundFloats = around.Fragment.BorderBoxRect.Y() == top;
            laidOut = goesAroundFloats ? krys::move(around) : layOutAt(top, widthBesideFloats);
            left = goesAroundFloats ? place->Left : left;
          }
        }
        if (avoidsFloats && !goesAroundFloats && NarrowsBesideFloats(child, width))
        {
          auto placed = LayoutBesideFloats(container, child, width, contentTopLeft.X(), top,
                                           krys::move(laidOut), widthBesideFloats, floats,
                                           [&](LayoutUnit childTop, Maybe<LayoutUnit> borderBoxWidth)
                                           { return layOutAt(childTop, borderBoxWidth, childTop != top); });
          laidOut = krys::move(placed.LaidOut);
          left = placed.TopLeft.X();
          if (placed.TopLeft.Y() != top)
          {
            // Moving below floats is clearance.
            hasClearance = true;
            top = placed.TopLeft.Y();
          }
        }
        else if (avoidsFloats && !goesAroundFloats)
        {
          for (;;)
          {
            auto placement =
              AvoidFloats(container, child, laidOut.Fragment.BorderBoxRect.Width(), width, contentTopLeft.X(),
                          top, laidOut.Fragment.BorderBoxRect.Height(), floats);
            left = placement.Left;
            if (placement.Top == top)
            {
              break;
            }
            // Moving below floats is clearance. Columns may put it beside others.
            hasClearance = true;
            laidOut = layOutAt(placement.Top);
            top = laidOut.Fragment.BorderBoxRect.Y();
          }
        }
        laidOut.Fragment.BorderBoxRect.SetLocation({left, top});
        if (hasClearance || !laidOut.CollapsesThrough)
        {
          _collapsedThrough.erase(&child);
          // Clearance separates it from the margins above it.
          if (!hasClearance)
          {
            flow.PendingMargins = marginsAbove;
          }
          auto bottom = laidOut.Fragment.BorderBoxRect.MaxY();
          if (columnFlow)
          {
            bottom = columnFlow->Continue(columnFlowTop + bottom) - columnFlowTop;
          }
          flow.MoveTo(bottom - contentTopLeft.Y(), laidOut.BottomMargins);
        }
        else
        {
          _collapsedThrough.insert(&child);
          if (!trimsTop)
          {
            flow.PendingMargins = marginsAbove;
            flow.PendingMargins.Add(laidOut.BottomMargins);
          }
        }
        flow.HasContentBefore = true;
        flow.BreakAfter = columnFlow ? BreakAfter(child) : ColumnBreak::Auto;
        return laidOut;
      }

      /// @brief Whether the columns around a multi-column container that's being laid out in its own break
      /// its border box, @p height high.
      KRYS_NODISCARD bool IsBrokenByOuterColumns(const ElementBox &container, LayoutUnit height) noexcept
      {
        auto *outer = _columns->Outer;
        return outer
               && OuterFlowOffset(*outer, container, height)
                    > outer->Flow.EndOfColumnAt(OuterFlowOffset(*outer, container, 0_lu));
      }

      /// @brief Widens the vertical margins of @p child, laid out as @p laidOut, for its margin box to be a
      /// multiple of its `block-step-size` high.
      /// @see https://drafts.csswg.org/css-rhythm-1/#block-step-size
      static void AddBlockStep(const ElementBox &child, LaidOutBlockBox &laidOut) noexcept
      {
        // FIXME: Other values of `block-step-insert`, `block-step-align` and `block-step-round`.
        const auto &style = child.Style();
        auto length = style.BlockStepSize().TryLength();
        if (!length || style.BlockStepInsert() != css::computed::BlockStepInsert::MarginBox
            || style.BlockStepAlign() != css::computed::BlockStepAlign::Auto
            || style.BlockStepRound() != css::computed::BlockStepRound::Up)
        {
          return;
        }
        auto step = LayoutUnit(length->ResolveZoom(style.UsedZoomForLength()));
        auto &margin = laidOut.Margin;
        auto outerHeight = laidOut.Fragment.BorderBoxRect.Height() + margin.Top + margin.Bottom;
        auto beyond = step ? IntMod(outerHeight, step) : 0_lu;
        auto extra = !outerHeight ? step : beyond ? step - beyond : 0_lu;
        if (!extra)
        {
          return;
        }
        margin.Top += extra / 2;
        margin.Bottom += extra / 2;
        laidOut.TopMargins = {};
        laidOut.TopMargins.Add(margin.Top);
        laidOut.BottomMargins = {};
        laidOut.BottomMargins.Add(margin.Bottom);
        laidOut.CollapsesThrough = false;
      }

      /// @brief Moves the blocks at the end of a container whose margins collapsed through them up to
      /// @p contentBottom, where its content ends now that `margin-trim` has trimmed the margins there, and
      /// likewise in its last block, if its margins collapse with those in it.
      /// @see https://drafts.csswg.org/css-box-4/#margin-trim-block
      void MoveToTrimmedEnd(BoxFragment &container, LayoutUnit contentBottom) noexcept
      {
        const auto *containerBox = DynamicDowncast<ElementBox>(container.GeneratingBox.get());
        auto holdsLines = containerBox && HoldsLines(*containerBox);
        for (auto index = container.Children.size(); index-- > 0u;)
        {
          auto &child = container.Children[index];
          const auto &box = *child.GeneratingBox;
          if (!box.IsInFlow())
          {
            continue;
          }
          if (!_collapsedThrough.contains(&box))
          {
            if (_endsWithChildrensMargins.contains(&box))
            {
              MoveToTrimmedEnd(child, child.BorderBoxRect.Height());
            }
            break;
          }
          auto &geometry = _layoutState->EnsureGeometryForBox(box);
          auto topLeft = BoxGeometry::BorderBoxTopLeft(geometry);
          if (holdsLines && topLeft.Y() < contentBottom)
          {
            // There are lines after it.
            break;
          }
          child.BorderBoxRect.Move({0_lu, contentBottom - topLeft.Y()});
          geometry.SetTopLeft({topLeft.X(), contentBottom});
        }
      }

      /// @brief Lays out @p child, @p width wide between its margins and a block in a container whose border
      /// box starts at @p columnFlowTop in @p columnFlow, with @p layOut, which is given where its border
      /// box's top goes: at @p top, or if it doesn't fit there, further down. The flow breaks before it with
      /// @p appeal. @p undo undoes what else @p layOut did. A float's top margin, @p marginAbove, stays above
      /// it wherever it goes. What floats have of its later columns, @p skips, it leaves to them.
      template <typename TLayOut, typename TUndo>
      KRYS_NODISCARD LaidOutBlockBox LayoutInColumns(ColumnFlow &columnFlow, const ElementBox &child,
                                                     LayoutUnit width, LayoutUnit columnFlowTop,
                                                     LayoutUnit top, BreakAppeal appeal,
                                                     const TLayOut &layOut, const TUndo &undo,
                                                     LayoutUnit marginAbove = 0_lu,
                                                     const List<ColumnFlow::Skip> &skips = {}) noexcept
      {
        if (IsMonolithic(child, _tree.GeneratingElement(child)))
        {
          for (;;)
          {
            auto laidOut = layOut(top);
            auto placed = columnFlow.TryPlace(columnFlowTop + top - marginAbove,
                                              marginAbove + laidOut.Fragment.BorderBoxRect.Height(), appeal)
                          + marginAbove - columnFlowTop;
            if (placed == top)
            {
              auto column = columnFlow.CurrentColumn();
              PlaceBlockInColumns(child, columnFlowTop + top, laidOut, column, column, false);
              return laidOut;
            }
            undo();
            top = placed;
          }
        }

        // Its top border and padding come first, with a fieldset's legend.
        auto edges = ResolveBlockLayoutBoxEdges(child, width);
        // A table's may come after a caption, so it sees to them itself.
        auto spaceAbove = IsBlockLayoutTable(child) ? 0_lu : edges.Border.Top + edges.Padding.Top;
        auto avoidsBreaks = AvoidsBreaksInside(child);
        if (child.IsTableCell())
        {
          // FIXME: A row group that avoids breaks only keeps each of its rows together.
          avoidsBreaks =
            avoidsBreaks || AvoidsBreaksInside(child.Parent()) || AvoidsBreaksInside(child.Parent().Parent());
        }
        auto position = columnFlow.CurrentPosition();
        for (;;)
        {
          top = (child.IsOutOfFlowPositioned()
                   ? columnFlow.Stay(columnFlowTop + top, spaceAbove)
                   : columnFlow.Place(columnFlowTop + top - marginAbove, marginAbove + spaceAbove, appeal)
                       + marginAbove)
                - columnFlowTop;
          auto contentPosition = columnFlow.CurrentPosition();
          auto firstColumn = columnFlow.CurrentColumn();
          if (avoidsBreaks)
          {
            columnFlow.BeginAvoidingBreaks();
          }
          // What's in a box that's as high as it says, and has room for that, doesn't take it along when it
          // hasn't itself.
          auto height = child.IsTableCell() || IsBlockLayoutTable(child)
                          ? null
                          : ContentHeightFromStyle(child, child.Style().LogicalHeight(), null, edges);
          auto isConfined = height && !columnFlow.StartsColumn(columnFlowTop + top)
                            && columnFlowTop + top + *height + edges.VerticalBorderAndPadding()
                                 <= columnFlow.EndOfColumnAt(columnFlowTop + top);
          auto outerConfinement = columnFlow.BeginConfinement(isConfined);
          auto cloneCount = columnFlow.CloneCount();
          auto beginClone = [&]
          {
            columnFlow.EndClones(cloneCount);
            if (!skips.empty())
            {
              columnFlow.BeginSkipping(skips);
            }
            // A table's start below its captions, so it sees to them itself.
            if (ClonesDecorations(child) && !IsBlockLayoutTable(child))
            {
              columnFlow.BeginClone(edges.Border.Top + edges.Padding.Top,
                                    edges.Border.Bottom + edges.Padding.Bottom,
                                    columnFlowTop + top + spaceAbove, height,
                                    child.Style().BoxSizing() == css::computed::BoxSizing::BorderBox);
            }
          };
          beginClone();
          auto laidOut = layOut(top);
          while (columnFlow.RestartsAfter(contentPosition))
          {
            // The flow breaks somewhere in it.
            columnFlow.GoBackTo(contentPosition);
            undo();
            beginClone();
            laidOut = layOut(top);
          }
          columnFlow.EndConfinement(outerConfinement);
          columnFlow.EndClones(cloneCount);
          if (!columnFlow.IsRestarting() && !PaginatingColumns(child))
          {
            // What it has in columns of its own is in the flow as a whole, broken into rows where it needs to
            // be.
            auto bottom = columnFlowTop + top + laidOut.Fragment.BorderBoxRect.Height();
            (void)columnFlow.Fill(columnFlowTop + top + spaceAbove, bottom, true);
          }
          if (avoidsBreaks)
          {
            columnFlow.EndAvoidingBreaks();
          }
          if (auto space = laidOut.Fragment.ContentBoxRect.Y(); child.IsFieldset() && space != spaceAbove)
          {
            spaceAbove = space;
          }
          else if (!columnFlow.RestartsAfter(position))
          {
            PlaceBlockInColumns(child, columnFlowTop + top, laidOut, firstColumn, columnFlow.CurrentColumn(),
                                !spaceAbove);
            _columns->Placements.Blocks[&child].Skips = skips;
            if (ClonesDecorations(child))
            {
              _columns->Placements.Blocks[&child].ClonedAbove = edges.Border.Top + edges.Padding.Top;
            }
            return laidOut;
          }
          // It goes to the next column, or its legend comes with its top border.
          columnFlow.GoBackTo(position);
          undo();
        }
      }

      /// @brief Whether @p box has its borders and padding in each of its columns.
      /// @see https://drafts.csswg.org/css-break-3/#break-decoration
      KRYS_NODISCARD static bool ClonesDecorations(const ElementBox &box) noexcept
      {
        return box.Style().BoxDecorationBreak() == css::computed::BoxDecorationBreak::Clone;
      }

      KRYS_NODISCARD static bool AvoidsBreaksInside(const ElementBox &box) noexcept
      {
        // It doesn't apply to absolutely positioned boxes.
        // @see https://drafts.csswg.org/css-break-3/#break-within
        auto breakInside = box.Style().BreakInside();
        return !box.IsOutOfFlowPositioned()
               && (breakInside == css::computed::BreakInside::Avoid
                   || breakInside == css::computed::BreakInside::AvoidColumn);
      }

      /// @brief Records that @p box, laid out as @p laidOut, starts at @p top in the column flow it's in, in
      /// the column @p first, and ends in @p last, with nothing before its content if @p startsWithContent.
      void PlaceBlockInColumns(const ElementBox &box, LayoutUnit top, const LaidOutBlockBox &laidOut,
                               ColumnFlow::Column first, ColumnFlow::Column last,
                               bool startsWithContent) noexcept
      {
        auto &block = _columns->Placements.Blocks[&box];
        block.ClonedAbove = null;
        block.Skips.clear();
        block.Top = top;
        block.Bottom = top + laidOut.Fragment.BorderBoxRect.Height();
        block.First = first;
        block.Last = last;
        block.StartsWithContent = startsWithContent;
      }

      /// @brief Records the baselines @p baselines of @p box, a block in a container whose top is at
      /// @p containerTop in the column flow it's in, that aren't its lines': the flow has those of its own
      /// lines, but for what a scroll container has in place of them.
      void PlaceBaselinesInColumns(const ElementBox &box, ColumnPlacements::Baselines baselines,
                                   LayoutUnit containerTop) noexcept
      {
        if (!_columns->ParallelBoxes.empty())
        {
          // Those in a float or an item aren't the columns'.
          _columns->Placements.Blocks[&box].ContentBaselines = {};
          return;
        }
        if (PaginatingColumns(box) && !box.IsFlexBox() && !box.IsGridFormattingContext())
        {
          baselines.First = null;
          baselines.Last = null;
          if (BlockLayoutBlockOverflow(box.Style()) == css::computed::Overflow::Visible)
          {
            return;
          }
        }
        for (auto *baseline : {&baselines.First, &baselines.Last, &baselines.Inline})
        {
          if (*baseline)
          {
            **baseline += containerTop;
          }
        }
        _columns->Placements.Blocks[&box].ContentBaselines = baselines;
      }

      /// @brief The first in-flow block of @p box, or its last if @p isLast, whose `break-before` or
      /// `break-after` it takes on, if it does.
      /// @see https://drafts.csswg.org/css-break-3/#break-propagation
      KRYS_NODISCARD const ElementBox *BlockPropagatingBreak(const ElementBox &box,
                                                             bool isLast) const noexcept
      {
        if (!box.IsBlockContainer() || box.IsLayoutContainmentBox() || box.IsFlexBox()
            || box.IsGridFormattingContext() || HasInlineContent(box)
            || IsMonolithic(box, _tree.GeneratingElement(box)))
        {
          return nullptr;
        }
        const auto *child = isLast ? box.LastChild() : box.FirstChild();
        while (child && (child->IsFloatingOrOutOfFlowPositioned() || child->IsRenderedLegend()))
        {
          child = isLast ? child->PreviousSibling() : child->NextSibling();
        }
        // What's in a multi-column container's columns only breaks those, but not what spans them.
        if (child && IsBlockLayoutMulticol(box) && SpannedMulticol(Downcast<ElementBox>(*child)) != &box)
        {
          return nullptr;
        }
        return child ? &Downcast<ElementBox>(*child) : nullptr;
      }

      /// @brief What @p box, a block, asks for before it, with what its first block does.
      KRYS_NODISCARD ColumnBreak BreakBefore(const ElementBox &box) const noexcept
      {
        if (box.IsFlexBox() || box.IsGridFormattingContext())
        {
          return std::max(ColumnBreakOf(box.Style().BreakBefore()), BreakBeforeFirstRow(box));
        }
        if (IsBlockLayoutTable(box) || box.IsTableHeader() || box.IsTableBody() || box.IsTableFooter())
        {
          const auto *part = EndTablePart(box, false);
          return std::max(ColumnBreakOf(box.Style().BreakBefore()),
                          part ? BreakBefore(*part) : ColumnBreak::Auto);
        }
        if (box.IsTableRow())
        {
          // What a cell asks for, its row does.
          auto breakBefore = ColumnBreakOf(box.Style().BreakBefore());
          for (const auto *cell = box.FirstChild(); cell; cell = cell->NextSibling())
          {
            breakBefore = std::max(breakBefore, BreakBefore(Downcast<ElementBox>(*cell)));
          }
          return breakBefore;
        }
        const auto *first = BlockPropagatingBreak(box, false);
        return std::max(ColumnBreakOf(box.Style().BreakBefore()),
                        first ? BreakBefore(*first) : ColumnBreak::Auto);
      }

      /// @brief What @p box, a block, asks for after it, with what its last block does.
      KRYS_NODISCARD ColumnBreak BreakAfter(const ElementBox &box) const noexcept
      {
        if (IsBlockLayoutTable(box) || box.IsTableHeader() || box.IsTableBody() || box.IsTableFooter())
        {
          const auto *part = EndTablePart(box, true);
          return std::max(ColumnBreakOf(box.Style().BreakAfter()),
                          part ? BreakAfter(*part) : ColumnBreak::Auto);
        }
        if (box.IsFlexBox() || box.IsGridFormattingContext())
        {
          auto rows = _breaksAfterRows.find(&box);
          return std::max(ColumnBreakOf(box.Style().BreakAfter()),
                          rows == _breaksAfterRows.end() ? ColumnBreak::Auto : rows->second);
        }
        if (box.IsTableRow())
        {
          auto breakAfter = ColumnBreakOf(box.Style().BreakAfter());
          for (const auto *cell = box.FirstChild(); cell; cell = cell->NextSibling())
          {
            breakAfter = std::max(breakAfter, BreakAfter(Downcast<ElementBox>(*cell)));
          }
          return breakAfter;
        }
        const auto *last = BlockPropagatingBreak(box, true);
        return std::max(ColumnBreakOf(box.Style().BreakAfter()),
                        last ? BreakAfter(*last) : ColumnBreak::Auto);
      }

      /// @brief The first row group of @p box, a table, or row, if it's a row group; or its last if
      /// @p isLast. None if a caption comes there.
      KRYS_NODISCARD static const ElementBox *EndTablePart(const ElementBox &box, bool isLast) noexcept
      {
        const ElementBox *end = nullptr;
        for (const auto *child = box.FirstChild(); child; child = child->NextSibling())
        {
          if (child->IsTableCaption()
              && (child->Style().CaptionSide() == css::computed::CaptionSide::Bottom) == isLast)
          {
            return nullptr;
          }
          auto isPart =
            child->IsTableHeader() || child->IsTableBody() || child->IsTableFooter() || child->IsTableRow();
          if (isPart && (!end || isLast))
          {
            end = &Downcast<ElementBox>(*child);
          }
        }
        return end;
      }

      /// @brief What the items in the first row of @p container, a flex container or a grid, ask for before
      /// them.
      /// @see https://drafts.csswg.org/css-flexbox-1/#pagination
      KRYS_NODISCARD ColumnBreak BreakBeforeFirstRow(const ElementBox &container) const noexcept
      {
        if (IsMonolithic(container, _tree.GeneratingElement(container)) || container.IsLayoutContainmentBox())
        {
          return ColumnBreak::Auto;
        }
        // Which others are in the first row of a grid, or of a flex container that wraps, is only known once
        // it's laid out.
        if (auto known = _breaksBeforeRows.find(&container); known != _breaksBeforeRows.end())
        {
          return known->second;
        }
        const auto &style = container.Style();
        auto isInOneRow = container.IsFlexBox() && style.FlexWrap() == css::computed::FlexWrap::NoWrap
                          && !css::computed::IsColumnDirection(style.FlexDirection());
        const ElementBox *first = nullptr;
        auto breakBefore = ColumnBreak::Auto;
        for (const auto *child = container.FirstChild(); child; child = child->NextSibling())
        {
          if (child->IsOutOfFlowPositioned() || child->IsRenderedLegend())
          {
            continue;
          }
          const auto &item = Downcast<ElementBox>(*child);
          if (isInOneRow)
          {
            breakBefore = std::max(breakBefore, BreakBefore(item));
          }
          else if (!first || item.Style().Order().Value < first->Style().Order().Value)
          {
            first = &item;
          }
        }
        return first ? BreakBefore(*first) : breakBefore;
      }

      /// @brief Has the flow of @p columns laid out again if @p breakBefore, what the first row of
      /// @p container asks for before it, isn't what that had gone by.
      void SetBreakBeforeRows(BlockLayoutColumns &columns, const ElementBox &container,
                              ColumnBreak breakBefore) noexcept
      {
        if ((container.IsFlexBox() || container.IsGridFormattingContext())
            && !_breaksBeforeRows.contains(&container) && BreakBeforeFirstRow(container) != breakBefore)
        {
          _breaksBeforeRows.insert_or_assign(&container, breakBefore);
          columns.NeedsAnotherPass = true;
        }
      }

      /// @brief An item of a flex container or a grid whose rows go in columns.
      struct ColumnRowItem
      {
        const ElementBox *Box {nullptr};

        /// @brief Its fragment, its border box's top before relative positioning, and its baselines, all in
        /// its container's border box, as it was laid out and as it comes to be in the columns.
        BoxFragment *Fragment {nullptr};
        LayoutUnit *Top {nullptr};
        Maybe<LayoutUnit> *FirstBaseline {nullptr};
        Maybe<LayoutUnit> *LastBaseline {nullptr};

        BlockLayoutEdges Margin;

        /// @brief What percentages in it are of.
        LayoutUnit ContainingBlockWidth;
        Maybe<LayoutUnit> ContainingBlockHeight;

        /// @brief Whether it's as high as its row.
        bool IsStretched {false};

        /// @brief Whether it stays as high as it was, whatever the ends of its columns leave empty in it.
        bool HasFixedHeight {false};

        /// @brief Whether percentages of its height don't resolve, though its container gives it one.
        bool HasIndefiniteHeight {false};

        /// @brief Whether it's as high as its content, whatever its style says.
        bool HasContentHeight {false};

        /// @brief The last row it spans.
        size_t LastRow {0};

        /// @brief A table cell's edges.
        Maybe<BlockLayoutBoxEdges> CellEdges {};

        /// @brief How far below its edges a table cell's content is where that's aligned in its row, and
        /// where it comes to be in the columns.
        LayoutUnit AlignedContentOffset {};
        LayoutUnit *ContentOffset {nullptr};
      };

      /// @brief A row of a flex container, a grid or a table. Once it's in a column flow, it's where that
      /// puts it, and as high as it comes to be there.
      struct ColumnRow
      {
        LayoutUnit Top;
        LayoutUnit Height;

        /// @brief Whether it's as high as it says, whatever the ends of columns leave empty in it.
        bool HasFixedHeight {false};

        /// @brief What a table's row asks for before and after it, besides its items.
        ColumnBreak BreakBefore {ColumnBreak::Auto};
        ColumnBreak BreakAfter {ColumnBreak::Auto};

        /// @brief The items that start in it.
        List<ColumnRowItem> Items {};
      };

      /// @brief Lays @p item out with its border box's top at @p top, as wide as it is, and @p height high if
      /// that's given.
      KRYS_NODISCARD LaidOutBlockBox LayOutRowItem(const ColumnRowItem &item, LayoutUnit top,
                                                   Maybe<LayoutUnit> height) noexcept
      {
        if (item.HasIndefiniteHeight)
        {
          _indefiniteFlexedHeights.insert(item.Box);
        }
        auto measuresAuto = item.HasContentHeight && !height && _autoHeightBoxes.insert(item.Box).second;
        auto edges = item.CellEdges ? *item.CellEdges : ItemBoxEdges(*item.Box, item.ContainingBlockWidth);
        if (item.ContentOffset)
        {
          edges.Border.Top += *item.ContentOffset;
        }
        auto unusedFloats = CreateBlockLayoutFloats(BlockFormattingContextRootOf(*item.Box));
        auto laidOut = LayoutBlockBox(
          *item.Box, item.ContainingBlockWidth, item.ContainingBlockHeight, 0_lu, top, *unusedFloats, null,
          item.Fragment->BorderBoxRect.Width() - edges.HorizontalBorderAndPadding(),
          height ? Maybe<LayoutUnit>(*height - edges.VerticalBorderAndPadding()) : null,
          item.CellEdges ? Maybe<BlockLayoutEdges>(edges.Border) : null);
        _indefiniteFlexedHeights.erase(item.Box);
        if (measuresAuto)
        {
          _autoHeightBoxes.erase(item.Box);
        }
        return laidOut;
      }

      KRYS_NODISCARD bool IsUnbreakableItem(const ElementBox &item) const noexcept
      {
        return AvoidsBreaksInside(item) || IsMonolithic(item, _tree.GeneratingElement(item));
      }

      /// @brief Lays @p item out in a column flow with @p place, which is given its border box's height, or
      /// null for its content's: as high as it was, and what the ends of its columns leave empty in it if it
      /// held its content. One that's as high as its row stays as high as its content, until the row's end is
      /// known.
      template <typename TPlace>
      KRYS_NODISCARD auto PlaceAsHighAsItWas(const ColumnRowItem &item, const TPlace &place) noexcept
      {
        auto height = item.Fragment->BorderBoxRect.Height();
        if (item.HasFixedHeight || (item.IsStretched && IsUnbreakableItem(*item.Box))
            || (!item.HasIndefiniteHeight && !item.IsStretched && HoldsHeightsOfContainingBlock(*item.Box)))
        {
          return place(Maybe<LayoutUnit>(height));
        }
        auto placed = place(Maybe<LayoutUnit> {});
        // What boxes around it clone at the ends of columns isn't in its height.
        const auto &placedRect = placed.LaidOut.Fragment.BorderBoxRect;
        auto placedTop = FlowTopOf(item.Box->Parent()) + placedRect.Y();
        auto placedHeight = _columns->Flow.HeightBetween(placedTop, placedTop + placedRect.Height());
        if (placedHeight == height || _columns->Flow.IsRestarting() || ClonesDecorations(*item.Box))
        {
          return placed;
        }
        auto contentHeight = LayOutRowItem(item, 0_lu, null).Fragment.BorderBoxRect.Height();
        auto holdsContent = contentHeight <= height;
        if (holdsContent && item.IsStretched)
        {
          return place(Maybe<LayoutUnit> {});
        }
        return place(
          Maybe<LayoutUnit>(height + (holdsContent ? std::max(placedHeight - contentHeight, 0_lu) : 0_lu)));
      }

      /// @brief Has @p item be as it's laid out in a column flow, as @p laidOut. Its line has it where it is
      /// across the columns.
      void SetPlacedRowItem(BlockLayoutColumns &columns, const ColumnRowItem &item,
                            LaidOutBlockBox laidOut) noexcept
      {
        auto rect = laidOut.Fragment.BorderBoxRect;
        auto relativeOffset =
          RelativePositionOffset(*item.Box, item.ContainingBlockWidth, item.ContainingBlockHeight);
        auto left = item.Fragment->BorderBoxRect.X();
        columns.Placements.Blocks[item.Box].RelativeOffset = relativeOffset;
        _layoutState->EnsureGeometryForBox(*item.Box).SetTopLeft({left - relativeOffset.Width(), rect.Y()});
        *item.Top = rect.Y();
        *item.FirstBaseline = laidOut.FirstBaseline;
        *item.LastBaseline = laidOut.LastBaseline;
        *item.Fragment = krys::move(laidOut.Fragment);
        rect.SetLocation({left, rect.Y() + relativeOffset.Height()});
        item.Fragment->BorderBoxRect = rect;
      }

      /// @brief Where a row or an item goes in @p columnFlow, @p gap below what's before it, which ends at
      /// @p end there. Like margins, what's between them ends with its column, and goes after a break. What's
      /// above the first, if @p isFirst, stays.
      KRYS_NODISCARD static LayoutUnit EndOfRowGap(ColumnFlow &columnFlow, LayoutUnit end, LayoutUnit gap,
                                                   bool isFirst) noexcept
      {
        if (gap <= 0)
        {
          return end + gap;
        }
        if (!isFirst)
        {
          return columnFlow.EndOfMargin(end, end + gap);
        }
        return columnFlow.Fill(end, end + gap, true);
      }

      /// @brief An item laid out in a column flow, how far it reaches there, where its margin box ends in its
      /// container, and how much higher it is than what it takes of the flow.
      struct PlacedColumnRowItem
      {
        LaidOutBlockBox LaidOut;
        ColumnFlow::FloatExtent Extent;
        LayoutUnit End;
        LayoutUnit Overflow;

        /// @brief How much of its bottom margin the end of its column cut off.
        LayoutUnit MarginCut;
      };

      /// @brief Puts @p items, those of a line of @p container, a column flex container, from its top down,
      /// one after another in the column flow it's in, from its content box's top at @p contentTop in its
      /// border box. The flow breaks before the first with @p firstAppeal. Returns where the last ends.
      /// @see https://drafts.csswg.org/css-flexbox-1/#pagination
      KRYS_NODISCARD LayoutUnit PlaceColumnItemsInColumns(
        BlockLayoutColumns &columns, const ElementBox &container, LayoutUnit contentTop,
        List<ColumnRowItem> &items, BreakAppeal firstAppeal = BreakAppeal::LastResort) noexcept
      {
        auto &columnFlow = columns.Flow;
        auto containerTop = FlowTopOf(container);
        auto end = columnFlow.Continue(containerTop + contentTop);
        auto unbrokenEnd = contentTop;
        auto breakAfter = ColumnBreak::Auto;
        auto undo = [&, lineClamp = _lineClamp, textBoxTrim = _textBoxTrim]
        {
          _lineClamp = lineClamp;
          _textBoxTrim = textBoxTrim;
        };
        for (auto &item : items)
        {
          auto isFirst = &item == &items.front();
          auto breakBefore = std::max(breakAfter, BreakBefore(*item.Box));
          auto gap = *item.Top - unbrokenEnd;
          unbrokenEnd = *item.Top + item.Fragment->BorderBoxRect.Height();
          auto forcedTop =
            !isFirst && breakBefore == ColumnBreak::Force ? columnFlow.ForceBreak(end) : Maybe<LayoutUnit> {};
          // Its margin above takes up the flow, across breaks too, unlike what else is between the items.
          auto marginAbove = std::max(ItemBoxEdges(*item.Box, item.ContainingBlockWidth).Margin.Top, 0_lu);
          auto top = forcedTop ? *forcedTop : EndOfRowGap(columnFlow, end, gap - marginAbove, isFirst);
          if (marginAbove > 0)
          {
            top = columnFlow.Fill(top, top + marginAbove, true);
          }
          auto appeal = isFirst && gap <= 0                 ? firstAppeal
                        : breakBefore == ColumnBreak::Avoid ? BreakAppeal::Avoided
                                                            : BreakAppeal::Allowed;
          auto position = columnFlow.CurrentPosition();
          auto breaks = columnFlow.Breaks();
          auto isPlaced = false;
          auto placed = PlaceAsHighAsItWas(item,
                                           [&](Maybe<LayoutUnit> height)
                                           {
                                             if (std::exchange(isPlaced, true))
                                             {
                                               undo();
                                               columnFlow.GoBackTo(position);
                                               columnFlow.RestoreBreaks(breaks);
                                             }
                                             auto result = PlacedColumnRowItem {};
                                             columns.ParallelBoxes.push_back(item.Box);
                                             result.LaidOut = LayoutInColumns(
                                               columnFlow, *item.Box, item.ContainingBlockWidth, containerTop,
                                               top - containerTop, appeal, [&](LayoutUnit laidOutTop)
                                               { return LayOutRowItem(item, laidOutTop, height); }, undo);
                                             columns.ParallelBoxes.pop_back();
                                             return result;
                                           });
          undo();
          if (columnFlow.IsRestarting())
          {
            break;
          }
          end = columnFlow.Continue(containerTop + placed.LaidOut.Fragment.BorderBoxRect.MaxY());
          breakAfter = BreakAfter(*item.Box);
          SetPlacedRowItem(columns, item, krys::move(placed.LaidOut));
        }
        _breaksAfterRows.insert_or_assign(&container, breakAfter);
        return end - containerTop;
      }

      /// @brief Lays out what starts a row of a flex container or a grid in @p columnFlow at @p top, or in
      /// the next column if something in it has no room there and takes the rest along, with @p appeal to a
      /// break before it. @p place lays it out from where it goes, andreturns how far something reaches that
      /// has the row go to the next column, if anything does. Returns where the row goes.
      template <typename TPlace>
      KRYS_NODISCARD static LayoutUnit PlaceRowTogether(ColumnFlow &columnFlow, LayoutUnit top,
                                                        BreakAppeal appeal, const TPlace &place) noexcept
      {
        for (;;)
        {
          auto position = columnFlow.CurrentPosition();
          top = columnFlow.Place(top, 0_lu, appeal);
          if (columnFlow.IsRestarting())
          {
            return top;
          }
          auto shortOfRoom = place(top);
          if (!shortOfRoom || columnFlow.IsAtColumnTop(top))
          {
            return top;
          }
          columnFlow.GoBackTo(position);
          top = columnFlow.LeaveColumn(top, appeal, *shortOfRoom);
          if (columnFlow.IsRestarting())
          {
            return top;
          }
        }
      }

      /// @brief Puts @p rows, those of @p container from its top down, in the column flow it's in, from its
      /// content box's top at @p contentTop in its border box: the items of each are in flows parallel to
      /// each other, and it goes to the next column whole if one at the top of it does. It's as high as they
      /// come to be. Returns where the last row ends.
      /// @see https://drafts.csswg.org/css-flexbox-1/#pagination
      /// @see https://drafts.csswg.org/css-grid-2/#pagination
      KRYS_NODISCARD LayoutUnit PlaceRowsInColumns(BlockLayoutColumns &columns, const ElementBox &container,
                                                   LayoutUnit contentTop, List<ColumnRow> &rows,
                                                   bool hasContentBefore = false) noexcept
      {
        auto &columnFlow = columns.Flow;
        auto containerTop = FlowTopOf(container);
        auto end = columnFlow.Continue(containerTop + contentTop) - containerTop;
        auto unbrokenEnd = contentTop;
        auto breakAfter = ColumnBreak::Auto;
        auto undo = [&, lineClamp = _lineClamp, textBoxTrim = _textBoxTrim]
        {
          _lineClamp = lineClamp;
          _textBoxTrim = textBoxTrim;
        };
        auto itemAppeal = BreakAppeal::Allowed;
        auto endOfRowsFirstColumn = LayoutUnit::Max();
        // Moving a flex item that no column has room for doesn't keep it whole, so one that's aligned into a
        // later column than its row starts in breaks where it is.
        auto breaksWhereItIs = [&](const ColumnRowItem &item, LayoutUnit itemTop)
        {
          if (!container.IsFlexBox() || itemTop < endOfRowsFirstColumn || !AvoidsBreaksInside(*item.Box)
              || IsMonolithic(*item.Box, _tree.GeneratingElement(*item.Box)))
          {
            return false;
          }
          auto nextColumnTop = columnFlow.NextColumnTopAt(itemTop);
          return item.Fragment->BorderBoxRect.Height()
                 > columnFlow.EndOfColumnAt(nextColumnTop) - nextColumnTop;
        };
        auto placeAt = [&](const ColumnRowItem &item, LayoutUnit top, Maybe<LayoutUnit> height)
        {
          undo();
          auto marginAbove = std::max(item.Margin.Top, 0_lu);
          auto placed = PlacedColumnRowItem {};
          columns.ParallelBoxes.push_back(item.Box);
          auto start = columnFlow.BeginFloat(containerTop + top - marginAbove);
          placed.LaidOut = LayoutInColumns(
            columnFlow, *item.Box, item.ContainingBlockWidth, containerTop, top,
            breaksWhereItIs(item, containerTop + top) ? BreakAppeal::LastResort : itemAppeal,
            [&](LayoutUnit laidOutTop) { return LayOutRowItem(item, laidOutTop, height); }, undo);
          auto borderBottom = containerTop + placed.LaidOut.Fragment.BorderBoxRect.MaxY();
          auto bottom = columnFlow.Continue(borderBottom);
          // What it says it holds beyond its columns isn't in its own height.
          placed.Overflow = std::max(borderBottom - bottom, columns.Placements.Blocks[item.Box].Overflow);
          // A grid item's margins are part of its row; the ends of columns cut a flex item's below it off.
          placed.End = (container.IsGridFormattingContext()
                          ? columnFlow.Continue(bottom + item.Margin.Bottom)
                          : columnFlow.EndOfMargin(bottom, bottom + item.Margin.Bottom))
                       - containerTop;
          placed.MarginCut = bottom + item.Margin.Bottom - containerTop - placed.End;
          placed.Extent = columnFlow.EndFloat(krys::move(start));
          columns.ParallelBoxes.pop_back();
          undo();
          return placed;
        };
        // How far down the items that span several rows have the last of them end.
        List<LayoutUnit> rowEnds;
        rowEnds.resize(rows.size(), LayoutUnit::Min());
        auto overflowOfRows = 0_lu;
        for (size_t index = 0; index < rows.size(); ++index)
        {
          auto &row = rows[index];
          auto breakBefore = std::max(breakAfter, row.BreakBefore);
          breakAfter = row.BreakAfter;
          for (auto &item : row.Items)
          {
            breakBefore = std::max(breakBefore, BreakBefore(*item.Box));
            breakAfter = std::max(breakAfter, BreakAfter(*item.Box));
            if (row.HasFixedHeight && std::exchange(item.IsStretched, false))
            {
              item.HasFixedHeight = true;
            }
          }
          if (!index)
          {
            SetBreakBeforeRows(columns, container, breakBefore);
          }
          auto gap = row.Top - unbrokenEnd;
          unbrokenEnd = row.Top + row.Height;
          auto forcedTop = (index || hasContentBefore) && breakBefore == ColumnBreak::Force
                             ? columnFlow.ForceBreak(containerTop + end)
                             : Maybe<LayoutUnit> {};
          auto appeal = !index && gap <= 0 && !hasContentBefore ? BreakAppeal::LastResort
                        : breakBefore == ColumnBreak::Avoid     ? BreakAppeal::Avoided
                                                                : BreakAppeal::Allowed;
          // The first row of a container that ends in this column stays there with it.
          // With no better place to break before a row that avoids a break there, its items break instead.
          itemAppeal =
            appeal == BreakAppeal::Avoided && !columnFlow.HasBreakBetterThanAvoided() ? BreakAppeal::Avoided
            : appeal == BreakAppeal::LastResort && columnFlow.IsConfined() ? BreakAppeal::LastResort
                                                                           : BreakAppeal::Allowed;
          List<PlacedColumnRowItem> placedItems;
          auto top = PlaceRowTogether(
            columnFlow, forcedTop ? *forcedTop : EndOfRowGap(columnFlow, containerTop + end, gap, !index),
            appeal,
            [&](LayoutUnit placedTop) -> Maybe<ColumnFlow::FloatExtent>
            {
              placedItems.clear();
              endOfRowsFirstColumn = columnFlow.EndOfColumnAt(placedTop);
              auto shortOfRoom = Maybe<ColumnFlow::FloatExtent> {};
              for (const auto &item : row.Items)
              {
                auto offset = *item.Top - row.Top;
                auto isAtColumnTop = columnFlow.IsAtColumnTop(placedTop);
                // One that overflows its row upwards doesn't start in the column before.
                auto itemTop = placedTop - containerTop
                               + (columnFlow.StartsColumn(placedTop) ? std::max(offset, 0_lu) : offset);
                if (item.ContentOffset)
                {
                  // A cell that breaks has its content at its top, however it's aligned, as in Chrome.
                  auto itemBottom = containerTop + itemTop + item.Fragment->BorderBoxRect.Height();
                  *item.ContentOffset =
                    itemBottom > columnFlow.EndOfColumnAt(placedTop) ? 0_lu : item.AlignedContentOffset;
                }
                auto placed = PlaceAsHighAsItWas(item, [&](Maybe<LayoutUnit> height)
                                                 { return placeAt(item, itemTop, height); });
                auto isMoved = placed.LaidOut.Fragment.BorderBoxRect.Y() != itemTop;
                if (isMoved && offset <= std::max(item.Margin.Top, 0_lu) && !isAtColumnTop)
                {
                  return placed.Extent;
                }
                // Nothing would be left of the row if none stayed. A flex item that only its margin has go
                // to a later column leaves that behind.
                auto endOfColumn = columnFlow.EndOfColumnAt(placedTop);
                auto isInLaterColumn = containerTop + placed.LaidOut.Fragment.BorderBoxRect.Y() >= endOfColumn
                                       && (!container.IsFlexBox() || containerTop + itemTop < endOfColumn);
                shortOfRoom =
                  isInLaterColumn && (placedItems.empty() || shortOfRoom) ? Maybe(placed.Extent) : null;
                placedItems.push_back(krys::move(placed));
              }
              return shortOfRoom;
            });
          if (columnFlow.IsRestarting())
          {
            break;
          }

          // Content that overflows its column doesn't make the row higher, unless the row ends before that.
          auto rowTop = top - containerTop;
          auto overflow = 0_lu;
          for (size_t itemIndex = 0; itemIndex < row.Items.size(); ++itemIndex)
          {
            const auto &item = row.Items[itemIndex];
            const auto &placed = placedItems[itemIndex];
            rowEnds[item.LastRow] = std::max(rowEnds[item.LastRow], placed.End);
            auto endOfColumn =
              columnFlow.EndOfColumnAt(containerTop + placed.LaidOut.Fragment.BorderBoxRect.Y());
            overflow = std::max(overflow, std::min(placed.Overflow, top + row.Height - endOfColumn));
          }
          auto rowEnd = columnFlow.EndOfHeight(containerTop + rowTop, row.Height - overflow) - containerTop;
          if (!row.HasFixedHeight)
          {
            // Where a column cuts off the margins of all the items that reach the row's end, it ends there.
            auto cut = Maybe<LayoutUnit> {};
            for (size_t itemIndex = 0; itemIndex < row.Items.size(); ++itemIndex)
            {
              const auto &placed = placedItems[itemIndex];
              if (row.Items[itemIndex].LastRow == index && placed.End + placed.MarginCut >= rowEnd)
              {
                cut = std::min(cut.value_or(placed.MarginCut), placed.MarginCut);
              }
            }
            rowEnd = std::max(rowEnd - cut.value_or(0_lu), rowEnds[index]);
          }
          for (size_t itemIndex = 0; itemIndex < row.Items.size(); ++itemIndex)
          {
            const auto &item = row.Items[itemIndex];
            auto &placed = placedItems[itemIndex];
            auto itemEnd = item.LastRow == index
                             ? rowEnd
                             : rowTop + rows[item.LastRow].Top + rows[item.LastRow].Height - row.Top;
            // Percentages in it are of the height it comes to have.
            if (item.IsStretched && !placed.Overflow
                && (placed.End < itemEnd
                    || (placed.End == itemEnd && !item.CellEdges
                        && HoldsHeightsOfContainingBlock(*item.Box))))
            {
              const auto &rect = placed.LaidOut.Fragment.BorderBoxRect;
              auto itemTop = containerTop + rect.Y();
              placed =
                placeAt(item, rect.Y(),
                        columnFlow.HeightBetween(itemTop, itemTop + rect.Height() + itemEnd - placed.End));
            }
          }
          for (size_t itemIndex = 0; itemIndex < row.Items.size(); ++itemIndex)
          {
            const auto &item = row.Items[itemIndex];
            auto &placed = placedItems[itemIndex];
            columnFlow.TakeFloat(placed.Extent);
            SetPlacedRowItem(columns, item, krys::move(placed.LaidOut));
          }
          if (columnFlow.IsRestarting())
          {
            break;
          }
          auto rowHeight = columnFlow.HeightBetween(containerTop + rowTop, containerTop + rowEnd);
          end =
            columnFlow.Fill(containerTop + rowTop, containerTop + rowTop + rowHeight, true) - containerTop;
          if (columnFlow.IsRestarting())
          {
            break;
          }
          if (overflow > 0)
          {
            columnFlow.TakeOverflow(columnFlow.EndOfColumnAt(containerTop + rowTop), overflow);
            overflowOfRows += overflow;
          }
          row.Top = rowTop;
          row.Height = end - rowTop;
        }
        columns.Placements.Blocks[&container].Overflow = overflowOfRows;
        _breaksAfterRows.insert_or_assign(&container, breakAfter);
        return end;
      }

      /// @brief Moves @p flow, the content of @p container, which starts at @p contentTop in its border box,
      /// past the placeholder that @p spanner, a box spanning all of @p columns, leaves in it: an empty block
      /// clearing all floats, that margins don't collapse through, as the render tree's is. It ends the
      /// column set before it and starts the one after it.
      void PassColumnSpanner(const ElementBox &spanner, const ElementBox &container, LayoutUnit contentTop,
                             const PlacedFloats &floats, BlockLayoutColumns &columns,
                             BlockFlow &flow) noexcept
      {
        auto columnFlowTop = FlowTopOf(container);
        auto contentBottom = contentTop + flow.Height;
        auto top = contentBottom;
        if (!flow.CollapsesWithTop())
        {
          top = columns.Flow.EndOfMargin(columnFlowTop + top, columnFlowTop + contentTop + flow.NextTop())
                - columnFlowTop;
        }
        // What it's in ends there before it, with the margins above it that can't be its container's too.
        auto contentEnd = columnFlowTop + (flow.BottomAdjoins() ? contentBottom : top);
        if (auto lowest = floats.LowestPositionOnBlockAxis(css::computed::Clear::Both))
        {
          top = std::max(top, *lowest - OffsetInBlockFormattingContext(container, floats).Y());
        }
        auto set =
          static_cast<size_t>(std::ranges::find(columns.Spanners, &spanner) - columns.Spanners.begin());
        columns.Placements.ContentBottoms.resize(columns.Spanners.size());
        columns.Placements.ContentBottoms[set] = contentEnd;
        top = columns.Flow.BeginSet(set, columnFlowTop + top) - columnFlowTop;
        flow.MoveTo(top - contentTop);
        flow.HasContentBefore = true;
        flow.BreakAfter = ColumnBreak::Auto;
      }

      /// @brief How @p box lays its content out as math, if it does.
      KRYS_NODISCARD MathLayoutType MathTypeOf(const ElementBox &box) const noexcept
      {
        return box.IsMathBox() ? MathLayoutTypeOf(_tree.GeneratingElement(box), box.Style().Display())
                               : MathLayoutType::None;
      }

      /// @brief Whether math layout of @p type places its box's children itself.
      KRYS_NODISCARD static bool LaysOutMathContent(MathLayoutType type) noexcept
      {
        return type != MathLayoutType::None && type != MathLayoutType::Token
               && type != MathLayoutType::Operator;
      }

      /// @brief Whether @p box is a child of a math container that takes part in its layout.
      KRYS_NODISCARD bool IsMathItem(const ElementBox &box) const noexcept
      {
        return !box.IsInitialContainingBlock() && box.IsInFlow()
               && LaysOutMathContent(MathTypeOf(box.Parent()));
      }

      KRYS_NODISCARD bool IsMathTable(const ElementBox &table) const noexcept
      {
        const auto *element = DynamicDowncast<MathMLElement>(_tree.GeneratingElement(table));
        return element && element->HasTagName(TagName::mtable);
      }

      /// @brief Whether an auto width makes @p box as wide as its content for being math: in a math
      /// container, and math itself but for a `<math>` displayed as a block and tokens that aren't in math.
      KRYS_NODISCARD bool ShrinksToFitAsMath(const ElementBox &box) const noexcept
      {
        auto type = MathTypeOf(box);
        auto isInMath = IsMathItem(box);
        return isInMath
               || (type != MathLayoutType::None && type != MathLayoutType::Token
                   && !(type == MathLayoutType::Math && box.IsBlockLevelBox())
                   && !(type == MathLayoutType::Operator && !MathOperatorOf(box).Glyphs));
      }

      /// @brief The glyphs and spacing of the operator @p box, stretched as what it's in stretches it.
      KRYS_NODISCARD MathOperatorLayout MathOperatorOf(const ElementBox &box) const noexcept
      {
        auto stretch = _mathStretches.find(&box);
        return LayOutMathOperator(MathOperatorElementOf(_tree, box), box.Style(),
                                  stretch == _mathStretches.end() ? nullptr : &stretch->second);
      }

      /// @brief The minimum and maximum content widths of @p box, laid out as math: it doesn't wrap, so
      /// they're the same.
      KRYS_NODISCARD IntrinsicWidths MathIntrinsicWidths(const ElementBox &box) noexcept
      {
        auto width = 0_lu;
        if (MathTypeOf(box) == MathLayoutType::Operator)
        {
          auto mathOperator = MathOperatorOf(box);
          width = mathOperator.Glyphs ? mathOperator.Glyphs->MaxPreferredWidth()
                                      : BlockContentIntrinsicWidths(box).Maximum;
          width += mathOperator.LeadingSpace + mathOperator.TrailingSpace;
        }
        else
        {
          auto items = List<MathItem> {};
          for (const auto *child : MathChildren(box))
          {
            auto margin = ResolveBlockLayoutBoxEdges(*child, 0_lu).Margin;
            auto item = MathItem {};
            item.Box = child;
            item.Width = BorderBoxIntrinsicWidths(*child).Maximum;
            item.MarginLeft = margin.Left;
            item.MarginRight = margin.Right;
            items.push_back(item);
          }
          width = LayOutMathContent(_tree, box, items, nullptr, true).Width;
        }
        return {width, width};
      }

      /// @brief What a math container's content came to.
      struct MathChildrenLayout
      {
        /// @brief The container's content box's width.
        LayoutUnit Width;

        LayoutUnit Height;

        /// @brief Its baseline, from the container's border box's top.
        Maybe<LayoutUnit> Baseline;
      };

      /// @brief Lays out the children of @p container, a math container whose content box is @p width wide,
      /// or as wide as they need within @p minWidth and @p maxWidth if @p fitsContent, at @p contentOrigin in
      /// its border box, adding their fragments and what it draws to @p fragment.
      /// @see https://w3c.github.io/mathml-core/#layout-algorithms
      KRYS_NODISCARD MathChildrenLayout LayoutMathChildren(
        const ElementBox &container, LayoutUnit width, bool fitsContent, Maybe<LayoutUnit> minWidth,
        Maybe<LayoutUnit> maxWidth, Maybe<LayoutUnit> percentageBasis, Maybe<LayoutUnit> definiteHeight,
        LayoutPoint contentOrigin, PlacedFloats &placedFloats, BoxFragment &fragment) noexcept
      {
        const auto &style = container.Style();
        auto leftToRight = style.GetWritingMode().IsBidiLTR();
        auto type = MathTypeOf(container);
        auto children = MathChildren(container);
        auto isValid = HasValidMathChildren(_tree, container, children);

        auto laidOutChildren = List<LaidOutBlockBox> {};
        laidOutChildren.resize(children.size());
        auto items = List<MathItem> {};
        items.resize(children.size());
        auto layOut = [&](size_t index)
        {
          auto &laidOut = laidOutChildren[index];
          laidOut = LayoutBlockBox(*children[index], width, percentageBasis, contentOrigin.X(),
                                   contentOrigin.Y(), placedFloats);
          const auto &size = laidOut.Fragment.BorderBoxRect.Size();
          // One with no baseline sits on its bottom edge.
          items[index] = MathItem {
            children[index],       size.Width(),
            size.Height(),         laidOut.FirstBaseline.value_or(LayoutUnit(size.Height().ToInt())),
            laidOut.Margin.Top,    laidOut.Margin.Right,
            laidOut.Margin.Bottom, laidOut.Margin.Left};
        };
        // The operators at the core of the children that stretch along the row, or across the limits.
        auto stretches = List<const ElementBox *> {};
        stretches.resize(children.size());
        auto findStretches = [&](bool vertical)
        {
          for (size_t index = 0; index < children.size(); ++index)
          {
            const auto *core = CoreMathOperator(_tree, *children[index]);
            auto isLocked = core && _mathStretches.contains(core) && _mathStretches.at(core).IsLocked;
            if (core && !isLocked && IsStretchyMathOperator(MathOperatorElementOf(_tree, *core), vertical))
            {
              stretches[index] = core;
            }
          }
        };
        auto isRow = !isValid || type == MathLayoutType::Row || type == MathLayoutType::Math
                     || type == MathLayoutType::Padded || type == MathLayoutType::SquareRoot
                     || type == MathLayoutType::Menclose;
        if (isRow)
        {
          // The operators cover the rest of the row, or an em if there isn't any.
          // @see https://w3c.github.io/mathml-core/#stretch-operators-along-the-block-axis
          findStretches(true);
          auto stretch = MathStretch {};
          for (size_t index = 0; index < children.size(); ++index)
          {
            if (!stretches[index])
            {
              layOut(index);
              stretch.Above = std::max(stretch.Above, items[index].Ascent());
              stretch.Below = std::max(stretch.Below, items[index].Descent());
            }
          }
          if (stretch.Above + stretch.Below <= 0)
          {
            stretch.Above = LayoutUnit(style.ComputedFontSize());
            stretch.Below = 0_lu;
          }
          for (size_t index = 0; index < children.size(); ++index)
          {
            if (stretches[index])
            {
              _mathStretches.insert_or_assign(stretches[index], stretch);
              layOut(index);
            }
          }
        }
        else if (type == MathLayoutType::UnderOver && !MovesMathLimits(_tree, container))
        {
          // The operators are as wide as the widest of the others, or if they all stretch, of them
          // unstretched.
          // @see https://w3c.github.io/mathml-core/#stretch-operators-along-the-inline-axis
          findStretches(false);
          auto stretch = MathStretch {};
          auto allStretch = std::ranges::none_of(stretches, [](const auto *core) { return !core; });
          for (size_t index = 0; index < children.size(); ++index)
          {
            if (allStretch)
            {
              _mathStretches.insert_or_assign(stretches[index], MathStretch {.IsLocked = true});
            }
            if (allStretch || !stretches[index])
            {
              layOut(index);
              stretch.Width = std::max(stretch.Width, items[index].OuterWidth());
            }
          }
          for (size_t index = 0; index < children.size(); ++index)
          {
            if (stretches[index])
            {
              stretch.IsLocked = true;
              _mathStretches.insert_or_assign(stretches[index], stretch);
              layOut(index);
              _mathStretches.at(stretches[index]).IsLocked = false;
            }
          }
        }
        else
        {
          for (size_t index = 0; index < children.size(); ++index)
          {
            layOut(index);
          }
        }

        const auto *core = children.empty() ? nullptr : CoreMathOperator(_tree, *children.front());
        auto coreStretch = core ? _mathStretches.find(core) : _mathStretches.end();
        auto content =
          LayOutMathContent(_tree, container, items,
                            coreStretch == _mathStretches.end() ? nullptr : &coreStretch->second, false);

        // A `<math>` displayed as a block is centred in its width, or grows to hold what's wider.
        auto isBlock = type == MathLayoutType::Math && container.IsBlockLevelBox();
        auto usedWidth = fitsContent ? BlockLayoutClamp(content.Width, minWidth, maxWidth)
                         : isBlock   ? std::max(width, content.Width)
                                     : width;
        auto shift = content.IsCentred || isBlock ? (usedWidth - content.Width) / 2
                     : leftToRight                ? 0_lu
                                                  : usedWidth - content.Width;
        auto origin = contentOrigin + LayoutSize(shift, 0_lu);

        auto next = size_t {0};
        for (auto *child = container.FirstChild(); child; child = child->NextSibling())
        {
          if (!child->IsInFlow())
          {
            // An absolutely positioned box's static position is the content's start.
            BoxFragment placeholder;
            placeholder.GeneratingBox = ShareCheckedPtr<const Box>(child);
            placeholder.BorderBoxRect = LayoutRect(contentOrigin.X(), contentOrigin.Y(), usedWidth, 0_lu);
            fragment.Children.push_back(krys::move(placeholder));
            continue;
          }
          auto &laidOut = laidOutChildren[next];
          auto position = origin + items[next].Position;
          ++next;
          position.Move(RelativePositionOffset(Downcast<ElementBox>(*child), usedWidth, definiteHeight));
          laidOut.Fragment.BorderBoxRect = LayoutRect(position, laidOut.Fragment.BorderBoxRect.Size());
          fragment.Children.push_back(krys::move(laidOut.Fragment));
        }

        if (content.Drawing.Operator || content.Drawing.Rule || content.Drawing.EnclosedRect)
        {
          auto drawing = content.Drawing;
          drawing.OperatorOffset += ToLayoutSize(origin);
          if (drawing.Rule)
          {
            drawing.Rule->Start += ToLayoutSize(origin);
            if (type == MathLayoutType::Fraction)
            {
              // A fraction's bar is as wide as its content box.
              drawing.Rule->Start.SetX(contentOrigin.X());
              drawing.Rule->Length = usedWidth;
            }
          }
          if (drawing.EnclosedRect)
          {
            drawing.EnclosedRect->MoveBy(origin);
          }
          fragment.Math = CreateRefPtr<const MathFragment>(krys::move(drawing));
        }
        return {usedWidth, content.Height,
                content.Baseline ? Maybe<LayoutUnit>(contentOrigin.Y() + *content.Baseline) : null};
      }

      /// @brief Whether an auto width shrinks @p box to fit its content, as a form control's or a `legend`'s
      /// does (unless what it's in decides its width, as a grid or a stretching flex container does).
      /// @see https://html.spec.whatwg.org/multipage/rendering.html#form-controls
      KRYS_NODISCARD bool ShrinksToFitAsControl(const ElementBox &box) const noexcept
      {
        const auto *element = _tree.GeneratingElement(box);
        const auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
        return htmlElement && box.Style().LogicalWidth().IsAuto()
               && (Is<HTMLInputElement>(*htmlElement) || Is<HTMLSelectElement>(*htmlElement)
                   || Is<HTMLButtonElement>(*htmlElement) || Is<HTMLTextAreaElement>(*htmlElement)
                   || Is<HTMLLegendElement>(*htmlElement));
      }

      /// @brief A fieldset's rendered legend, laid out.
      struct RenderedLegendLayout
      {
        LaidOutBlockBox LaidOut;

        /// @brief Its top left in the fieldset's border box, before relative positioning.
        LayoutPoint Position;

        /// @brief The width of the fieldset's content box, its containing block.
        LayoutUnit ContainingBlockWidth;

        /// @brief The fieldset's border at its block-start side.
        LayoutUnit Border;

        /// @brief How far the legend, with its bottom margin, reaches past that, which the fieldset's content
        /// starts after.
        LayoutUnit Space;

        /// @brief Where its fragment goes among the fieldset's children.
        size_t Index {0};
      };

      /// @brief The rendered legend of @p box, if it's a fieldset with one.
      KRYS_NODISCARD static const ElementBox *RenderedLegendOf(const ElementBox &box) noexcept
      {
        for (auto *child = box.IsFieldset() ? box.FirstChild() : nullptr; child; child = child->NextSibling())
        {
          if (child->IsRenderedLegend())
          {
            return &Downcast<ElementBox>(*child);
          }
        }
        return nullptr;
      }

      /// @brief Lays out @p legend, the rendered legend of @p fieldset, whose content box is @p contentWidth
      /// wide (and @p contentHeight high, if that's definite) inside @p edges: across the fieldset as a block
      /// would be, or as its `text-align` says, which its `align` attribute maps to; and in the middle of the
      /// border, or from its top if it's taller. Its top margin is ignored, as in Chrome.
      /// @see https://html.spec.whatwg.org/multipage/rendering.html#rendered-legend
      KRYS_NODISCARD RenderedLegendLayout LayoutRenderedLegend(
        const ElementBox &fieldset, const ElementBox &legend, const BlockLayoutBoxEdges &edges,
        LayoutUnit contentWidth, Maybe<LayoutUnit> contentHeight, PlacedFloats &placedFloats) noexcept
      {
        auto contentLeft = edges.Border.Left + edges.Scrollbar.Left + edges.Padding.Left;
        // It isn't in the flow of a fieldset with columns.
        auto *columns = std::exchange(_columns, nullptr);
        auto laidOut = LayoutBlockBox(legend, contentWidth, contentHeight, contentLeft, 0_lu, placedFloats);
        _columns = columns;

        auto size = laidOut.Fragment.BorderBoxRect.Size();
        auto left = contentLeft + laidOut.Margin.Left;
        auto fieldsetWidth = contentWidth + edges.HorizontalBorderAndPadding();
        auto leftToRight = fieldset.Style().GetWritingMode().IsBidiLTR();
        switch (legend.Style().TextAlign())
        {
          case css::computed::TextAlign::Center:
          {
            // An odd pixel goes to the end side.
            auto room = fieldsetWidth - size.Width();
            left = leftToRight ? room / 2 : room - room / 2;
            break;
          }
          case css::computed::TextAlign::Left:
            if (!leftToRight)
            {
              left = edges.Border.Left + edges.Padding.Left;
            }
            break;
          case css::computed::TextAlign::Right:
            if (leftToRight)
            {
              left = fieldsetWidth - edges.Border.Right - edges.Padding.Right - size.Width();
            }
            break;
          default: break;
        }
        auto top = std::max(0_lu, (edges.Border.Top - size.Height()) / 2);
        auto space = std::max(0_lu, top + size.Height() + laidOut.Margin.Bottom - edges.Border.Top);
        return {krys::move(laidOut), {left, top}, contentWidth, edges.Border.Top, space};
      }

      /// @brief Adds @p legend to @p fragment, its fieldset's, whose content box is @p contentHeight high if
      /// that's definite: the fieldset's border goes through the middle of it, if it's taller, with a gap
      /// for it.
      void PlaceRenderedLegend(RenderedLegendLayout legend, Maybe<LayoutUnit> contentHeight,
                               BoxFragment &fragment) noexcept
      {
        auto &legendFragment = legend.LaidOut.Fragment;
        const auto &legendBox = Downcast<ElementBox>(*legendFragment.GeneratingBox);
        auto size = legendFragment.BorderBoxRect.Size();
        auto borderTop = legend.Space > 0 ? std::max(0_lu, (size.Height() - legend.Border) / 2) : 0_lu;
        if (borderTop > 0)
        {
          const auto &fieldset = fragment.BorderBoxRect;
          fragment.DecorationRect =
            LayoutRect(0_lu, borderTop, fieldset.Width(), fieldset.Height() - borderTop);
        }
        fragment.LegendGap = LayoutRect(legend.Position.X(), borderTop, size.Width(), legend.Border);
        fragment.LegendSpace.SetTop(legend.Space);

        auto position = legend.Position;
        position.Move(RelativePositionOffset(legendBox, legend.ContainingBlockWidth, contentHeight));
        legendFragment.BorderBoxRect = LayoutRect(position, size);
        fragment.Children.insert(fragment.Children.begin() + static_cast<ptrdiff_t>(legend.Index),
                                 krys::move(legendFragment));
      }

      /// @brief A fragment under another, and where its border box is from the other's.
      struct DescendantFragment
      {
        BoxFragment *Fragment;
        LayoutPoint Offset;
      };

      /// @brief The fragment @p box generated under @p fragment, if any.
      KRYS_NODISCARD static Maybe<DescendantFragment> FragmentUnder(BoxFragment &fragment,
                                                                    const ElementBox &box) noexcept
      {
        for (auto &child : fragment.Children)
        {
          if (child.GeneratingBox.get() == &box)
          {
            return DescendantFragment {&child, child.BorderBoxRect.Location()};
          }
          if (auto found = FragmentUnder(child, box))
          {
            found->Offset.MoveBy(child.BorderBoxRect.Location());
            return found;
          }
        }
        return null;
      }

      /// @brief The box @p element, in the shadow tree of @p box's element, generates, if any.
      KRYS_NODISCARD const ElementBox *BoxOfPart(const ElementBox &box, const Element *element) const noexcept
      {
        for (auto *child = element ? box.FirstChild() : nullptr; child; child = child->NextSibling())
        {
          const auto *childBox = DynamicDowncast<ElementBox>(*child);
          if (!childBox)
          {
            continue;
          }
          if (_tree.GeneratingElement(*childBox) == element)
          {
            return childBox;
          }
          if (const auto *found = BoxOfPart(*childBox, element))
          {
            return found;
          }
        }
        return nullptr;
      }

      /// @brief The slider whose container part generated the flex container @p box, if one did: its other
      /// parts are blocks.
      KRYS_NODISCARD const HTMLInputElement *SliderOfContainer(const ElementBox &box) const noexcept
      {
        const auto *element = _tree.GeneratingElement(box);
        return element ? SliderOf(dom::TreeTraversal::ShadowHost(*element)) : nullptr;
      }

      /// @brief The height the ticks of the slider whose container @p box is need, if it's one
      /// with ticks.
      KRYS_NODISCARD Maybe<LayoutUnit> SliderContainerTicksHeight(const ElementBox &box) const noexcept
      {
        const auto *slider = SliderOfContainer(box);
        const auto *style = slider ? slider->ExistingComputedStyle() : nullptr;
        return style ? SliderTicksHeight(*slider, *style) : null;
      }

      /// @brief If @p box is a slider's container, laid out in @p fragment, moves the thumb from the start of
      /// its track to where its value is along it.
      void MoveSliderThumb(const ElementBox &box, BoxFragment &fragment) const noexcept
      {
        const auto *slider = SliderOfContainer(box);
        const auto *trackBox = slider ? BoxOfPart(box, slider->SliderTrackElement()) : nullptr;
        const auto *thumbBox = trackBox ? BoxOfPart(*trackBox, slider->SliderThumbElement()) : nullptr;
        auto track = thumbBox ? FragmentUnder(fragment, *trackBox) : null;
        auto thumb = track ? FragmentUnder(*track->Fragment, *thumbBox) : null;
        if (!thumb)
        {
          return;
        }
        auto &thumbRect = thumb->Fragment->BorderBoxRect;
        LayoutUnit offset {SliderThumbFraction(*slider)
                           * (track->Fragment->ContentBoxRect.Width() - thumbRect.Width())};
        thumbRect.Move(box.Style().IsLeftToRightDirection() ? offset : -offset, 0_lu);
      }

      /// @brief Whether @p box holds a text control's text.
      KRYS_NODISCARD bool IsTextControlInnerText(const ElementBox &box) const noexcept
      {
        const auto *element = _tree.GeneratingElement(box);
        const auto *control = element ? TextControlOf(dom::TreeTraversal::ShadowHost(*element)) : nullptr;
        return control && control->InnerTextElement().get() == element;
      }

      /// @brief Whether @p box is a control's the theme draws as a checkbox or a radio button.
      KRYS_NODISCARD bool IsThemedCheckable(const ElementBox &box) const noexcept
      {
        const auto *element = _tree.GeneratingElement(box);
        const auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
        auto appearance = box.Style().UsedAppearance();
        return !box.IsReplacedBox() && htmlElement && Is<HTMLInputElement>(*htmlElement)
               && (appearance == css::computed::Appearance::Checkbox
                   || appearance == css::computed::Appearance::Radio);
      }

      /// @brief Whether @p box is an `input`'s showing a button.
      KRYS_NODISCARD bool IsInputButton(const ElementBox &box) const noexcept
      {
        const auto *element = box.IsImplicitFlexBox() ? _tree.GeneratingElement(box) : nullptr;
        return element && Is<HTMLInputElement>(Downcast<HTMLElement>(*element));
      }

      /// @brief Whether @p box is a line high even with nothing in it, as the render tree has it: an editing
      /// host, a table cell in one, an `input` button, a file input, or what holds a text control's text.
      KRYS_NODISCARD bool HasLineIfEmpty(const ElementBox &box) const noexcept
      {
        const auto *element = _tree.GeneratingElement(box);
        return element
               && (element->IsRootEditableElement() || (box.IsTableCell() && element->HasEditableStyle())
                   || IsTextControlInnerText(box) || IsInputButton(box) || FileInputOf(element));
      }

      /// @brief The baseline of the line @p box would have if it weren't empty, from its border box's top,
      /// with
      /// @p contentTop above its content.
      KRYS_NODISCARD static LayoutUnit EmptyLineBaseline(const ElementBox &box,
                                                         LayoutUnit contentTop) noexcept
      {
        const auto &metrics = box.Style().MetricsOfPrimaryFont();
        auto ascent = InlineFormattingUtils::SnapToInt(metrics.Ascent, box);
        auto descent = InlineFormattingUtils::SnapToInt(metrics.Descent, box);
        auto over = box.GetWritingMode().IsLineInverted() ? descent : ascent;
        auto baseline = over + (box.FirstLineStyle().ComputedLineHeight() - (ascent + descent)) / 2;
        return LayoutUnit(InlineFormattingUtils::SnapToInt(contentTop.ToFloat() + baseline, box,
                                                           InlineFormattingUtils::SnapDirection::Floor));
      }

      /// @brief How high @p fragment's first line is, or its content if that's higher; or the fragment if it
      /// has no lines.
      KRYS_NODISCARD static LayoutUnit FirstLineHeight(const BoxFragment &fragment) noexcept
      {
        if (fragment.Lines.empty())
        {
          return fragment.BorderBoxRect.Height();
        }
        const auto &line = fragment.Lines.front();
        return std::max(line.LineBoxRect.Height(), line.ContentBottom - line.ContentTop);
      }

      /// @brief Centres @p input's text, or the container of its text and decorations, in its content box
      /// @p contentBox, in its fragment @p fragment. The container fills the content box if it's lower, and
      /// is no higher than the border box, @p borderBoxHeight high; text higher than that is cut to the
      /// content box. @p baseline becomes its text's, and @p firstBaseline
      /// and @p lastBaseline move with it.
      /// @see https://html.spec.whatwg.org/multipage/rendering.html#the-input-element-as-a-text-entry-widget
      void PlaceTextFieldContent(const ElementBox &box, const HTMLInputElement &input,
                                 const LayoutRect &contentBox, LayoutUnit borderBoxHeight,
                                 Maybe<LayoutUnit> percentageBasis, PlacedFloats &placedFloats,
                                 BoxFragment &fragment, Maybe<LayoutUnit> &baseline,
                                 Maybe<LayoutUnit> &firstBaseline, Maybe<LayoutUnit> &lastBaseline) noexcept
      {
        const auto *innerText = BoxOfPart(box, input.InnerTextElement().get());
        const auto *container = BoxOfPart(box, input.ContainerElement());
        const auto *content = container ? container : innerText;
        auto contentFragment = content ? FragmentUnder(fragment, *content) : null;
        if (!contentFragment)
        {
          baseline = null;
          return;
        }
        auto &laidOutContent = *contentFragment->Fragment;
        auto location = laidOutContent.BorderBoxRect.Location();
        auto layOutContainer = [&]
        {
          auto laidOut = LayoutBlockBox(*container, contentBox.Width(), percentageBasis, contentBox.X(),
                                        location.Y(), placedFloats);
          firstBaseline =
            laidOut.FirstBaseline ? Maybe<LayoutUnit>(location.Y() + *laidOut.FirstBaseline) : null;
          lastBaseline =
            laidOut.LastBaseline ? Maybe<LayoutUnit>(location.Y() + *laidOut.LastBaseline) : null;
          laidOutContent = krys::move(laidOut.Fragment);
        };
        auto contentHeight = laidOutContent.BorderBoxRect.Height();
        if (container)
        {
          auto text = innerText ? FragmentUnder(laidOutContent, *innerText) : null;
          if (text && text->Fragment->BorderBoxRect.Height() > borderBoxHeight)
          {
            _textControlPartHeights.insert_or_assign(innerText, contentBox.Height());
            if (const auto *innerBlock = BoxOfPart(box, input.InnerBlockElement()))
            {
              _textControlPartHeights.insert_or_assign(innerBlock, contentBox.Height());
            }
            layOutContainer();
            contentHeight = laidOutContent.BorderBoxRect.Height();
          }
          auto usedHeight =
            contentHeight > borderBoxHeight ? borderBoxHeight : std::max(contentHeight, contentBox.Height());
          if (usedHeight != contentHeight)
          {
            _textControlPartHeights.insert_or_assign(container, usedHeight);
            layOutContainer();
            contentHeight = usedHeight;
          }
          _textControlPartHeights.clear();
        }
        else
        {
          contentHeight = FirstLineHeight(laidOutContent);
        }
        if (contentHeight != contentBox.Height())
        {
          auto offset = contentBox.Height() / 2 - contentHeight / 2;
          laidOutContent.BorderBoxRect.Move(0_lu, offset);
          if (firstBaseline)
          {
            *firstBaseline += offset;
          }
          if (lastBaseline)
          {
            *lastBaseline += offset;
          }
        }

        // Its text's baseline, rounded down in each box it's in, as the render tree rounds it.
        baseline = null;
        if (!innerText)
        {
          return;
        }
        auto textBaseline = _innerTextBaselines.at(innerText).value_or(0_lu);
        if (auto text = FragmentUnder(fragment, *innerText))
        {
          textBaseline = std::min(textBaseline, text->Fragment->BorderBoxRect.Height());
        }
        for (const auto *current = innerText; current != &box; current = &current->Parent())
        {
          auto currentFragment = FragmentUnder(fragment, *current);
          textBaseline = LayoutUnit(InlineFormattingUtils::SnapToInt(
            (currentFragment->Fragment->BorderBoxRect.Y() + textBaseline).ToFloat(), box,
            InlineFormattingUtils::SnapDirection::Floor));
        }
        baseline = textBaseline;
      }

      /// @brief Places @p placeholder over the text it stands in for in @p control, whose fragment is
      /// @p fragment: at a `textarea`'s content box @p contentBox's top left, or in a text field, at the
      /// start of its text and centred on it.
      void PlacePlaceholder(const ElementBox &box, const HTMLTextFormControlElement &control,
                            const LayoutRect &contentBox, LaidOutBlockBox &placeholder,
                            BoxFragment &fragment) noexcept
      {
        auto &rect = placeholder.Fragment.BorderBoxRect;
        rect.SetLocation(contentBox.Location());
        const auto *innerText = BoxOfPart(box, control.InnerTextElement().get());
        auto text = innerText ? FragmentUnder(fragment, *innerText) : null;
        if (!text || !IsSingleLineTextControl(control))
        {
          return;
        }
        rect.SetLocation(text->Offset);
        rect.Move(0_lu,
                  text->Fragment->BorderBoxRect.Height() / 2 - FirstLineHeight(placeholder.Fragment) / 2);
      }

      /// @brief Whether @p box is a multi-column container: a block container with a column count or width,
      /// as the render tree makes columns for (not for one with no children, or a pseudo-element's).
      /// @see https://drafts.csswg.org/css-multicol-1/#multi-column-container
      KRYS_NODISCARD bool IsBlockLayoutMulticol(const ElementBox &box) const noexcept
      {
        return box.IsBlockContainer() && !box.IsFlexBox() && !box.IsGridFormattingContext()
               && !box.IsTableBox() && !box.IsMathBox() && box.FirstChild()
               && !Is<PseudoElement>(_tree.GeneratingElement(box))
               && css::computed::SpecifiesColumns(box.Style());
      }

      /// @brief The multi-column container whose columns @p box spans, if it's a spanner: a block-level box
      /// in normal flow with `column-span: all`, in the container's block formatting context, with no
      /// containing block for fixed boxes between them.
      /// @see https://drafts.csswg.org/css-multicol-1/#column-span
      KRYS_NODISCARD const ElementBox *SpannedMulticol(const ElementBox &box) const noexcept
      {
        if (box.Style().ColumnSpan() != css::computed::ColumnSpan::All
            || box.IsFloatingOrOutOfFlowPositioned() || !box.IsBlockLevelBox() || box.IsInlineLevelBox()
            || box.IsRenderedLegend())
        {
          return nullptr;
        }
        for (const auto *current = &box.Parent(); !Is<InitialContainingBlock>(*current);
             current = &current->Parent())
        {
          if (IsBlockLayoutMulticol(*current))
          {
            return current;
          }
          if (current->IsContainingBlockForFixedPosition())
          {
            return nullptr;
          }
          // Inline boxes between hold it as a block inside them.
          if (current->IsInlineBox())
          {
            continue;
          }
          if (!current->IsBlockContainer() || current->IsInlineLevelBox()
              || IsBlockFormattingContextRoot(*current) || current->IsFloatingOrOutOfFlowPositioned()
              || current->IsFlexItem() || current->IsGridItem() || current->IsTableCell()
              || current->IsTableCaption() || IsMonolithic(*current, _tree.GeneratingElement(*current)))
          {
            return nullptr;
          }
        }
        return nullptr;
      }

      /// @brief Whether the last of what's in @p box spans its columns.
      KRYS_NODISCARD bool EndsWithAnySpanner(const ElementBox &box) const noexcept
      {
        if (!IsBlockLayoutMulticol(box))
        {
          return false;
        }
        List<const ElementBox *> spanners;
        CollectColumnSpanners(box, box, spanners);
        return !spanners.empty() && EndsWithSpanner(box, *spanners.back());
      }

      /// @brief Collects the spanners of the multi-column container @p multicol under @p box, in tree order.
      void CollectColumnSpanners(const ElementBox &multicol, const ElementBox &box,
                                 List<const ElementBox *> &spanners) const noexcept
      {
        for (const auto *child = box.FirstChild(); child; child = child->NextSibling())
        {
          const auto *element = DynamicDowncast<ElementBox>(*child);
          if (!element)
          {
            continue;
          }
          if (SpannedMulticol(*element) == &multicol)
          {
            spanners.push_back(element);
            continue;
          }
          CollectColumnSpanners(multicol, *element, spanners);
        }
      }

      /// @brief Lays out the multi-column container @p box, its content box @p usedWidth wide, with @p
      /// layout, once per column height its balancing tries, as the render tree's does: its columns as many
      /// and as wide as fit, and its flow paginated into them. Stops if its auto scrollbars change, which
      /// @p scrollbarsChanged tells, for it to be laid out afresh with them.
      /// @see https://drafts.csswg.org/css-multicol-1/#pseudo-algorithm
      template <typename TLayout>
      KRYS_NODISCARD LaidOutBlockBox LayoutMulticolBox(const ElementBox &box, LayoutUnit usedWidth,
                                                       Maybe<LayoutUnit> definiteHeight,
                                                       Maybe<LayoutUnit> maxHeight,
                                                       const BlockLayoutBoxEdges &edges,
                                                       const TLayout &layout,
                                                       bool &scrollbarsChanged) noexcept
      {
        const auto &style = box.Style();
        // A normal gap is 1em.
        const auto &gap = style.ColumnGap();
        auto columnGap = gap.IsNormal()
                           ? LayoutUnit(style.GetFontDescription().ComputedSize)
                           : css::ToUsedKeywordsAsZero<LayoutUnit>(gap, usedWidth, style.UsedZoomForLength());
        const auto &columnCount = style.ColumnCount();
        const auto &columnWidth = style.ColumnWidth();
        auto columnWidthLength = columnWidth.TryLength();
        auto specifiedWidth = std::max(
          1_lu,
          columnWidthLength ? css::ToUsed<LayoutUnit>(*columnWidthLength, style.UsedZoomForLength()) : 0_lu);
        auto columnCountValue = columnCount.TryValue();
        auto specifiedCount =
          std::max<uint32>(1, columnCountValue ? static_cast<uint32>(columnCountValue->Value) : 1);
        auto count = specifiedCount;
        auto width = usedWidth;
        if (columnWidth.IsAuto())
        {
          width = std::max(0_lu, (usedWidth - ((count - 1) * columnGap)) / count);
        }
        else
        {
          auto fitting = ((usedWidth + columnGap) / (specifiedWidth + columnGap)).ToUnsigned();
          count = columnCount.IsAuto() ? std::max<uint32>(1, fitting)
                                       : std::max<uint32>(std::min(specifiedCount, fitting), 1);
          width = ((usedWidth + columnGap) / count) - columnGap;
        }
        // A column set for the content before its first spanner, if any comes before it, and one after each.
        List<const ElementBox *> spanners;
        CollectColumnSpanners(box, box, spanners);
        if (spanners.empty() || box.FirstChild() != spanners.front())
        {
          spanners.insert(spanners.begin(), nullptr);
        }
        // In the column of another, its columns end where that does, and more go on in the next.
        // @see https://drafts.csswg.org/css-multicol-1/#pagination-and-overflow-outside-multicol
        auto contentTop = edges.Border.Top + edges.Scrollbar.Top + edges.Padding.Top;
        auto *outer = PaginatingColumnsAround(box);
        auto roomBelow = [this, outer, &box, contentTop](LayoutUnit top) -> Maybe<LayoutUnit>
        {
          auto offset = OuterFlowOffset(*outer, box, contentTop + top);
          return outer->Flow.HasColumnHeightAt(offset)
                   ? Maybe<LayoutUnit>(outer->Flow.EndOfColumnAt(offset) - offset)
                   : null;
        };
        auto columnFlow = ColumnFlow(count, spanners.size(), definiteHeight.value_or(0_lu), maxHeight,
                                     style.ColumnFill() == css::computed::ColumnFill::Balance,
                                     outer ? ColumnFlow::RoomBelow(roomBelow) : ColumnFlow::RoomBelow {});
        auto columns = BlockLayoutColumns {&box,      contentTop,           width,
                                           columnGap, krys::move(spanners), krys::move(columnFlow)};
        columns.Outer = outer;
        columns.NeededRoom.resize(columns.Spanners.size());
        // Only the last pass counts for those.
        auto outerPosition = outer ? outer->Flow.CurrentPosition() : ColumnFlow::Position {};
        auto outerBreaks = outer ? outer->Flow.Breaks() : List<ColumnFlow::Break> {};
        auto *previous = std::exchange(_columns, &columns);
        auto laidOut = LaidOutBlockBox {};
        do
        {
          if (outer)
          {
            outer->Flow.GoBackTo(outerPosition);
            outer->Flow.RestoreBreaks(outerBreaks);
          }
          columns.NeedsAnotherPass = false;
          columns.Placements = {};
          columns.Flow.BeginPass();
          auto start = columns.Flow.CurrentPosition();
          laidOut = layout();
          while (columns.Flow.IsRestarting() && !columns.ScrollbarsChanged)
          {
            columns.Flow.GoBackTo(start);
            laidOut = layout();
          }
          ++columns.PassCount;
        } while (columns.NeedsAnotherPass);
        scrollbarsChanged = columns.ScrollbarsChanged;
        _columns = previous;
        return laidOut;
      }

      /// @brief Where @p top in the border box of @p box, a multi-column container in the flow of @p outer,
      /// is in that.
      KRYS_NODISCARD LayoutUnit OuterFlowOffset(BlockLayoutColumns &outer, const ElementBox &box,
                                                LayoutUnit top) noexcept
      {
        auto *inner = std::exchange(_columns, &outer);
        auto offset = FlowTopOf(box) + top;
        _columns = inner;
        return offset;
      }

      /// @brief A multi-column container's columns and spanners: how high they are together, with the last
      /// margins, and their baselines from its border box's top.
      struct ColumnSetsLayout
      {
        LayoutUnit Height;
        ColumnPlacements::Baselines Baselines;
      };

      /// @brief Lays out the column sets and spanners of the multi-column container @p box, whose flow is
      /// @p flowHeight high, in @p fragment: one after the other in its content box (@p usedWidth wide, at
      /// @p contentLeft and @p contentTop), each set as high as its columns, with what they have of the flow.
      /// Null if balancing takes another layout of the flow, in columns of another height.
      KRYS_NODISCARD Maybe<ColumnSetsLayout> LayoutColumnSets(const ElementBox &box, LayoutUnit usedWidth,
                                                              Maybe<LayoutUnit> percentageBasis,
                                                              LayoutUnit contentLeft, LayoutUnit contentTop,
                                                              LayoutUnit flowHeight,
                                                              BoxFragment &fragment) noexcept
      {
        auto &columns = *_columns;
        columns.Flow.EndFlow(flowHeight);
        fragment.ColumnWidth = columns.ColumnWidth;
        fragment.ColumnGap = columns.ColumnGap;
        fragment.ColumnSets.clear();
        // A spanner is laid out where the multi-column container's floats aren't, in its own block formatting
        // context.
        PlacedFloats spannerFloats(box);
        // In another's columns, what doesn't fit in one of those goes to the next: returns where @p top in
        // the content box moves to for something @p needed high.
        auto placeInOuter = [&](LayoutUnit top, LayoutUnit needed, BreakAppeal appeal)
        {
          if (!columns.Outer || needed <= 0)
          {
            return top;
          }
          auto offset = OuterFlowOffset(*columns.Outer, box, contentTop + top);
          return top + columns.Outer->Flow.TryPlace(offset, needed, appeal) - offset;
        };
        List<Maybe<BoxFragment>> spanners;
        List<ColumnPlacements::Baselines> spannerBaselines;
        auto height = 0_lu;
        auto pendingMargins = AdjoiningMargins {};
        auto hasContentBefore = false;
        const ElementBox *lastSpanner = nullptr;
        // Before the first thing in the container, or after the last, it's the container that breaks.
        auto forceOuterBreak = [&]
        {
          auto offset = columns.Outer ? OuterFlowOffset(*columns.Outer, box, contentTop + height) : 0_lu;
          auto next = columns.Outer ? columns.Outer->Flow.ForceBreak(offset) : Maybe<LayoutUnit> {};
          if (next)
          {
            height += *next - offset;
            pendingMargins = {};
          }
        };
        for (size_t index = 0; index < columns.Spanners.size(); ++index)
        {
          auto &spannerFragment = spanners.emplace_back();
          if (const auto *spanner = columns.Spanners[index])
          {
            if (hasContentBefore
                && std::max(BreakBefore(*spanner), lastSpanner ? BreakAfter(*lastSpanner) : ColumnBreak::Auto)
                     == ColumnBreak::Force)
            {
              forceOuterBreak();
            }
            auto estimated = pendingMargins;
            estimated.Add(ResolveBlockLayoutBoxEdges(*spanner, usedWidth).Margin.Top);
            auto spannerTop = contentTop + height + estimated.Collapsed();
            auto trimAround =
              std::exchange(_textBoxTrim, SpannerTextBoxTrim(box, *spanner, !hasContentBefore));
            auto laidOut = LaidOutBlockBox {};
            if (columns.Outer)
            {
              // In another's columns, those can break it.
              auto *inner = std::exchange(_columns, columns.Outer);
              auto flowTop = FlowTopOf(box);
              auto undo = [&, lineClamp = _lineClamp, textBoxTrim = _textBoxTrim]
              {
                _lineClamp = lineClamp;
                _textBoxTrim = textBoxTrim;
              };
              laidOut = LayoutInColumns(
                _columns->Flow, *spanner, usedWidth, flowTop, spannerTop,
                hasContentBefore ? BreakAppeal::Allowed : BreakAppeal::LastResort,
                [&](LayoutUnit top)
                {
                  _columns->DetachedTops.insert_or_assign(spanner, flowTop + top);
                  return LayoutBlockBox(*spanner, usedWidth, percentageBasis, contentLeft, top,
                                        spannerFloats);
                },
                undo);
              _columns->DetachedTops.erase(spanner);
              _columns = inner;
              spannerTop = laidOut.Fragment.BorderBoxRect.Y();
            }
            else
            {
              laidOut =
                LayoutBlockBox(*spanner, usedWidth, percentageBasis, contentLeft, spannerTop, spannerFloats);
            }
            _textBoxTrim = trimAround;
            if (_textBoxTrim)
            {
              _textBoxTrim->TrimsFirstFormattedLine = false;
            }
            auto margins = pendingMargins;
            margins.Add(laidOut.TopMargins);
            if (!columns.Outer)
            {
              spannerTop = contentTop + height + margins.Collapsed();
            }
            const auto &rect = laidOut.Fragment.BorderBoxRect;
            // A spanner establishes a formatting context, so margins don't collapse through it.
            height = spannerTop - contentTop + rect.Height();
            pendingMargins = laidOut.BottomMargins;
            auto spannerLeft = contentLeft + laidOut.Margin.Left;
            _layoutState->EnsureGeometryForBox(*spanner).SetTopLeft({spannerLeft, spannerTop});
            auto position = LayoutPoint(spannerLeft, spannerTop);
            position.Move(RelativePositionOffset(*spanner, usedWidth, null));
            laidOut.Fragment.BorderBoxRect = LayoutRect(position, rect.Size());
            laidOut.Fragment.IsColumnSpanner = true;
            auto fromContainer = [&](Maybe<LayoutUnit> baseline)
            {
              return baseline ? Maybe<LayoutUnit>(spannerTop + *baseline) : null;
            };
            auto isScrolled = BlockLayoutBlockOverflow(spanner->Style()) != css::computed::Overflow::Visible;
            spannerBaselines.push_back(
              {fromContainer(laidOut.FirstBaseline), fromContainer(laidOut.LastBaseline),
               isScrolled ? height + contentTop + laidOut.Margin.Bottom : fromContainer(laidOut.Baseline)});
            spannerFragment = krys::move(laidOut.Fragment);
            hasContentBefore = true;
            lastSpanner = spanner;
          }
          const auto &flowSet = columns.Flow.Sets()[index];
          if (flowSet.FlowBottom > flowSet.FlowTop)
          {
            if (lastSpanner && BreakAfter(*lastSpanner) == ColumnBreak::Force)
            {
              forceOuterBreak();
            }
            hasContentBefore = true;
            lastSpanner = nullptr;
          }
          // A set with no height has margins collapse through it.
          columns.Flow.PlaceSet(index,
                                placeInOuter(height + pendingMargins.Collapsed(), columns.NeededRoom[index],
                                             index ? BreakAppeal::Allowed : BreakAppeal::LastResort));
          const auto &set = columns.Flow.Sets()[index];
          auto lastRowHeight = columns.Flow.LastRowHeight(index);
          if (set.ColumnHeight)
          {
            height = set.Top + lastRowHeight;
            pendingMargins = {};
          }
          for (const auto &row : set.FullRows)
          {
            fragment.ColumnSets.push_back(
              {contentTop + row.Top, row.ColumnHeight, set.ColumnsPerRow, set.ColumnsPerRow});
          }
          auto columnsInLastRow = set.ColumnCount() - set.ColumnsBeforeLastRow();
          fragment.ColumnSets.push_back({contentTop + set.Top, lastRowHeight, columnsInLastRow,
                                         columnsInLastRow, index + 1 == columns.Spanners.size()});
        }
        // There's a limit in case balancing never ends.
        constexpr auto MaximumPassCount = 100u;
        // Where the first thing in a set has no room in the rest of the outer column, the set goes to the
        // next.
        for (size_t index = 0; columns.Outer && index < columns.NeededRoom.size(); ++index)
        {
          auto rowTop = columns.Flow.Sets()[index].ColumnByIndex(0).RowTop;
          auto offset = OuterFlowOffset(*columns.Outer, box, contentTop + rowTop);
          auto needed = columns.Flow.NeededByFirstColumn(index).value_or(0_lu);
          if (needed > columns.NeededRoom[index] && columns.Outer->Flow.HasColumnHeightAt(offset)
              && needed > columns.Outer->Flow.EndOfColumnAt(offset) - offset
              && !columns.Outer->Flow.IsAtColumnTop(offset) && columns.PassCount < MaximumPassCount)
          {
            columns.NeededRoom[index] = needed;
            columns.NeedsAnotherPass = true;
          }
        }
        if (columns.NeedsAnotherPass)
        {
          return null;
        }
        if (columns.PassCount < MaximumPassCount && columns.Flow.EndPass())
        {
          columns.NeedsAnotherPass = true;
          return null;
        }
        if (columns.Outer && columns.Outer->Flow.IsRestarting())
        {
          return ColumnSetsLayout {height, {}};
        }

        auto columnStep = columns.ColumnWidth + columns.ColumnGap;
        if (!box.Style().GetWritingMode().IsLogicalLeftInlineStart())
        {
          columnStep = -columnStep;
        }
        auto isMonolithic = [&](const Box &content)
        {
          const auto *element = DynamicDowncast<ElementBox>(content);
          return !element || element->IsRenderedLegend() || element->IsListMarkerBox()
                 || IsMonolithic(*element, _tree.GeneratingElement(*element));
        };
        auto builder =
          ColumnFragmentBuilder(columns.Flow, columns.Placements, contentTop, columnStep, isMonolithic,
                                [&](const BoxFragment &broken) { return BrokenBoxOverflow(broken); });
        builder.Build(fragment, krys::move(spanners));
        auto baselines = builder.ColumnBaselines();
        for (const auto &added : spannerBaselines)
        {
          auto highest = [](Maybe<LayoutUnit> &baseline, Maybe<LayoutUnit> other)
          {
            baseline = baseline && other ? Maybe<LayoutUnit>(std::min(*baseline, *other))
                       : baseline        ? baseline
                                         : other;
          };
          auto lowest = [](Maybe<LayoutUnit> &baseline, Maybe<LayoutUnit> other)
          {
            baseline = baseline && other ? Maybe<LayoutUnit>(std::max(*baseline, *other))
                       : baseline        ? baseline
                                         : other;
          };
          highest(baselines.First, added.First);
          lowest(baselines.Last, added.Last);
          lowest(baselines.Inline, added.Inline);
        }
        return ColumnSetsLayout {height + pendingMargins.Collapsed(), baselines};
      }

      /// @brief The multi-column container whose flow the content of @p box is in, if it's in it through
      /// block containers in normal flow that columns can break in.
      KRYS_NODISCARD BlockLayoutColumns *PaginatingColumns(const ElementBox &box) const noexcept
      {
        return PaginatingColumns(box, IsBlockLayoutMulticol(box));
      }

      /// @brief `PaginatingColumns`, or if @p isMulticol the one whose flow @p box, a multi-column container,
      /// is in itself.
      KRYS_NODISCARD BlockLayoutColumns *PaginatingColumnsAround(const ElementBox &box) const noexcept
      {
        return PaginatingColumns(box, false);
      }

      KRYS_NODISCARD BlockLayoutColumns *PaginatingColumns(const ElementBox &box,
                                                           bool isMulticol) const noexcept
      {
        if (!_columns)
        {
          return nullptr;
        }
        for (const auto *current = &box; current != _columns->Container; current = &current->Parent())
        {
          // A block inside an inline box is laid out as a block child of its container.
          if (current->IsInlineBox())
          {
            continue;
          }
          if (_columns->DetachedTops.contains(current))
          {
            // What contains it is in the flow.
            return (current == &box ? isMulticol : IsBlockLayoutMulticol(*current))
                       || IsMonolithic(*current, _tree.GeneratingElement(*current))
                     ? nullptr
                     : _columns;
          }
          if (Is<InitialContainingBlock>(*current)
              || (!current->IsBlockContainer() && !current->IsFlexBox() && !current->IsGridFormattingContext()
                  && !IsBlockLayoutTable(*current) && !current->IsTableHeader() && !current->IsTableBody()
                  && !current->IsTableFooter() && !current->IsTableRow())
              || current->IsOutOfFlowPositioned()
              || ((current->IsFloatingPositioned() || current->IsFlexItem() || current->IsGridItem()
                   || current->IsTableCell() || current->IsTableCaption())
                  && !std::ranges::contains(_columns->ParallelBoxes, current))
              || current->IsInlineLevelBox()
              || (current == &box ? isMulticol : IsBlockLayoutMulticol(*current))
              || IsMonolithic(*current, _tree.GeneratingElement(*current))
              || (current->Style().ColumnSpan() == css::computed::ColumnSpan::All
                  && SpannedMulticol(*current) == _columns->Container))
          {
            return nullptr;
          }
        }
        return _columns;
      }

      /// @brief Where @p box's border box's top is in the column flow it's in, from the flow's start.
      KRYS_NODISCARD LayoutUnit FlowTopOf(const ElementBox &box) const noexcept
      {
        auto offset = 0_lu;
        for (const auto *current = &box; current != _columns->Container; current = &current->Parent())
        {
          if (auto top = _columns->DetachedTops.find(current); top != _columns->DetachedTops.end())
          {
            return offset + top->second;
          }
          // A block inside an inline box is placed from its container while it's laid out.
          if (!current->IsInlineBox())
          {
            offset += BoxGeometry::BorderBoxTopLeft(_layoutState->GeometryForBox(*current)).Y();
          }
        }
        return offset - _columns->ContentTop;
      }

      /// @brief Whether @p table, a `<table>` in quirks mode, has nothing to show, so that it's 0 high, with
      /// no borders.
      /// @see https://quirks.spec.whatwg.org/#the-collapsing-table-quirk
      KRYS_NODISCARD bool CollapsesInQuirksMode(const ElementBox &table, const TableGrid &grid) const noexcept
      {
        if (!_tree.GetDocument().InQuirksMode() || !grid.RowGroups.empty() || !grid.Captions.empty()
            || std::ranges::any_of(grid.Columns, &TableGridColumn::IsGroupWithColumns))
        {
          return false;
        }
        const auto *element = _tree.GeneratingElement(table);
        const auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
        return htmlElement && Is<HTMLTableElement>(*htmlElement);
      }

      /// @brief @p table's margins, borders and padding, without the borders it hasn't when it collapses in
      /// quirks mode.
      KRYS_NODISCARD BlockLayoutBoxEdges
        UsedTableBoxEdges(const ElementBox &table, const TableGrid &grid, LayoutUnit containingBlockWidth,
                          const Maybe<TableCollapsedBorders> &collapsed) const noexcept
      {
        auto edges = TableBoxEdges(table, containingBlockWidth, collapsed);
        if (CollapsesInQuirksMode(table, grid))
        {
          edges.Border = {};
        }
        return edges;
      }

      /// @brief The margins, borders and padding of @p item, a flex or grid item in a container @p width
      /// wide: a table's are the ones it's laid out with, which can be collapsed.
      KRYS_NODISCARD BlockLayoutBoxEdges ItemBoxEdges(const ElementBox &item, LayoutUnit width) const noexcept
      {
        if (item.Style().Display() != css::computed::Display::Table)
        {
          return ResolveBlockLayoutBoxEdges(item, width);
        }
        auto grid = BuildTableGrid(_tree, item);
        return UsedTableBoxEdges(item, grid, width, ResolveTableCollapsedBorders(item, grid));
      }

      /// @brief Whether @p cell, a `<td>` or `<th>` in quirks mode with a `nowrap` attribute, is at least as
      /// wide as its fixed width.
      /// @see https://quirks.spec.whatwg.org/#the-table-cell-nowrap-minimum-width-calculation-quirk
      KRYS_NODISCARD bool IsNowrapCellInQuirksMode(const ElementBox &cell) const noexcept
      {
        const auto *element = _tree.GetDocument().InQuirksMode() ? _tree.GeneratingElement(cell) : nullptr;
        const auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
        return htmlElement && Is<HTMLTableCellElement>(*htmlElement) && element->HasAttribute(u8"nowrap");
      }

      /// @brief A table's column widths and its own, as an automatic table layout measures them, as the
      /// render tree's does: each column as wide as its widest cell needs at least and would take at most,
      /// asking for the largest fixed width or percentage of its cells.
      /// @see https://www.w3.org/TR/CSS2/tables.html#auto-table-layout
      KRYS_NODISCARD TableWidths TableIntrinsicWidths(const ElementBox &table, const TableGrid &grid) noexcept
      {
        const auto &style = table.Style();
        if (css::computed::IsFixedTableLayout(style))
        {
          return FixedTableIntrinsicWidths(table, grid);
        }
        auto widths = TableWidths {};
        widths.Columns.resize(grid.ColumnCount);
        auto spacing = TableBorderSpacing(style).Width();

        struct SpanningCell
        {
          const TableGridCell *Cell;
          float Minimum;
          float Maximum;
          TableCellWidth Width;
        };

        List<SpanningCell> spanningCells;
        auto collapsed = ResolveTableCollapsedBorders(table, grid);

        // A column or column group with no columns asks for its width, or its column group's, and its minimum
        // width, for each column it spans. Those no cell ends between share an effective column, which asks
        // for theirs together.
        struct EffectiveColumnWidth
        {
          float Minimum {0};
          float Fixed {0};
          float Percent {0};
          size_t FixedCount {0};
          size_t PercentCount {0};
        };

        List<EffectiveColumnWidth> columnWidths(grid.ColumnCount);
        const Box *columnGroup = nullptr;
        size_t realColumn = 0;
        for (const auto &entry : grid.Columns)
        {
          if (entry.IsGroupWithColumns)
          {
            columnGroup = entry.Box;
            continue;
          }
          auto columnWidth = TableWidthOf(*entry.Box);
          if (columnWidth.IsCalculated || columnWidth.Type == TableColumnWidthType::Auto)
          {
            columnWidth = columnGroup ? TableWidthOf(*columnGroup) : TableCellWidth {};
          }
          auto minimum =
            BlockLayoutContentSize(BlockLayoutFlowMinWidth(*entry.Box), null, 0_lu, entry.Box->Style())
              .value_or(0_lu)
              .ToFloat();
          for (auto end = realColumn + entry.Span; realColumn < end; ++realColumn)
          {
            auto effectiveColumn = TableEffectiveColumnOf(grid, realColumn);
            if (effectiveColumn >= grid.ColumnCount)
            {
              continue;
            }
            auto &asked = columnWidths[effectiveColumn];
            asked.Minimum += minimum;
            if (columnWidth.Type == TableColumnWidthType::Fixed)
            {
              asked.Fixed += columnWidth.Value;
              ++asked.FixedCount;
            }
            else if (columnWidth.Type == TableColumnWidthType::Percent)
            {
              asked.Percent += columnWidth.Value;
              ++asked.PercentCount;
            }
          }
          // The last column in a column group ends it.
          if (!entry.IsGroup && !entry.HasNextSibling)
          {
            columnGroup = nullptr;
          }
        }
        for (size_t index = 0; index < grid.ColumnCount; ++index)
        {
          const auto &asked = columnWidths[index];
          auto &column = widths.Columns[index];
          auto span = TableEffectiveColumnSpan(grid, index);
          column.CellMinimum = asked.Minimum;
          // Auto columns among them can still grow.
          column.CellMaximum = asked.Fixed;
          if (asked.FixedCount == span && asked.Fixed > 0)
          {
            column.CellType = TableColumnWidthType::Fixed;
            column.CellWidth = asked.Fixed;
          }
          else if (asked.PercentCount == span && asked.Percent > 0)
          {
            widths.HasPercent = true;
            column.CellType = TableColumnWidthType::Percent;
            column.CellWidth = asked.Percent;
          }
        }

        for (size_t group = 0; group < grid.RowGroups.size(); ++group)
        {
          const auto &rowGroup = grid.RowGroups[group];
          for (size_t index = 0; index < rowGroup.Cells.size(); ++index)
          {
            const auto &cell = rowGroup.Cells[index];
            const auto &cellStyle = cell.Box->Style();
            auto &column = widths.Columns[cell.Column];
            auto edges = TableCellBoxEdges(*cell.Box, 0_lu, collapsed, group, index);
            // A cell's scrollbars widen its column, as the render tree has it, rather than take room from a
            // width it's given.
            edges.Scrollbar = ScrollbarSpace(*cell.Box);
            const auto &cellPadding = edges.Padding;
            auto hasPadding = cellPadding.Top || cellPadding.Right || cellPadding.Bottom || cellPadding.Left;
            if (cell.Box->FirstChild() || css::computed::HasBorder(cellStyle) || hasPadding
                || css::computed::HasBackground(cellStyle))
            {
              column.EmptyCellsOnly = false;
            }
            auto content = ContentIntrinsicWidths(*cell.Box);
            auto borderAndPadding = edges.HorizontalBorderAndPadding();
            auto width = TableCellSpecifiedWidth(grid, cell, borderAndPadding);
            const auto &ownWidth = BlockLayoutFlowWidth(*cell.Box);
            // A fixed width is a cell's maximum, if not less than its minimum, as the render tree has it.
            if (width.Type == TableColumnWidthType::Fixed && width.Value > 0)
            {
              auto contentWidth = LayoutUnit(width.Value);
              if (cellStyle.BoxSizing() == css::computed::BoxSizing::BorderBox)
              {
                contentWidth = std::max(0_lu, contentWidth - borderAndPadding);
              }
              if (!ownWidth.IsAuto() && IsNowrapCellInQuirksMode(*cell.Box))
              {
                content.Minimum = std::max(content.Minimum, contentWidth);
              }
              content.Maximum = std::max(content.Minimum, contentWidth);
            }
            else if (ownWidth.IsMinContent())
            {
              content.Maximum = content.Minimum;
            }
            else if (ownWidth.IsMaxContent())
            {
              content.Minimum = content.Maximum;
            }
            // Its maximum width limits its minimum too, as in other browsers, so that a cell can be narrower
            // than its content.
            content = LimitIntrinsicWidths(
              *cell.Box, content, BlockLayoutFlowMinWidth(*cell.Box), BlockLayoutFlowMaxWidth(*cell.Box),
              [&](const auto &size, Maybe<LayoutUnit> basis)
              {
                return BlockLayoutSizeLessScrollbars(size, basis, borderAndPadding,
                                                     edges.Scrollbar.Left + edges.Scrollbar.Right, cellStyle);
              });
            if (cell.ColSpanAttribute != 1)
            {
              // Spanning cells get their share once the others have theirs, but a cell starting in a column
              // makes it at least 1px wide if it has any width.
              auto maximum = (content.Maximum + borderAndPadding).ToFloat();
              column.CellMinimum = std::max(column.CellMinimum, maximum ? 1.f : 0.f);
              spanningCells.push_back(
                {&cell, (content.Minimum + borderAndPadding).ToFloat(), maximum, width});
              continue;
            }
            column.CellMinimum =
              std::max(column.CellMinimum, (content.Minimum + borderAndPadding).CeilToFloat());
            column.CellMaximum =
              std::max(column.CellMaximum, (content.Maximum + borderAndPadding).CeilToFloat());

            if (width.Type == TableColumnWidthType::Fixed && width.Value > 0)
            {
              // Its border box width, which a fixed width larger than the others' sets.
              auto borderBoxWidth = width.Value;
              if (cellStyle.BoxSizing() != css::computed::BoxSizing::BorderBox)
              {
                borderBoxWidth += borderAndPadding.ToFloat();
              }
              // A percentage from another cell wins.
              if (column.CellType == TableColumnWidthType::Auto
                  || (column.CellType == TableColumnWidthType::Fixed && borderBoxWidth > column.CellWidth))
              {
                column.CellType = TableColumnWidthType::Fixed;
                column.CellWidth = borderBoxWidth;
              }
            }
            else if (width.Type == TableColumnWidthType::Percent)
            {
              widths.HasPercent = true;
              if (width.Value > 0
                  && (column.CellType != TableColumnWidthType::Percent || width.Value > column.CellWidth))
              {
                column.CellType = TableColumnWidthType::Percent;
                column.CellWidth = width.Value;
              }
            }
            else if (width.IsCalculated)
            {
              column.CellType = TableColumnWidthType::Auto;
            }
          }
        }
        for (auto &column : widths.Columns)
        {
          column.CellMaximum = std::max(column.CellMaximum, column.CellMinimum);
          column.Minimum = column.CellMinimum;
          column.Maximum = column.CellMaximum;
          column.Type = column.CellType;
          column.Width = column.CellWidth;
        }

        // Spanning cells by column, then the fewest columns first; of those spanning as many, the last first.
        std::ranges::stable_sort(spanningCells, {},
                                 [](const SpanningCell &cell) { return cell.Cell->Column; });
        List<SpanningCell> orderedSpanningCells;
        for (const auto &cell : spanningCells)
        {
          auto position =
            std::ranges::find_if(orderedSpanningCells, [&](const SpanningCell &other)
                                 { return cell.Cell->ColSpanAttribute <= other.Cell->ColSpanAttribute; });
          orderedSpanningCells.insert(position, cell);
        }
        auto spanningMaximum = 0.f;
        for (const auto &cell : orderedSpanningCells)
        {
          spanningMaximum = std::max(
            spanningMaximum, AddSpanningTableCellWidths(widths.Columns, *cell.Cell, cell.Width, cell.Minimum,
                                                        cell.Maximum, spacing.ToFloat()));
        }

        // The table's widths add up its columns'. Percentage columns would make it wide enough for each to
        // have its share, and the others the rest.
        auto minimum = 0_lu;
        auto maximum = 0_lu;
        auto maximumForPercent = 0.f;
        auto maximumForNonPercent = 0.f;
        auto remainingPercent = 100.f;
        constexpr auto tableMaximumWidth = 1'000'000.f;
        for (auto &column : widths.Columns)
        {
          minimum += LayoutUnit(column.Minimum);
          maximum += LayoutUnit(column.Maximum);
          if (column.Type == TableColumnWidthType::Percent)
          {
            auto percent = std::min(column.Width, remainingPercent);
            maximumForPercent =
              std::max(maximumForPercent, percent > 0 ? column.Maximum * 100 / percent : tableMaximumWidth);
            remainingPercent -= percent;
          }
          else
          {
            maximumForNonPercent += column.Maximum;
          }
        }
        if (maximumForNonPercent > 0)
        {
          maximumForNonPercent =
            remainingPercent > 0 ? maximumForNonPercent * 100 / remainingPercent : tableMaximumWidth;
        }
        widths.ScaledWidth = std::min(LayoutUnit(tableMaximumWidth),
                                      LayoutUnit(std::max(maximumForPercent, maximumForNonPercent)));
        // A table in a cell isn't scaled: the outer table's columns are; nor in a flex or grid container, as
        // the render tree has it.
        auto isInTableCell = false;
        for (const auto *ancestor = &table; !ancestor->IsInitialContainingBlock();
             ancestor = &ancestor->Parent())
        {
          if (ancestor != &table
              && (ancestor->IsTableCell() || ancestor->IsFlexBox() || ancestor->IsGridFormattingContext()))
          {
            isInTableCell = true;
            break;
          }
        }
        if (!isInTableCell)
        {
          maximum = std::max(maximum, widths.ScaledWidth);
        }
        maximum = std::max(maximum, LayoutUnit(std::min(spanningMaximum, tableMaximumWidth)));

        auto edges = UsedTableBoxEdges(table, grid, 0_lu, collapsed);
        widths.BordersPaddingAndSpacing =
          edges.HorizontalBorderAndPadding()
          + (grid.ColumnCount ? spacing * static_cast<int32>(grid.ColumnCount + 1) : 0_lu);
        minimum += widths.BordersPaddingAndSpacing;
        maximum += widths.BordersPaddingAndSpacing;

        // A caption's minimum, with its fixed margins, is the table's least.
        for (const auto *caption : grid.Captions)
        {
          minimum = std::max(minimum, TableCaptionMinimumWidth(*caption));
        }
        widths.Widths = {minimum, std::max(maximum, minimum)};
        return widths;
      }

      /// @brief A table's column widths and its own, as a fixed table layout measures them, as the render
      /// tree's does: each column's from its column or column group, or else from the cell in the first row
      /// over it, and the table's from those and its specified width.
      /// @see https://www.w3.org/TR/CSS2/tables.html#fixed-table-layout
      KRYS_NODISCARD TableWidths FixedTableIntrinsicWidths(const ElementBox &table,
                                                           const TableGrid &grid) noexcept
      {
        const auto &style = table.Style();
        auto widths = TableWidths {};
        widths.Columns.resize(grid.ColumnCount);
        auto collapsed = ResolveTableCollapsedBorders(table, grid);
        auto usedWidth = 0.f;

        // A column's fixed width or percentage, times the columns of each effective column it spans.
        size_t effectiveColumn = 0;
        for (const auto &entry : grid.Columns)
        {
          if (entry.IsGroupWithColumns)
          {
            continue;
          }
          auto columnWidth = TableWidthOf(*entry.Box);
          for (size_t span = entry.Span; span && effectiveColumn < grid.ColumnCount; ++effectiveColumn)
          {
            auto spanInColumn = TableEffectiveColumnSpan(grid, effectiveColumn);
            auto &column = widths.Columns[effectiveColumn];
            if (columnWidth.Value > 0 && columnWidth.Type != TableColumnWidthType::Auto)
            {
              column.Type = columnWidth.Type;
              column.Width = columnWidth.Value * static_cast<float>(spanInColumn);
              if (columnWidth.Type == TableColumnWidthType::Fixed)
              {
                usedWidth += column.Width;
              }
            }
            span -= std::min(span, spanInColumn);
          }
        }

        // The first row's cells give the columns no column gave a width, shared by the columns they span.
        auto first =
          std::ranges::find_if(grid.RowGroups, [](const auto &rowGroup) { return !rowGroup.Rows.empty(); });
        if (first != grid.RowGroups.end())
        {
          auto group = static_cast<size_t>(first - grid.RowGroups.begin());
          size_t column = 0;
          for (size_t index = 0; index < first->Cells.size() && first->Cells[index].Row == 0; ++index)
          {
            const auto &cell = first->Cells[index];
            auto edges = TableCellBoxEdges(*cell.Box, 0_lu, collapsed, group, index);
            // A cell's scrollbars widen its column, as the render tree has it, rather than take room from a
            // width it's given.
            edges.Scrollbar = ScrollbarSpace(*cell.Box);
            auto borderAndPadding = edges.HorizontalBorderAndPadding();
            auto width = TableCellSpecifiedWidth(grid, cell, borderAndPadding);
            auto borderBoxWidth = 0.f;
            if (width.Type == TableColumnWidthType::Fixed && width.Value > 0)
            {
              borderBoxWidth =
                cell.Box->Style().BoxSizing() == css::computed::BoxSizing::BorderBox
                  ? std::max(width.Value,
                             (borderAndPadding - edges.Scrollbar.Left - edges.Scrollbar.Right).ToFloat())
                  : width.Value + borderAndPadding.ToFloat();
              width.Value = borderBoxWidth;
            }
            else if (width.IsCalculated)
            {
              width = {};
            }
            auto span = static_cast<float>(cell.ColSpanAttribute);
            for (size_t usedSpan = 0; usedSpan < cell.ColSpanAttribute && column < grid.ColumnCount; ++column)
            {
              auto columnSpan = TableEffectiveColumnSpan(grid, column);
              auto share = static_cast<float>(columnSpan) / span;
              if (widths.Columns[column].Type == TableColumnWidthType::Auto
                  && width.Type != TableColumnWidthType::Auto)
              {
                widths.Columns[column].Type = width.Type;
                widths.Columns[column].Width = width.Value * share;
                usedWidth += borderBoxWidth * share;
              }
              usedSpan += columnSpan;
            }
          }
        }

        // The table is as wide as its columns; one with a percentage width can be as wide as anything, so
        // that tables around it can fill what they're in.
        auto edges = UsedTableBoxEdges(table, grid, 0_lu, collapsed);
        auto spacing = TableBorderSpacing(style).Width();
        widths.BordersPaddingAndSpacing =
          edges.HorizontalBorderAndPadding()
          + (grid.ColumnCount ? spacing * static_cast<int32>(grid.ColumnCount + 1) : 0_lu);
        auto minimum = LayoutUnit(usedWidth) + widths.BordersPaddingAndSpacing;
        auto maximum = minimum;
        constexpr auto tableMaximumWidth = LayoutUnit(1'000'000);
        if ((style.LogicalWidth().TryPercentage() || style.LogicalWidth().IsCalculated())
            && maximum < tableMaximumWidth)
        {
          maximum = tableMaximumWidth;
        }
        for (const auto *caption : grid.Captions)
        {
          minimum = std::max(minimum, TableCaptionMinimumWidth(*caption));
        }
        widths.Widths = {minimum, std::max(maximum, minimum)};
        return widths;
      }

      /// @brief How wide the intrinsic sizing keyword @p size makes a table whose content's widths are
      /// @p content, with @p available of its containing block's width left for it; nothing for any other
      /// value.
      template <typename TSize>
      KRYS_NODISCARD static Maybe<LayoutUnit>
        TableKeywordWidth(const TSize &size, const IntrinsicWidths &content, LayoutUnit available) noexcept
      {
        return size.IsFillAvailable() ? Maybe<LayoutUnit>(std::max(0_lu, available))
               : size.IsMinContent()  ? Maybe<LayoutUnit>(content.Minimum)
               : size.IsMaxContent()  ? Maybe<LayoutUnit>(content.Maximum)
               : size.IsFitContent()
                 ? Maybe<LayoutUnit>(std::max(content.Minimum, std::min(content.Maximum, available)))
                 : null;
      }

      /// @brief @p table's minimum and maximum border box widths: its content's, or its specified width if
      /// that isn't a percentage, within its minimum and maximum widths, but never less than its content's
      /// minimum.
      /// @see https://drafts.csswg.org/css-tables-3/#computing-the-table-width
      KRYS_NODISCARD IntrinsicWidths TableBorderBoxIntrinsicWidths(const ElementBox &table) noexcept
      {
        const auto &style = table.Style();
        auto grid = BuildTableGrid(_tree, table);
        auto content = TableIntrinsicWidths(table, grid).Widths;
        auto borderAndPadding =
          UsedTableBoxEdges(table, grid, 0_lu, ResolveTableCollapsedBorders(table, grid))
            .HorizontalBorderAndPadding();
        auto limited = [&](LayoutUnit width, LayoutUnit available)
        {
          auto widthFromStyle = [&](const auto &size)
          {
            // Percentages and `stretch` have nothing to resolve against.
            return size.IsPercentOrCalculated() || size.IsFillAvailable() ? null
                   : size.TryFixed() ? TableSpecifiedWidth(table, size, 0_lu, borderAndPadding)
                                     : TableKeywordWidth(size, content, available);
          };
          width = widthFromStyle(style.LogicalWidth()).value_or(width);
          width = BlockLayoutClamp(width, content.Minimum, widthFromStyle(style.LogicalMaxWidth()));
          return BlockLayoutClamp(width, widthFromStyle(style.LogicalMinWidth()), null);
        };
        return {limited(content.Minimum, 0_lu), limited(content.Maximum, LayoutUnit::Max())};
      }

      /// @brief A caption's minimum width, with its fixed margins, which a table is at least as wide as.
      KRYS_NODISCARD LayoutUnit TableCaptionMinimumWidth(const ElementBox &caption) noexcept
      {
        const auto &captionStyle = caption.Style();
        auto captionMinimum = BorderBoxIntrinsicWidths(caption).Minimum;
        for (const auto *captionMargin : {&BlockLayoutMargin(caption, LogicalBoxSide::LogicalLeft),
                                          &BlockLayoutMargin(caption, LogicalBoxSide::LogicalRight)})
        {
          if (auto fixed = captionMargin->TryFixed())
          {
            captionMinimum += css::ToUsed<LayoutUnit>(*fixed, captionStyle.UsedZoomForLength());
          }
        }
        return captionMinimum;
      }

      /// @brief Where a fixed table layout puts the columns in a table @p tableWidth wide less its borders,
      /// padding and spacing, as the render tree's does: fixed widths and percentages, then auto columns
      /// sharing what's left, or if there are none or it doesn't fit, the fixed widths growing and the
      /// percentages sharing what the fixed widths leave.
      KRYS_NODISCARD static List<LayoutUnit> FixedTableColumnPositions(const TableGrid &grid,
                                                                       const List<TableColumnLayout> &columns,
                                                                       float tableWidth,
                                                                       float spacing) noexcept
      {
        auto count = columns.size();
        List<float> columnWidths(count, 0.f);
        size_t autoCount = 0;
        size_t autoSpan = 0;
        auto totalFixedWidth = 0.f;
        auto totalPercentWidth = 0.f;
        auto totalPercent = 0.f;
        for (size_t index = 0; index < count; ++index)
        {
          switch (columns[index].Type)
          {
            case TableColumnWidthType::Fixed:
              columnWidths[index] = columns[index].Width;
              totalFixedWidth += columnWidths[index];
              break;
            case TableColumnWidthType::Percent:
              columnWidths[index] = columns[index].Width * tableWidth / 100;
              totalPercentWidth += columnWidths[index];
              totalPercent += columns[index].Width;
              break;
            case TableColumnWidthType::Auto:
              ++autoCount;
              autoSpan += TableEffectiveColumnSpan(grid, index);
              break;
          }
        }
        auto totalWidth = totalFixedWidth + totalPercentWidth;
        if (!autoCount || totalWidth > tableWidth)
        {
          if (totalWidth != tableWidth)
          {
            // Fixed widths only grow.
            if (totalFixedWidth && totalWidth < tableWidth)
            {
              totalFixedWidth = 0;
              for (size_t index = 0; index < count; ++index)
              {
                if (columns[index].Type == TableColumnWidthType::Fixed)
                {
                  columnWidths[index] = columnWidths[index] * tableWidth / totalWidth;
                  totalFixedWidth += columnWidths[index];
                }
              }
            }
            if (totalPercent)
            {
              totalPercentWidth = 0;
              for (size_t index = 0; index < count; ++index)
              {
                if (columns[index].Type == TableColumnWidthType::Percent)
                {
                  columnWidths[index] = columns[index].Width * (tableWidth - totalFixedWidth) / totalPercent;
                  totalPercentWidth += columnWidths[index];
                }
              }
            }
            totalWidth = totalFixedWidth + totalPercentWidth;
          }
        }
        else
        {
          // The auto columns share what's left, each spanning columns taking the spacing between them; the
          // last gets the remainder.
          auto remainingWidth = tableWidth - totalFixedWidth - totalPercentWidth
                                - spacing * static_cast<float>(autoSpan - autoCount);
          size_t lastAuto = 0;
          for (size_t index = 0; index < count; ++index)
          {
            if (columns[index].Type != TableColumnWidthType::Auto)
            {
              continue;
            }
            auto span = TableEffectiveColumnSpan(grid, index);
            auto width = remainingWidth * static_cast<float>(span) / static_cast<float>(autoSpan);
            columnWidths[index] = width + spacing * static_cast<float>(span - 1);
            remainingWidth -= width;
            if (!remainingWidth)
            {
              break;
            }
            lastAuto = index;
            autoSpan -= span;
          }
          if (remainingWidth)
          {
            columnWidths[lastAuto] += remainingWidth;
          }
          totalWidth = tableWidth;
        }
        if (totalWidth < tableWidth)
        {
          // Any extra space is shared by all the columns.
          auto remainingWidth = tableWidth - totalWidth;
          for (auto total = count; total;)
          {
            auto width = remainingWidth / static_cast<float>(total);
            remainingWidth -= width;
            columnWidths[--total] += width;
          }
          if (count)
          {
            columnWidths[count - 1] += remainingWidth;
          }
        }
        List<LayoutUnit> positions;
        auto position = 0.f;
        for (auto columnWidth : columnWidths)
        {
          positions.push_back(LayoutUnit(position));
          position += columnWidth + spacing;
        }
        positions.push_back(LayoutUnit(position));
        return positions;
      }

      /// @brief The content height a table's sizing property gives, as the render tree computes it: an HTML
      /// table's or a `box-sizing: border-box` one's includes its borders and padding (@p borderAndPadding).
      template <typename TSize>
      KRYS_NODISCARD Maybe<LayoutUnit> TableContentHeight(const ElementBox &table, const TSize &size,
                                                          LayoutUnit borderAndPadding,
                                                          Maybe<LayoutUnit> containingBlockHeight) noexcept
      {
        const auto &style = table.Style();
        auto lengthPercentage = size.TryLengthPercentage();
        if (!lengthPercentage)
        {
          return {};
        }
        auto *element = _tree.GeneratingElement(table);
        auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
        auto isHTMLTable = htmlElement && Is<HTMLTableElement>(*htmlElement);
        auto isBorderBox = style.BoxSizing() == css::computed::BoxSizing::BorderBox;
        if (auto fixed = size.TryFixed())
        {
          return css::ToUsed<LayoutUnit>(*fixed, style.UsedZoomForLength())
                 - (isHTMLTable || isBorderBox ? borderAndPadding : 0_lu);
        }
        if (!containingBlockHeight)
        {
          return null;
        }
        return css::ToUsed<LayoutUnit>(*lengthPercentage, *containingBlockHeight, style.UsedZoomForLength())
               - (isBorderBox ? borderAndPadding : 0_lu);
      }

      /// @brief A table's border box width from a sizing property, which for an HTML table includes its
      /// borders and padding, and for a CSS table includes them only with `box-sizing: border-box`.
      template <typename TSize>
      KRYS_NODISCARD Maybe<LayoutUnit> TableSpecifiedWidth(const ElementBox &table, const TSize &size,
                                                           LayoutUnit containingBlockWidth,
                                                           LayoutUnit borderAndPadding) noexcept
      {
        const auto &style = table.Style();
        auto lengthPercentage = size.TryLengthPercentage();
        if (!lengthPercentage)
        {
          return {};
        }
        auto width =
          css::ToUsed<LayoutUnit>(*lengthPercentage, containingBlockWidth, style.UsedZoomForLength());
        auto *element = _tree.GeneratingElement(table);
        auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
        if (!(htmlElement && Is<HTMLTableElement>(*htmlElement))
            && style.BoxSizing() == css::computed::BoxSizing::ContentBox)
        {
          width += borderAndPadding;
        }
        return width;
      }

      /// @brief Shares what a cell spanning columns needs and asks for between them, as the render tree's
      /// automatic table layout does: its minimum to the auto columns first, its maximum in proportion to
      /// theirs, and a percentage over the columns without one. Returns how wide its percentage would make
      /// the table.
      KRYS_NODISCARD static float AddSpanningTableCellWidths(List<TableColumnLayout> &columns,
                                                             const TableGridCell &cell,
                                                             const TableCellWidth &width, float cellMinimum,
                                                             float cellMaximum, float spacing) noexcept
      {
        auto cellPercent = Maybe<float> {};
        if (width.Type == TableColumnWidthType::Percent && width.Value > 0)
        {
          cellPercent = width.Value;
        }
        auto cellIsPercentOrCalculated = cellPercent || width.IsCalculated;
        auto first = cell.Column;
        auto last = first;
        // The spacing between the columns is the cell's.
        cellMinimum += spacing;
        cellMaximum += spacing;
        auto totalPercent = 0.f;
        auto spanMinimum = 0.f;
        auto spanMaximum = 0.f;
        auto allColumnsArePercent = true;
        auto allColumnsAreFixed = true;
        auto haveAuto = false;
        auto spanHasEmptyCellsOnly = true;
        auto fixedWidth = 0.f;
        for (; last < columns.size() && last < first + cell.ColumnSpan; ++last)
        {
          auto &column = columns[last];
          switch (column.CellType)
          {
            case TableColumnWidthType::Percent:
              totalPercent += column.CellWidth;
              allColumnsAreFixed = false;
              break;
            case TableColumnWidthType::Fixed:
              fixedWidth += column.CellWidth;
              allColumnsArePercent = false;
              break;
            case TableColumnWidthType::Auto:
              haveAuto = true;
              // A percentage another spanning cell gave it stays.
              if (column.Type == TableColumnWidthType::Percent)
              {
                totalPercent += column.Width;
              }
              else
              {
                column.Type = TableColumnWidthType::Auto;
                allColumnsArePercent = false;
              }
              allColumnsAreFixed = false;
              break;
          }
          if (!column.EmptyCellsOnly)
          {
            spanHasEmptyCellsOnly = false;
          }
          spanMinimum += column.Minimum;
          spanMaximum += column.Maximum;
          cellMinimum -= spacing;
          cellMaximum -= spacing;
        }

        // A percentage the columns' own don't already reach or exceed: the columns without one share what's
        // missing in proportion to their maximums.
        auto tableWidth = 0.f;
        if (cellPercent && (totalPercent > *cellPercent || allColumnsArePercent))
        {
          cellPercent = null;
          cellIsPercentOrCalculated = false;
        }
        if (cellPercent)
        {
          tableWidth = std::max(spanMaximum, cellMaximum) * 100 / *cellPercent;
          auto percentMissing = *cellPercent - totalPercent;
          auto totalWidth = 0.f;
          for (auto index = first; index < last; ++index)
          {
            if (columns[index].Type != TableColumnWidthType::Percent)
            {
              totalWidth += columns[index].Maximum;
            }
          }
          for (auto index = first; index < last; ++index)
          {
            auto &column = columns[index];
            if (column.Type != TableColumnWidthType::Percent)
            {
              auto percent = percentMissing * (totalWidth ? column.Maximum / totalWidth : 1);
              totalWidth -= column.Maximum;
              percentMissing -= percent;
              column.Type = percent > 0 ? TableColumnWidthType::Percent : TableColumnWidthType::Auto;
              column.Width = percent > 0 ? percent : 0;
            }
            if (totalWidth <= 0)
            {
              break;
            }
          }
        }

        // Its minimum, if the columns' don't reach it.
        if (cellMinimum > spanMinimum)
        {
          if (allColumnsAreFixed)
          {
            for (auto index = first; fixedWidth > 0 && index < last; ++index)
            {
              auto &column = columns[index];
              auto minimum = std::max(column.Minimum, cellMinimum * column.CellWidth / fixedWidth);
              fixedWidth -= column.CellWidth;
              cellMinimum -= minimum;
              column.Minimum = minimum;
            }
          }
          else if (allColumnsArePercent)
          {
            // Shared by the percentages.
            auto allocatedMaximum = 0.f;
            for (auto index = first; index < last; ++index)
            {
              auto &column = columns[index];
              auto percent =
                column.CellType == TableColumnWidthType::Percent ? column.CellWidth : column.Width;
              column.Minimum = std::max(column.Minimum, percent * cellMinimum / totalPercent);
              column.Maximum = percent * cellMaximum / totalPercent;
              allocatedMaximum += column.Maximum;
            }
            cellMaximum -= allocatedMaximum;
          }
          else
          {
            // Fixed columns take their widths first if there are auto ones, then the rest share it in
            // proportion to their maximums.
            auto remainingMaximum = spanMaximum;
            auto remainingMinimum = spanMinimum;
            auto takesFixedWidth = [&](const TableColumnLayout &column)
            {
              return column.CellType == TableColumnWidthType::Fixed && haveAuto && fixedWidth <= cellMinimum;
            };
            for (auto index = first; remainingMaximum >= 0 && index < last; ++index)
            {
              auto &column = columns[index];
              if (takesFixedWidth(column))
              {
                auto minimum = std::max(column.Minimum, column.CellWidth);
                fixedWidth -= column.CellWidth;
                remainingMinimum -= column.Minimum;
                remainingMaximum -= column.Maximum;
                cellMinimum -= minimum;
                column.Minimum = minimum;
              }
            }
            for (auto index = first; remainingMaximum >= 0 && index < last && remainingMinimum < cellMinimum;
                 ++index)
            {
              auto &column = columns[index];
              if (!takesFixedWidth(column))
              {
                auto minimum =
                  std::max(column.Minimum,
                           remainingMaximum ? cellMinimum * column.Maximum / remainingMaximum : cellMinimum);
                minimum = std::min(column.Minimum + (cellMinimum - remainingMinimum), minimum);
                remainingMaximum -= column.Maximum;
                remainingMinimum -= column.Minimum;
                cellMinimum -= minimum;
                column.Minimum = minimum;
              }
            }
          }
        }

        // Its maximum, unless it asks for a percentage.
        if (!cellIsPercentOrCalculated && cellMaximum > spanMaximum)
        {
          for (auto index = first; spanMaximum >= 0 && index < last; ++index)
          {
            auto &column = columns[index];
            auto maximum = std::max(column.Maximum,
                                    spanMaximum ? cellMaximum * column.Maximum / spanMaximum : cellMaximum);
            spanMaximum -= column.Maximum;
            cellMaximum -= maximum;
            column.Maximum = maximum;
          }
        }

        // Columns with only empty cells spanned together count as having content.
        if (spanHasEmptyCellsOnly)
        {
          for (auto index = first; index < last; ++index)
          {
            columns[index].EmptyCellsOnly = false;
          }
        }
        return tableWidth;
      }

      /// @brief Gives a table's columns their widths, as the render tree's automatic table layout does: each
      /// at least its minimum, then percentage columns their share, fixed columns their width, and auto
      /// columns the rest in proportion to their maximums, with what's left spread over fixed, percentage,
      /// then all columns; or if they don't fit, taking back from auto, fixed, then percentage columns.
      void DistributeTableColumnWidths(List<TableColumnLayout> &columns, float tableWidth,
                                       bool hasPercent) noexcept
      {
        auto available = tableWidth;
        auto fixedCount = 0;
        size_t nonEmptyAutoCount = 0;
        auto totalAuto = Maybe<float> {};
        auto totalFixed = 0.f;
        auto totalPercent = 0.f;
        auto allocatedAuto = 0.f;
        size_t emptyAutoCount = 0;
        auto havePercent = false;
        for (auto &column : columns)
        {
          column.Computed = column.Minimum;
          available -= column.Minimum;
          switch (column.Type)
          {
            case TableColumnWidthType::Fixed:
              ++fixedCount;
              totalFixed += column.Maximum;
              break;
            case TableColumnWidthType::Percent:
              havePercent = true;
              totalPercent += column.Width;
              break;
            case TableColumnWidthType::Auto:
              if (column.EmptyCellsOnly)
              {
                ++emptyAutoCount;
              }
              else
              {
                ++nonEmptyAutoCount;
                totalAuto = totalAuto.value_or(0.f) + column.Maximum;
                allocatedAuto += column.Minimum;
              }
              break;
          }
        }

        if (available > 0 && havePercent)
        {
          for (auto &column : columns)
          {
            if (column.Type == TableColumnWidthType::Percent)
            {
              // In layout units, as a used percentage is.
              auto width = std::max(column.Minimum, LayoutUnit(tableWidth * column.Width / 100).ToFloat());
              available += column.Computed - width;
              column.Computed = width;
            }
          }
          if (totalPercent > 100)
          {
            // Over 100%: the last columns give the excess back.
            auto excess = tableWidth * (totalPercent - 100) / 100;
            for (auto it = columns.rbegin(); it != columns.rend(); ++it)
            {
              if (it->Type != TableColumnWidthType::Percent)
              {
                continue;
              }
              auto reduction = std::min(it->Computed, excess);
              excess -= reduction;
              auto width = std::max(it->Minimum, it->Computed - reduction);
              available += it->Computed - width;
              it->Computed = width;
            }
          }
        }

        if (available > 0)
        {
          for (auto &column : columns)
          {
            if (column.Type == TableColumnWidthType::Fixed && column.Width > column.Computed)
            {
              available += column.Computed - column.Width;
              column.Computed = column.Width;
            }
          }
        }

        if (available > 0 && nonEmptyAutoCount)
        {
          available += allocatedAuto;
          auto equalWidth =
            *totalAuto ? Maybe<float> {} : Maybe<float>(available / static_cast<float>(nonEmptyAutoCount));
          for (auto &column : columns)
          {
            if (column.Type != TableColumnWidthType::Auto || column.EmptyCellsOnly)
            {
              continue;
            }
            column.Computed =
              std::max(column.Computed, equalWidth ? *equalWidth : available * column.Maximum / *totalAuto);
            available -= column.Computed;
            if (!equalWidth)
            {
              *totalAuto -= column.Maximum;
              if (*totalAuto <= 0)
              {
                break;
              }
            }
          }
        }

        if (available > 0 && fixedCount)
        {
          for (auto &column : columns)
          {
            if (column.Type == TableColumnWidthType::Fixed)
            {
              auto width = available * column.Maximum / totalFixed;
              available -= width;
              totalFixed -= column.Maximum;
              column.Computed += width;
            }
          }
        }

        if (available > 0 && hasPercent && totalPercent < 100)
        {
          for (auto &column : columns)
          {
            if (column.Type == TableColumnWidthType::Percent)
            {
              auto width = available * column.Width / totalPercent;
              available -= width;
              totalPercent -= column.Width;
              column.Computed += width;
              if (!available || !totalPercent)
              {
                break;
              }
            }
          }
        }

        if (available > 0 && columns.size() > emptyAutoCount)
        {
          auto total = static_cast<float>(columns.size() - emptyAutoCount);
          for (auto it = columns.rbegin(); it != columns.rend(); ++it)
          {
            // Auto columns with only empty cells get none.
            if (it->Type == TableColumnWidthType::Auto && it->EmptyCellsOnly)
            {
              continue;
            }
            auto width = available / total;
            available -= width;
            total -= 1;
            it->Computed += width;
          }
        }

        if (available > 0 && emptyAutoCount && columns.size() == emptyAutoCount)
        {
          auto width = available / static_cast<float>(emptyAutoCount);
          for (auto &column : columns)
          {
            column.Computed = width;
            available -= width;
          }
        }

        for (auto type :
             {TableColumnWidthType::Auto, TableColumnWidthType::Fixed, TableColumnWidthType::Percent})
        {
          if (available >= 0)
          {
            break;
          }
          // Over-allocated: take it back in proportion to how far each column is over its minimum.
          auto beyondMinimum = 0.f;
          for (const auto &column : columns)
          {
            if (column.Type == type)
            {
              beyondMinimum += column.Computed - column.Minimum;
            }
          }
          for (auto it = columns.rbegin(); it != columns.rend() && beyondMinimum > 0; ++it)
          {
            if (it->Type != type)
            {
              continue;
            }
            auto overMinimum = it->Computed - it->Minimum;
            auto reduction = available * overMinimum / beyondMinimum;
            it->Computed += reduction;
            available -= reduction;
            beyondMinimum -= overMinimum;
            if (available >= 0)
            {
              break;
            }
          }
        }
      }

      /// @brief A flex item on its way through flex layout.
      struct FlexItemLayout
      {
        const ElementBox *Box;
        BlockLayoutBoxEdges Edges;

        /// @brief Its borders and padding along the main axis, without its scrollbars.
        LayoutUnit MainBorderAndPadding;

        /// @brief Its flex base size, hypothetical main size, limits and flexed size: its inner size, which
        /// takes in its scrollbars, as the render tree has it.
        LayoutUnit BaseSize;
        LayoutUnit HypotheticalSize;
        LayoutUnit MinSize;
        Maybe<LayoutUnit> MaxSize;
        LayoutUnit FlexedSize;
        bool Frozen {false};
        /// @brief Whether its flex basis is definite: a length, or its main size's.
        bool DefiniteBasis {false};

        css::used::SelfAlignment Alignment;
        BoxFragment Fragment;

        /// @brief Where it goes in its line, its border box's from the line's start, along the cross axis.
        LayoutUnit CrossOffset;

        /// @brief Where its border box goes along the main axis, from the start of the container's content
        /// box (or from its end, if the axis runs from there).
        LayoutUnit MainOffset;

        /// @brief Where its border box's top went in the container's border box, before relative positioning.
        LayoutUnit Top;

        /// @brief Whether it's in a column, whose main axis is vertical.
        bool InColumn {false};

        /// @brief Its first and last line boxes' baselines, from its border box's top, as it's laid out.
        Maybe<LayoutUnit> FirstBaseline;
        Maybe<LayoutUnit> LastBaseline;
        Maybe<LayoutUnit> FirstBaselineAcross;
        Maybe<LayoutUnit> LastBaselineAcross;

        /// @brief Whether those it shares its baseline with are aligned at the cross end.
        bool IsBaselineFromEnd {false};

        /// @brief Its margin box's ascent, if it's aligned by its baseline in its line.
        Maybe<LayoutUnit> Ascent;

        /// @brief How thick it makes its line, along the cross axis: its margin box's size, or the largest
        /// ascent and descent so far, if it's aligned by its baseline.
        LayoutUnit LineContribution;

        /// @brief In a column, its inner width.
        LayoutUnit CrossSize;

        /// @brief In a row, the content height its content makes it at its flexed width.
        LayoutUnit ContentHeight;

        KRYS_NODISCARD LayoutUnit MainMargins() const noexcept
        {
          return InColumn ? Edges.Margin.Top + Edges.Margin.Bottom : Edges.Margin.Left + Edges.Margin.Right;
        }

        /// @brief Its margin box's size along the cross axis, as it's laid out.
        KRYS_NODISCARD LayoutUnit CrossMarginBoxSize() const noexcept
        {
          return InColumn ? Fragment.BorderBoxRect.Width() + Edges.Margin.Left + Edges.Margin.Right
                          : Fragment.BorderBoxRect.Height() + Edges.Margin.Top + Edges.Margin.Bottom;
        }

        KRYS_NODISCARD LayoutUnit ConstrainedSize(LayoutUnit size) const noexcept
        {
          return std::max(MinSize, MaxSize ? std::min(size, *MaxSize) : size);
        }
      };

      /// @brief What a flex container's items came to: the height they ask for, and the container's first and
      /// last baselines, from its border box's top.
      struct FlexContentLayout
      {
        LayoutUnit Height;
        Maybe<LayoutUnit> FirstBaseline;
        Maybe<LayoutUnit> LastBaseline;
        /// @brief The bottom of its items' margin boxes, which its padding goes below for scrolling.
        LayoutUnit ItemsBottom;
      };

      KRYS_NODISCARD static css::used::SelfAlignment
        GridItemAlignment(const ElementBox &container, const ElementBox &item, bool inlineAxis) noexcept
      {
        return GridItemSelfAlignment(container, item,
                                     inlineAxis ? css::GridTrackSizingDirection::Columns
                                                : css::GridTrackSizingDirection::Rows);
      }

      /// @brief @p item's edges with percentages of @p areaWidth, less the margins `margin-trim` trims.
      KRYS_NODISCARD BlockLayoutBoxEdges GridItemEdges(const ElementBox &item,
                                                       LayoutUnit areaWidth) const noexcept
      {
        // An orthogonal item's borders and padding are on its own sides, and taken on its grid's.
        auto edges = ItemBoxEdges(item, areaWidth);
        edges.Border = BlockLayoutEdgesOnFlowSides(item, edges.Border);
        edges.Padding = BlockLayoutEdgesOnFlowSides(item, edges.Padding);
        if (auto trimmed = _trimmedGridItemMargins.find(&item); trimmed != _trimmedGridItemMargins.end())
        {
          auto &margin = edges.Margin;
          margin.Top = trimmed->second.Top ? 0_lu : margin.Top;
          margin.Right = trimmed->second.Right ? 0_lu : margin.Right;
          margin.Bottom = trimmed->second.Bottom ? 0_lu : margin.Bottom;
          margin.Left = trimmed->second.Left ? 0_lu : margin.Left;
        }
        return edges;
      }

      /// @brief The content height of @p item, with the edges @p edges, in a row area @p areaHeight high of
      /// @p container, if it's stretched down it: with an auto height and block margins that aren't auto, and
      /// with a ratio, only by `stretch` rather than `normal`, and if its width isn't what sizes it. A limit
      /// that's its content's height is @p contentHeight, if that's known.
      /// @see https://drafts.csswg.org/css-grid-2/#grid-item-sizing
      KRYS_NODISCARD static Maybe<LayoutUnit>
        StretchedGridItemHeight(const ElementBox &container, const ElementBox &item,
                                const BlockLayoutBoxEdges &edges, Maybe<LayoutUnit> areaHeight,
                                Maybe<LayoutUnit> contentHeight = null) noexcept
      {
        const auto &style = item.Style();
        auto stretchAllowed = !style.AspectRatio().HasRatio()
                              || (style.AlignSelf().ResolvesToStretch(container.Style().AlignItems(), false)
                                  && (style.AlignSelf().IsStretch() || BlockLayoutFlowWidth(item).IsAuto()));
        if (!areaHeight || !BlockLayoutFlowHeight(item).IsAuto() || !stretchAllowed
            || GridItemAlignment(container, item, false).Position() != css::used::SelfPosition::Stretch
            || BlockLayoutMargin(item, LogicalBoxSide::BlockStart).IsAuto()
            || BlockLayoutMargin(item, LogicalBoxSide::BlockEnd).IsAuto())
        {
          return null;
        }
        auto borderAndPadding = edges.VerticalBorderAndPadding();
        auto scrollbars = edges.Scrollbar.Top + edges.Scrollbar.Bottom;
        // `stretch` limits it to what it's stretched to.
        auto heightFromStyle = [&](const auto &size)
        {
          return BlockLayoutIsContentSize(size)
                   ? contentHeight
                   : BlockLayoutSizeLessScrollbars(size, areaHeight, borderAndPadding, scrollbars, style);
        };
        auto height =
          std::max(-scrollbars, *areaHeight - edges.Margin.Top - edges.Margin.Bottom - borderAndPadding);
        return BlockLayoutClamp(height, heightFromStyle(BlockLayoutFlowMinHeight(item)),
                                heightFromStyle(BlockLayoutFlowMaxHeight(item)));
      }

      /// @brief Lays @p item out in a grid area @p areaWidth wide and, once the rows are sized, @p areaHeight
      /// high: an auto width or height stretched across the area if its alignment stretches it and its
      /// margins in that axis aren't auto, or else the width shrunk to fit, within its min and max sizes, as
      /// the render tree has it; a replaced box or table keeps its own size unless it's stretched.
      /// @see https://drafts.csswg.org/css-grid-2/#grid-item-sizing
      KRYS_NODISCARD LaidOutBlockBox LayOutGridItem(const ElementBox &container, const ElementBox &item,
                                                    LayoutUnit areaWidth, Maybe<LayoutUnit> areaHeight,
                                                    PlacedFloats &floats) noexcept
      {
        const auto &itemStyle = item.Style();
        auto edges = GridItemEdges(item, areaWidth);
        edges.Scrollbar = BlockLayoutEdgesOnFlowSides(item, ScrollbarSpace(item));
        const auto &margin = edges.Margin;
        auto horizontalScrollbars = edges.Scrollbar.Left + edges.Scrollbar.Right;
        auto horizontalBorderAndPadding = edges.HorizontalBorderAndPadding();
        auto stretchedHeight = StretchedGridItemHeight(container, item, edges, areaHeight);
        // A replaced box or table keeps its own size unless it's stretched.
        auto sizesItself = item.IsReplacedBox() || itemStyle.Display() == css::computed::Display::Table;
        auto insetWidth = Maybe<LayoutUnit> {};
        // With a ratio, a definite height, its own or what it's stretched to, gives it its width, unless
        // that's stretched across the area too, by `stretch` rather than `normal`.
        const auto &heightStyle = BlockLayoutFlowHeight(item);
        auto heightIsDefinite =
          stretchedHeight || heightStyle.TryFixed()
          || ((heightStyle.IsPercentOrCalculated() || heightStyle.IsFillAvailable()) && areaHeight);
        auto widthFromRatio =
          itemStyle.AspectRatio().HasRatio() && heightIsDefinite
          && !itemStyle.JustifySelf().ResolvesToStretch(container.Style().JustifyItems(), false);
        // Along masonry columns, its width fits its content, as the render tree has it.
        auto stretchesWidth =
          !IsGridMasonry(container, css::GridTrackSizingDirection::Columns)
          && GridItemAlignment(container, item, true).Position() == css::used::SelfPosition::Stretch
          && !BlockLayoutMargin(item, LogicalBoxSide::LogicalLeft).IsAuto()
          && !BlockLayoutMargin(item, LogicalBoxSide::LogicalRight).IsAuto() && !widthFromRatio;
        if (BlockLayoutFlowWidth(item).IsAuto() && (!sizesItself || stretchesWidth) && !widthFromRatio)
        {
          auto available = std::max(-horizontalScrollbars,
                                    areaWidth - margin.Left - margin.Right - horizontalBorderAndPadding);
          auto width = available;
          if (!stretchesWidth)
          {
            auto intrinsic = WithKnownHeights(item, {areaHeight, BlockLayoutNonNegative(stretchedHeight)},
                                              [&] { return PreferredContentWidths(item); });
            width = std::min(std::max(intrinsic.Minimum, available), intrinsic.Maximum);
          }
          auto contentWidthFromStyle = [&](const auto &size)
          {
            auto fixed = BlockLayoutSizeLessScrollbars(size, areaWidth, horizontalBorderAndPadding,
                                                       horizontalScrollbars, itemStyle);
            return fixed ? fixed
                         : WithKnownHeights(item, {areaHeight, BlockLayoutNonNegative(stretchedHeight)},
                                            [&] { return IntrinsicKeywordWidth(item, size, available); });
          };
          insetWidth = BlockLayoutClamp(width, contentWidthFromStyle(BlockLayoutFlowMinWidth(item)),
                                        contentWidthFromStyle(BlockLayoutFlowMaxWidth(item)))
                       + horizontalScrollbars;
        }
        auto verticalScrollbars = edges.Scrollbar.Top + edges.Scrollbar.Bottom;
        // A limit on the height it's stretched to that's its content's takes laying it out without one first.
        if (stretchedHeight
            && (BlockLayoutIsContentSize(BlockLayoutFlowMinHeight(item))
                || BlockLayoutIsContentSize(BlockLayoutFlowMaxHeight(item))))
        {
          auto unstretched =
            LayoutBlockBox(item, areaWidth, areaHeight, 0_lu, 0_lu, floats, null, insetWidth, null);
          stretchedHeight = StretchedGridItemHeight(container, item, edges, areaHeight,
                                                    FlowContentHeight(item, unstretched, edges));
        }
        auto insetHeight = stretchedHeight ? Maybe<LayoutUnit>(*stretchedHeight + verticalScrollbars) : null;
        return LayoutBlockBox(item, areaWidth, areaHeight, 0_lu, 0_lu, floats, null, insetWidth, insetHeight);
      }

      /// @brief What the content of @p item, an item with the edges @p edges laid out @p laidOut in a flex or
      /// grid container, makes its content height there: a table's, its height.
      KRYS_NODISCARD static LayoutUnit FlowContentHeight(const ElementBox &item,
                                                         const LaidOutBlockBox &laidOut,
                                                         const BlockLayoutBoxEdges &edges) noexcept
      {
        auto isWhole = item.Style().Display() == css::computed::Display::Table || item.IsReplacedBox()
                       || BlockLayoutIsOrthogonal(item) || item.Style().AspectRatio().HasRatio();
        return isWhole ? laidOut.Fragment.BorderBoxRect.Height() - edges.VerticalBorderAndPadding()
                       : laidOut.ContentHeight;
      }

      /// @brief What @p container takes from its parent grid if it's a subgrid.
      KRYS_NODISCARD const GridSubgridParent *SubgridParentOf(const ElementBox &container) const noexcept
      {
        auto parent = _gridSubgridParents.find(&container);
        return parent == _gridSubgridParents.end() ? nullptr : &parent->second;
      }

      /// @brief The sizes grid track sizing asks of a grid container's items, and the items of the subgrids
      /// in it, from their layout here.
      class GridMeasurer final : public GridItemMeasurer
      {
      private:
        BlockLayout &_layout;
        PlacedFloats &_floats;
        /// The widths of the items in orthogonal flows, with the row area heights they were laid out in.
        HashMap<const ElementBox *, List<Pair<Maybe<LayoutUnit>, LayoutUnit>>> _orthogonalWidths;

      public:
        GridMeasurer(BlockLayout &layout, PlacedFloats &floats) noexcept : _layout(layout), _floats(floats)
        {
        }

        KRYS_NODISCARD GridSizeContainment SizeContainment(const ElementBox &grid) noexcept override
        {
          auto [size, inlineSize] = _layout.SizeContainment(grid);
          if (!size && !inlineSize)
          {
            return {};
          }
          return {size, inlineSize, _layout.ExplicitIntrinsicInnerSize(grid, true),
                  _layout.ExplicitIntrinsicInnerSize(grid, false)};
        }

        KRYS_NODISCARD GridItemWidths PreferredWidths(const ElementBox &item,
                                                      Maybe<LayoutUnit> rowAreaHeight) noexcept override
        {
          auto edges = _layout.GridItemEdges(item, 0_lu);
          edges.Scrollbar = BlockLayoutEdgesOnFlowSides(item, _layout.ScrollbarSpace(item));
          auto stretchedHeight =
            BlockLayoutNonNegative(StretchedGridItemHeight(item.Parent(), item, edges, rowAreaHeight));
          auto widths = _layout.WithKnownHeights(item, {rowAreaHeight, stretchedHeight},
                                                 [&] { return _layout.BorderBoxIntrinsicWidths(item); });
          return {widths.Minimum, widths.Maximum};
        }

        KRYS_NODISCARD bool WidthsMayDependOnHeight(const ElementBox &item) noexcept override
        {
          return BlockLayout::WidthsMayDependOnHeight(item);
        }

        KRYS_NODISCARD Maybe<GridItemWidths>
          OrthogonalPreferredWidths(const ElementBox &item) noexcept override
        {
          if (!BlockLayoutIsOrthogonal(item))
          {
            return null;
          }
          auto widths = _layout.InOwnAxes(item, [&] { return _layout.BorderBoxIntrinsicWidths(item); });
          return GridItemWidths {widths.Minimum, widths.Maximum};
        }

        KRYS_NODISCARD Maybe<LayoutUnit> OrthogonalWidth(const ElementBox &item,
                                                         Maybe<LayoutUnit> rowAreaHeight) noexcept override
        {
          if (!BlockLayoutIsOrthogonal(item))
          {
            return null;
          }
          // Its margins are the sizer's to add; its layout leaves them out of the row area.
          auto layOut = [&]
          {
            return _layout.LayoutOrthogonalBlockBox(item, null, rowAreaHeight, 0_lu, 0_lu, _floats)
              .Fragment.BorderBoxRect.Width();
          };
          // A subgrid's comes from this grid's tracks too, which are being sized.
          if (_layout.SubgridParentOf(item))
          {
            return layOut();
          }
          if (auto known = _orthogonalWidths.find(&item); known != _orthogonalWidths.end())
          {
            for (const auto &[height, width] : known->second)
            {
              if (height == rowAreaHeight)
              {
                return width;
              }
            }
          }
          auto width = layOut();
          _orthogonalWidths[&item].push_back({rowAreaHeight, width});
          return width;
        }

        void TrimMargins(const ElementBox &item, GridItemTrimmedMargins trimmed) noexcept override
        {
          _layout._trimmedGridItemMargins.insert_or_assign(&item, trimmed);
          _orthogonalWidths.erase(&item);
        }

        KRYS_NODISCARD GridLaidOutItem LaidOut(const ElementBox &item, LayoutUnit areaWidth,
                                               Maybe<LayoutUnit> areaHeight) noexcept override
        {
          auto laidOut = _layout.LayOutGridItem(item.Parent(), item, areaWidth, areaHeight, _floats);
          auto size = laidOut.Fragment.BorderBoxRect.Size();
          return {size.Width(),
                  size.Height(),
                  laidOut.FirstBaseline,
                  laidOut.LastBaseline,
                  laidOut.FirstBaselineAcross,
                  laidOut.LastBaselineAcross};
        }

        KRYS_NODISCARD LayoutUnit StartMargin(const ElementBox &item, css::GridTrackSizingDirection direction,
                                              LayoutUnit areaWidth) noexcept override
        {
          auto margin = _layout.GridItemEdges(item, areaWidth).Margin;
          if (direction == css::GridTrackSizingDirection::Rows)
          {
            return margin.Top;
          }
          return item.Parent().Style().GetWritingMode().IsBidiLTR() ? margin.Left : margin.Right;
        }

        KRYS_NODISCARD Pair<LayoutUnit, LayoutUnit>
          MarginBorderAndPadding(const ElementBox &item, css::GridTrackSizingDirection direction,
                                 LayoutUnit areaWidth) noexcept override
        {
          auto edges = _layout.GridItemEdges(item, areaWidth);
          if (direction == css::GridTrackSizingDirection::Columns)
          {
            return {edges.Margin.Left + edges.Border.Left + edges.Padding.Left,
                    edges.Margin.Right + edges.Border.Right + edges.Padding.Right};
          }
          return {edges.Margin.Top + edges.Border.Top + edges.Padding.Top,
                  edges.Margin.Bottom + edges.Border.Bottom + edges.Padding.Bottom};
        }

        KRYS_NODISCARD GridContentSizes ContentSizes(const ElementBox &grid,
                                                     Maybe<LayoutUnit> areaWidth) noexcept override
        {
          const auto &style = grid.Style();
          auto edges = ResolveBlockLayoutBoxEdges(grid, areaWidth.value_or(0_lu));
          edges.Scrollbar = _layout.ScrollbarSpace(grid);
          auto width = [&](const auto &length)
          {
            return BlockLayoutNonNegative(
              BlockLayoutSizeLessScrollbars(length, areaWidth, edges.HorizontalBorderAndPadding(),
                                            edges.Scrollbar.Left + edges.Scrollbar.Right, style));
          };
          auto height = [&](const auto &length)
          {
            return BlockLayoutNonNegative(
              BlockLayoutSizeLessScrollbars(length, null, edges.VerticalBorderAndPadding(),
                                            edges.Scrollbar.Top + edges.Scrollbar.Bottom, style));
          };
          return {width(style.LogicalWidth()),      width(style.LogicalMinWidth()),
                  width(style.LogicalMaxWidth()),   height(style.LogicalHeight()),
                  height(style.LogicalMinHeight()), height(style.LogicalMaxHeight())};
        }

        KRYS_NODISCARD GridSubgridParent &SubgridParent(const ElementBox &subgrid) noexcept override
        {
          return _layout._gridSubgridParents[&subgrid];
        }

        KRYS_NODISCARD LayoutUnit Margins(const ElementBox &item, css::GridTrackSizingDirection direction,
                                          LayoutUnit areaWidth) noexcept override
        {
          auto margin = _layout.GridItemEdges(item, areaWidth).Margin;
          return direction == css::GridTrackSizingDirection::Columns ? margin.Left + margin.Right
                                                                     : margin.Top + margin.Bottom;
        }

        KRYS_NODISCARD LayoutUnit BorderAndPadding(const ElementBox &item,
                                                   css::GridTrackSizingDirection direction,
                                                   LayoutUnit areaWidth) noexcept override
        {
          auto edges = ResolveBlockLayoutBoxEdges(item, areaWidth);
          edges.Border = BlockLayoutEdgesOnFlowSides(item, edges.Border);
          edges.Padding = BlockLayoutEdgesOnFlowSides(item, edges.Padding);
          return direction == css::GridTrackSizingDirection::Columns ? edges.HorizontalBorderAndPadding()
                                                                     : edges.VerticalBorderAndPadding();
        }

        KRYS_NODISCARD LayoutUnit MinSize(const ElementBox &item, css::GridTrackSizingDirection direction,
                                          LayoutUnit areaWidth) noexcept override
        {
          const auto &style = item.Style();
          auto edges = ResolveBlockLayoutBoxEdges(item, areaWidth);
          edges.Border = BlockLayoutEdgesOnFlowSides(item, edges.Border);
          edges.Padding = BlockLayoutEdgesOnFlowSides(item, edges.Padding);
          if (direction == css::GridTrackSizingDirection::Columns)
          {
            auto borderAndPadding = edges.HorizontalBorderAndPadding();
            auto content =
              BlockLayoutContentSize(BlockLayoutFlowMinWidth(item), areaWidth, borderAndPadding, style);
            if (!content)
            {
              content = _layout.IntrinsicKeywordWidth(item, BlockLayoutFlowMinWidth(item),
                                                      std::max(0_lu, areaWidth - borderAndPadding));
            }
            return content ? *content + borderAndPadding : 0_lu;
          }
          if (BlockLayoutIsContentSize(BlockLayoutFlowMinHeight(item)))
          {
            auto laidOut = _layout.LayOutGridItem(item.Parent(), item, areaWidth, null, _floats);
            edges.Scrollbar = BlockLayoutEdgesOnFlowSides(item, _layout.ScrollbarSpace(item));
            return FlowContentHeight(item, laidOut, edges) + edges.VerticalBorderAndPadding();
          }
          // A percentage and `stretch` have nothing to resolve against.
          auto borderAndPadding = edges.VerticalBorderAndPadding();
          auto content =
            BlockLayoutContentSize(BlockLayoutFlowMinHeight(item), null, borderAndPadding, style);
          return content ? *content + borderAndPadding : 0_lu;
        }
      };

      /// @brief Puts the children of @p container, a flex or grid container, in @p fragment in the order
      /// they're painted in: `order`-modified document order, absolutely positioned ones as if theirs were 0.
      /// @see https://drafts.csswg.org/css-flexbox-1/#order-modified-document-order
      static void SortByOrder(const ElementBox &container, BoxFragment &fragment) noexcept
      {
        if (std::ranges::none_of(fragment.Children, [](const BoxFragment &child)
                                 { return child.GeneratingBox->IsOutOfFlowPositioned(); }))
        {
          return;
        }
        HashMap<const Box *, size_t> positions;
        for (const auto *child = container.FirstChild(); child; child = child->NextSibling())
        {
          positions.insert_or_assign(child, positions.size());
        }
        auto key = [&](const BoxFragment &child)
        {
          const auto &box = *child.GeneratingBox;
          auto position = positions.find(&box);
          return std::pair {box.IsOutOfFlowPositioned() ? 0 : box.Style().Order().Value,
                            position == positions.end() ? positions.size() : position->second};
        };
        std::ranges::stable_sort(fragment.Children, {}, key);
      }

      /// @brief How far an item of @p itemSize goes into an alignment container @p containerSize long, at its
      /// end: with `safe`, never past its start.
      KRYS_NODISCARD static LayoutUnit GridOverflowAlignmentOffset(css::used::OverflowAlignment overflow,
                                                                   LayoutUnit containerSize,
                                                                   LayoutUnit itemSize) noexcept
      {
        auto offset = containerSize - itemSize;
        return overflow == css::used::OverflowAlignment::Safe ? std::max(0_lu, offset) : offset;
      }

      /// @brief Lays a grid container's items out in its content box, @p width wide and @p definiteHeight
      /// high if that's definite, or else between @p minHeight and @p maxHeight, at @p contentOrigin in its
      /// border box, as the render tree does: its tracks sized, each item in its grid area, aligned by its
      /// self alignment, baseline alignment included, or its auto margins, and its baselines from them.
      /// Absolutely positioned children's static positions are its content box's start, and their grid
      /// areas are kept for when it's their containing block.
      /// @see https://drafts.csswg.org/css-grid-2/#layout-algorithm
      KRYS_NODISCARD FlexContentLayout LayoutGridItems(const ElementBox &container, LayoutUnit width,
                                                       Maybe<LayoutUnit> definiteHeight,
                                                       Maybe<LayoutUnit> minHeight,
                                                       Maybe<LayoutUnit> maxHeight, LayoutPoint contentOrigin,
                                                       PlacedFloats &floats, BoxFragment &fragment) noexcept
      {
        const auto &style = container.Style();
        // Absolutely positioned children aren't items.
        for (auto *child = container.FirstChild(); child; child = child->NextSibling())
        {
          const auto &childBox = Downcast<ElementBox>(*child);
          if (childBox.IsOutOfFlowPositioned())
          {
            BoxFragment placeholder;
            placeholder.GeneratingBox = ShareCheckedPtr<const Box>(&childBox);
            placeholder.BorderBoxRect = LayoutRect(contentOrigin, LayoutSize {});
            fragment.Children.push_back(krys::move(placeholder));
          }
        }
        GridMeasurer measurer(*this, floats);
        auto tracks = GridTrackSizer::Layout(container, measurer, SubgridParentOf(container), width,
                                             definiteHeight, minHeight, maxHeight);
        _alignmentStartOverflows.insert_or_assign(
          &container, LayoutSize(std::max(0_lu, -tracks.Columns.Positions.front()),
                                 std::max(0_lu, -tracks.Rows.Positions.front())));
        // A masonry container's or a subgrid's scrollable overflow doesn't take its tracks in, as the render
        // tree has it.
        if (!tracks.MasonryAxis && !IsGridSubgrid(container, css::GridTrackSizingDirection::Columns)
            && !IsGridSubgrid(container, css::GridTrackSizingDirection::Rows))
        {
          _gridTrackExtents.insert_or_assign(
            &container, LayoutSize(tracks.Columns.Positions.back(), tracks.Rows.Positions.back()));
        }
        for (const auto &outOfFlow : tracks.OutOfFlowItems)
        {
          _gridOutOfFlowAreas.insert_or_assign(
            outOfFlow.Box,
            GridOutOfFlowArea {contentOrigin, width, style.GetWritingMode().IsBidiLTR(), outOfFlow});
        }
        auto leftToRight = style.GetWritingMode().IsBidiLTR();
        auto result = FlexContentLayout {tracks.ContentHeight};

        // What the container's baselines come from.
        struct GridBaselineItem
        {
          GridArea Area;
          bool AlignsByBaseline {false};
          css::used::SelfPosition Alignment;
          LayoutUnit Top;
          LayoutUnit Height;
          Maybe<LayoutUnit> FirstBaseline;
          Maybe<LayoutUnit> LastBaseline;
        };

        List<GridBaselineItem> baselineItems;
        auto masonryRows = tracks.MasonryAxis == css::GridTrackSizingDirection::Rows;
        auto masonryColumns = tracks.MasonryAxis == css::GridTrackSizingDirection::Columns;
        for (const auto &[item, area, alignGroupAscent, justifyGroupAscent, alignShim, justifyShim,
                          masonryOffset] : tracks.Items)
        {
          const auto &itemStyle = item->Style();
          // Along a masonry axis, an item is laid out in the container's content box and its area is its own
          // margin box, at its offset from its track's start.
          auto areaWidth = masonryColumns ? width : tracks.Columns.AreaBreadth(area.Columns);
          auto areaHeight = tracks.Rows.AreaBreadth(area.Rows);
          auto laidOut = LayOutGridItem(container, *item, areaWidth,
                                        masonryRows ? null : Maybe<LayoutUnit>(areaHeight), floats);
          auto size = laidOut.Fragment.BorderBoxRect.Size();
          auto margin = GridItemEdges(*item, areaWidth).Margin;
          auto [columnStart, columnEnd] = tracks.Columns.AreaPosition(area.Columns);
          auto [rowStart, rowEnd] = tracks.Rows.AreaPosition(area.Rows);
          if (masonryRows)
          {
            rowStart = tracks.Rows.Positions.front() + masonryOffset;
            rowEnd = rowStart + margin.Top + size.Height() + margin.Bottom;
            areaHeight = rowEnd - rowStart;
          }
          if (masonryColumns)
          {
            columnStart = tracks.Columns.Positions.front() + masonryOffset;
            columnEnd = columnStart + margin.Left + size.Width() + margin.Right;
            areaWidth = columnEnd - columnStart;
          }

          // Auto margins take what the area leaves in their axis, shared if both are auto.
          auto &marginStart = leftToRight ? margin.Left : margin.Right;
          auto &marginEnd = leftToRight ? margin.Right : margin.Left;
          auto startIsAuto = (leftToRight ? BlockLayoutMargin(*item, LogicalBoxSide::LogicalLeft)
                                          : BlockLayoutMargin(*item, LogicalBoxSide::LogicalRight))
                               .IsAuto();
          auto endIsAuto = (leftToRight ? BlockLayoutMargin(*item, LogicalBoxSide::LogicalRight)
                                        : BlockLayoutMargin(*item, LogicalBoxSide::LogicalLeft))
                             .IsAuto();
          auto resolveAutoMargins =
            [](LayoutUnit available, bool startAuto, bool endAuto, LayoutUnit &start, LayoutUnit &end)
          {
            if (available <= 0)
            {
              return;
            }
            if (startAuto && endAuto)
            {
              start = available / 2;
              end = available / 2;
            }
            else if (startAuto)
            {
              start = available;
            }
            else if (endAuto)
            {
              end = available;
            }
          };
          resolveAutoMargins(areaWidth - size.Width() - marginStart - marginEnd, startIsAuto, endIsAuto,
                             marginStart, marginEnd);
          auto topIsAuto = itemStyle.MarginBefore().IsAuto();
          auto bottomIsAuto = itemStyle.MarginAfter().IsAuto();
          resolveAutoMargins(areaHeight - size.Height() - margin.Top - margin.Bottom, topIsAuto, bottomIsAuto,
                             margin.Top, margin.Bottom);

          // Along each axis from the area's start, by its self alignment unless it has auto margins there. An
          // item aligned by its baseline goes to the end its group is aligned at, moved by its baseline shim:
          // how much further the group's largest ascent goes than its own, as laid out. Without others to
          // align with, it goes to its own start, or end for `last baseline`.
          // @see https://drafts.csswg.org/css-align-3/#baseline-align-self
          auto laidOutItem = GridLaidOutItem {size.Width(),
                                              size.Height(),
                                              laidOut.FirstBaseline,
                                              laidOut.LastBaseline,
                                              laidOut.FirstBaselineAcross,
                                              laidOut.LastBaselineAcross};
          auto axisOffset = [&](css::GridTrackSizingDirection direction, bool hasAutoMargins,
                                LayoutUnit areaStart, LayoutUnit areaEnd, LayoutUnit itemSize,
                                LayoutUnit marginBefore, LayoutUnit marginAfter,
                                Maybe<LayoutUnit> groupAscent, Maybe<LayoutUnit> sharedShim)
          {
            auto start = areaStart + marginBefore;
            if (hasAutoMargins)
            {
              return start;
            }
            auto alignment =
              GridItemAlignment(container, *item, direction == css::GridTrackSizingDirection::Columns);
            auto position = alignment.Position();
            auto offset = GridOverflowAlignmentOffset(alignment.Overflow(), areaEnd - areaStart,
                                                      itemSize + marginBefore + marginAfter);
            switch (position)
            {
              case css::used::SelfPosition::Center:
              case css::used::SelfPosition::AnchorCenter: return start + offset / 2;
              case css::used::SelfPosition::End:          return start + offset;
              case css::used::SelfPosition::Baseline:
              case css::used::SelfPosition::LastBaseline:
              {
                if (!groupAscent && !sharedShim)
                {
                  auto goesToStart = GridItemStartsWithGrid(container, *item, direction)
                                     == (position == css::used::SelfPosition::Baseline);
                  return goesToStart ? start : start + std::max(0_lu, offset);
                }
                auto baseline = GridItemBaselineIn(container, *item, direction, position, laidOutItem,
                                                   marginBefore, marginAfter);
                auto shim = sharedShim ? *sharedShim : *groupAscent - baseline.Ascent;
                return baseline.IsFromEnd ? start + offset - shim : start + shim;
              }
              default: return start;
            }
          };
          auto rowAxisOffset =
            axisOffset(css::GridTrackSizingDirection::Columns, startIsAuto || endIsAuto, columnStart,
                       columnEnd, size.Width(), marginStart, marginEnd, justifyGroupAscent, justifyShim);
          auto columnAxisOffset =
            axisOffset(css::GridTrackSizingDirection::Rows, topIsAuto || bottomIsAuto, rowStart, rowEnd,
                       size.Height(), margin.Top, margin.Bottom, alignGroupAscent, alignShim);
          // Columns run from the right in a right-to-left container.
          auto location = LayoutPoint(leftToRight ? contentOrigin.X() + rowAxisOffset
                                                  : contentOrigin.X() + width - rowAxisOffset - size.Width(),
                                      contentOrigin.Y() + columnAxisOffset);
          _layoutState->EnsureGeometryForBox(*item).SetTopLeft(location);
          result.ItemsBottom = std::max(result.ItemsBottom, location.Y() + size.Height() + margin.Bottom);
          auto columnAxisAlignment = GridItemAlignment(container, *item, false).Position();
          baselineItems.push_back({area,
                                   (columnAxisAlignment == css::used::SelfPosition::Baseline
                                    || columnAxisAlignment == css::used::SelfPosition::LastBaseline)
                                     && !topIsAuto && !bottomIsAuto,
                                   columnAxisAlignment, location.Y(), size.Height(), laidOut.FirstBaseline,
                                   laidOut.LastBaseline});
          // Relative positioning moves the item where it's painted.
          location.Move(RelativePositionOffset(*item, areaWidth, areaHeight));
          laidOut.Fragment.BorderBoxRect = LayoutRect(location, size);
          fragment.Children.push_back(krys::move(laidOut.Fragment));
        }
        if (auto *columns = PaginatingColumns(container);
            columns && !columns->Flow.IsRestarting() && baselineItems.empty())
        {
          // With no items, its columns break its height anywhere.
          auto flowTop = FlowTopOf(container) + contentOrigin.Y();
          result.Height = columns->Flow.Fill(flowTop, flowTop + result.Height, true) - flowTop;
        }
        else if (columns && !columns->Flow.IsRestarting())
        {
          List<ColumnRow> rows;
          if (masonryRows)
          {
            // Its tracks have rows of their own, so its items go in columns each by itself.
            rows.push_back({contentOrigin.Y(), tracks.ContentHeight});
          }
          else
          {
            for (uint32 index = 0; index < tracks.Rows.Sizes.size(); ++index)
            {
              auto [rowStart, rowEnd] =
                tracks.Rows.AreaPosition(GridSpan::TranslatedDefiniteGridSpan(index, index + 1));
              rows.push_back({contentOrigin.Y() + rowStart, rowEnd - rowStart, tracks.Rows.AreFixed[index]});
            }
          }
          auto firstItem = fragment.Children.size() - baselineItems.size();
          for (size_t index = 0; index < baselineItems.size(); ++index)
          {
            const auto &[item, area, alignGroupAscent, justifyGroupAscent, alignShim, justifyShim,
                         masonryOffset] = tracks.Items[index];
            auto &placed = baselineItems[index];
            auto rowItem = ColumnRowItem {item, &fragment.Children[firstItem + index], &placed.Top,
                                          &placed.FirstBaseline, &placed.LastBaseline};
            rowItem.ContainingBlockWidth = masonryColumns ? width : tracks.Columns.AreaBreadth(area.Columns);
            if (!masonryRows)
            {
              rowItem.ContainingBlockHeight = tracks.Rows.AreaBreadth(area.Rows);
              rowItem.LastRow = area.Rows.EndLine() - 1;
            }
            rowItem.Margin = GridItemEdges(*item, rowItem.ContainingBlockWidth).Margin;
            rowItem.IsStretched = !masonryRows && placed.Alignment == css::used::SelfPosition::Stretch
                                  && BlockLayoutFlowHeight(*item).IsAuto()
                                  && !BlockLayoutMargin(*item, LogicalBoxSide::BlockStart).IsAuto()
                                  && !BlockLayoutMargin(*item, LogicalBoxSide::BlockEnd).IsAuto();
            rows[masonryRows ? 0 : area.Rows.StartLine()].Items.push_back(krys::move(rowItem));
          }
          auto unbrokenEnd = rows.back().Top + rows.back().Height;
          auto unbrokenRows = rows;
          auto end = PlaceRowsInColumns(*columns, container, contentOrigin.Y(), rows);
          _endsOfRows.insert_or_assign(&container, end);
          result.Height += end - unbrokenEnd;
          // The areas of absolutely positioned boxes go where the columns have their rows.
          for (const auto &outOfFlow : tracks.OutOfFlowItems)
          {
            auto &area = _gridOutOfFlowAreas.find(outOfFlow.Box)->second.Item;
            for (size_t index = 0; index < rows.size() && !columns->Flow.IsRestarting(); ++index)
            {
              auto top = unbrokenRows[index].Top - contentOrigin.Y();
              if (outOfFlow.RowStart == top)
              {
                area.RowStart = rows[index].Top - contentOrigin.Y();
              }
              if (outOfFlow.RowEnd == top + unbrokenRows[index].Height)
              {
                area.RowEnd = rows[index].Top + rows[index].Height - contentOrigin.Y();
              }
            }
          }
          for (size_t index = 0; index < baselineItems.size(); ++index)
          {
            baselineItems[index].Height = fragment.Children[firstItem + index].BorderBoxRect.Height();
          }
        }
        SortByOrder(container, fragment);

        // The container's first baseline is that of the first item in its first row, by columns, that's
        // aligned by its first baseline there, or else of the first item in that row; its last baseline the
        // same in its last row, from the last column; each the item's own baseline, or else its border box's
        // bottom, as the render tree has it.
        // @see https://drafts.csswg.org/css-grid-2/#grid-baselines
        auto rowCount = static_cast<uint32>(tracks.Rows.Sizes.size());
        auto columnCount = static_cast<uint32>(tracks.Columns.Sizes.size());
        if (!baselineItems.empty() && !container.IsLayoutContainmentBox())
        {
          auto baselineItemOf = [&](bool first) -> const GridBaselineItem *
          {
            auto row = first ? 0u : rowCount - 1;
            const GridBaselineItem *fallback = nullptr;
            for (uint32 index = 0; index < columnCount; ++index)
            {
              auto column = first ? index : columnCount - index - 1;
              for (const auto &candidate : baselineItems)
              {
                const auto &rows = candidate.Area.Rows;
                const auto &columns = candidate.Area.Columns;
                if (row < rows.StartLine() || row >= rows.EndLine() || column < columns.StartLine()
                    || column >= columns.EndLine())
                {
                  continue;
                }
                // Its alignment context is its first row for `baseline`, its last for `last baseline`.
                if (candidate.AlignsByBaseline
                    && row
                         == (candidate.Alignment == css::used::SelfPosition::Baseline
                               ? candidate.Area.Rows.StartLine()
                               : candidate.Area.Rows.EndLine() - 1))
                {
                  return &candidate;
                }
                if (!fallback)
                {
                  fallback = &candidate;
                }
              }
            }
            return fallback;
          };
          auto baselineOf = [&](const GridBaselineItem *item,
                                const Maybe<LayoutUnit> &own) -> Maybe<LayoutUnit>
          {
            if (!item)
            {
              return null;
            }
            return LayoutUnit(item->Top.ToInt())
                   + own.value_or(SynthesizedItemBaseline(container, item->Height));
          };
          const auto *firstItem = baselineItemOf(true);
          const auto *lastItem = baselineItemOf(false);
          result.FirstBaseline = baselineOf(firstItem, firstItem ? firstItem->FirstBaseline : null);
          result.LastBaseline = baselineOf(lastItem, lastItem ? lastItem->LastBaseline : null);
        }
        return result;
      }

      /// @brief A flex line: its items, and where it goes along the cross axis and how much of it it takes.
      struct FlexLineLayout
      {
        List<FlexItemLayout> Items;
        LayoutUnit CrossOffset;
        LayoutUnit CrossSize;
      };

      /// @brief Freezes @p items, whose flexed sizes are settled, taking them out of the free space and the
      /// flex factors the rest share.
      static void FreezeFlexItems(const List<FlexItemLayout *> &items, LayoutUnit &freeSpace,
                                  double &totalGrow, double &totalShrink,
                                  double &totalWeightedShrink) noexcept
      {
        for (auto *item : items)
        {
          const auto &style = item->Box->Style();
          freeSpace -= item->FlexedSize - item->BaseSize;
          totalGrow -= style.FlexGrow().Value;
          totalShrink -= style.FlexShrink().Value;
          totalWeightedShrink =
            std::max(0.0, totalWeightedShrink - style.FlexShrink().Value * item->BaseSize.ToDouble());
          item->Frozen = true;
        }
      }

      /// @brief Resolves the flexible lengths of @p line's items in a main size @p mainSize with @p gap
      /// between the items, as the render tree does: the inflexible ones are frozen at their hypothetical
      /// sizes, and the rest share the free space by their flex factors, scaled by their base sizes when
      /// shrinking, until none breaks its limits.
      /// @see https://drafts.csswg.org/css-flexbox-1/#resolve-flexible-lengths
      static void ResolveFlexibleLengths(FlexLineLayout &line, LayoutUnit mainSize, LayoutUnit gap) noexcept
      {
        auto gaps = gap * static_cast<int32>(line.Items.size() - 1);
        auto sumBase = gaps;
        auto sumHypothetical = gaps;
        double totalGrow = 0;
        double totalShrink = 0;
        double totalWeightedShrink = 0;
        for (const auto &item : line.Items)
        {
          const auto &style = item.Box->Style();
          sumBase += item.BaseSize + item.MainBorderAndPadding + item.MainMargins();
          sumHypothetical += item.HypotheticalSize + item.MainBorderAndPadding + item.MainMargins();
          totalGrow += style.FlexGrow().Value;
          totalShrink += style.FlexShrink().Value;
          totalWeightedShrink += style.FlexShrink().Value * item.BaseSize.ToDouble();
        }
        auto grows = sumHypothetical < mainSize;
        auto freeSpace = mainSize - sumBase;
        List<FlexItemLayout *> inflexible;
        for (auto &item : line.Items)
        {
          const auto &style = item.Box->Style();
          auto factor = grows ? style.FlexGrow().Value : style.FlexShrink().Value;
          if (!factor || (grows && item.BaseSize > item.HypotheticalSize)
              || (!grows && item.BaseSize < item.HypotheticalSize))
          {
            item.FlexedSize = item.HypotheticalSize;
            inflexible.push_back(&item);
          }
        }
        FreezeFlexItems(inflexible, freeSpace, totalGrow, totalShrink, totalWeightedShrink);
        auto initialFreeSpace = freeSpace;
        while (true)
        {
          // Flex factors summing to less than 1 take only that share of the free space.
          auto sumFactors = grows ? totalGrow : totalShrink;
          if (sumFactors > 0 && sumFactors < 1)
          {
            auto fractional = LayoutUnit(initialFreeSpace.ToDouble() * sumFactors);
            if (fractional.Abs() < freeSpace.Abs())
            {
              freeSpace = fractional;
            }
          }
          auto totalViolation = 0_lu;
          auto usedFreeSpace = 0_lu;
          List<FlexItemLayout *> minViolations;
          List<FlexItemLayout *> maxViolations;
          for (auto &item : line.Items)
          {
            if (item.Frozen)
            {
              continue;
            }
            const auto &style = item.Box->Style();
            auto size = item.BaseSize;
            double extra = 0;
            if (freeSpace > 0 && totalGrow > 0 && grows && std::isfinite(totalGrow))
            {
              extra = freeSpace.ToDouble() * style.FlexGrow().Value / totalGrow;
            }
            else if (freeSpace < 0 && totalWeightedShrink > 0 && !grows && std::isfinite(totalWeightedShrink)
                     && style.FlexShrink().Value)
            {
              extra = freeSpace.ToDouble() * style.FlexShrink().Value * item.BaseSize.ToDouble()
                      / totalWeightedShrink;
            }
            if (std::isfinite(extra))
            {
              size += LayoutUnit::FromFloatRound(static_cast<float>(extra));
            }
            auto constrained = item.ConstrainedSize(size);
            item.FlexedSize = constrained;
            usedFreeSpace += constrained - item.BaseSize;
            auto violation = constrained - size;
            if (violation > 0)
            {
              minViolations.push_back(&item);
            }
            else if (violation < 0)
            {
              maxViolations.push_back(&item);
            }
            totalViolation += violation;
          }
          if (!totalViolation)
          {
            return;
          }
          FreezeFlexItems(totalViolation < 0 ? maxViolations : minViolations, freeSpace, totalGrow,
                          totalShrink, totalWeightedShrink);
        }
      }

      /// @brief A flex item's minimum and maximum widths with its margins, for its container's: its border
      /// box's, and its margins that don't depend on the container's width.
      KRYS_NODISCARD IntrinsicWidths FlexItemOuterIntrinsicWidths(const ElementBox &item) noexcept
      {
        auto widths = BorderBoxIntrinsicWidths(item);
        auto margin = ResolveBlockLayoutBoxEdges(item, 0_lu).Margin;
        return {widths.Minimum + margin.Left + margin.Right, widths.Maximum + margin.Left + margin.Right};
      }

      /// @brief How the item of style @p itemStyle in a flex container of style @p style is aligned along the
      /// cross axis.
      /// @see https://drafts.csswg.org/css-flexbox-1/#align-items-property
      KRYS_NODISCARD static css::used::SelfAlignment
        FlexItemAlignment(const css::ComputedStyle &style, const css::ComputedStyle &itemStyle) noexcept
      {
        auto isColumn = css::computed::IsColumnDirection(style.FlexDirection());
        return css::ToUsed<css::used::SelfAlignment>(
          itemStyle.AlignSelf(), style.AlignItems(),
          css::used::SelfAlignment {css::used::SelfPosition::Stretch},
          css::used::SelfAlignmentContext {isColumn ? LogicalBoxAxis::Inline : LogicalBoxAxis::Block,
                                           style.GetWritingMode(), itemStyle.GetWritingMode(),
                                           style.FlexWrap() == css::computed::FlexWrap::Reverse});
      }

      /// @brief @p item's edges in a flex container @p width wide: an orthogonal item's borders, padding and
      /// scrollbars, which are on its own sides, on its flow's.
      KRYS_NODISCARD BlockLayoutBoxEdges FlexItemEdges(const ElementBox &item,
                                                       LayoutUnit width) const noexcept
      {
        auto edges = ItemBoxEdges(item, width);
        edges.Border = BlockLayoutEdgesOnFlowSides(item, edges.Border);
        edges.Padding = BlockLayoutEdgesOnFlowSides(item, edges.Padding);
        edges.Scrollbar = BlockLayoutEdgesOnFlowSides(item, ScrollbarSpace(item));
        return edges;
      }

      /// @brief The content height of @p item, with the edges @p edges, in the flex container @p container,
      /// @p containerHeight high if that's definite, before it's laid out: its container's, if it's stretched
      /// in a single row that high, which makes it definite; else nothing.
      /// @see https://drafts.csswg.org/css-flexbox-1/#definite-sizes
      KRYS_NODISCARD static Maybe<LayoutUnit>
        StretchedFlexItemHeight(const ElementBox &container, const ElementBox &item,
                                const BlockLayoutBoxEdges &edges, Maybe<LayoutUnit> containerHeight) noexcept
      {
        const auto &style = container.Style();
        if (!containerHeight || css::computed::IsColumnDirection(style.FlexDirection())
            || style.FlexWrap() != css::computed::FlexWrap::NoWrap || !BlockLayoutFlowHeight(item).IsAuto()
            || BlockLayoutMargin(item, LogicalBoxSide::BlockStart).IsAuto()
            || BlockLayoutMargin(item, LogicalBoxSide::BlockEnd).IsAuto()
            || FlexItemAlignment(style, item.Style()).Position() != css::used::SelfPosition::Stretch)
        {
          return null;
        }
        auto borderAndPadding = edges.VerticalBorderAndPadding();
        auto heightFromStyle = [&](const auto &size)
        {
          return BlockLayoutSizeLessScrollbars(size, containerHeight, borderAndPadding,
                                               edges.Scrollbar.Top + edges.Scrollbar.Bottom, item.Style());
        };
        return BlockLayoutNonNegative(BlockLayoutClamp(
          *containerHeight - edges.Margin.Top - edges.Margin.Bottom - borderAndPadding,
          heightFromStyle(BlockLayoutFlowMinHeight(item)), heightFromStyle(BlockLayoutFlowMaxHeight(item))));
      }

      /// @brief A flex container's minimum and maximum content widths, as the render tree measures them: in a
      /// row, its items side by side (or for the minimum, if it wraps, the widest); in a column, the widest.
      /// @see https://drafts.csswg.org/css-flexbox-1/#intrinsic-cross-sizes
      KRYS_NODISCARD IntrinsicWidths FlexIntrinsicWidths(const ElementBox &container) noexcept
      {
        const auto &style = container.Style();
        auto isRow = css::computed::IsRowDirection(style.FlexDirection());
        auto wraps = style.FlexWrap() != css::computed::FlexWrap::NoWrap;
        auto widths = IntrinsicWidths {};
        auto count = 0;
        // `margin-trim` leaves out the first item's inline start margin and the last's inline end one.
        const ElementBox *first = nullptr;
        const ElementBox *last = nullptr;
        for (auto *child = container.FirstChild(); child; child = child->NextSibling())
        {
          if (child->IsFlexItem())
          {
            first = first ? first : &Downcast<ElementBox>(*child);
            last = &Downcast<ElementBox>(*child);
          }
        }
        const auto &marginTrim = style.MarginTrim();
        for (auto *child = container.FirstChild(); child; child = child->NextSibling())
        {
          const auto &item = Downcast<ElementBox>(*child);
          if (!item.IsFlexItem())
          {
            continue;
          }
          ++count;
          auto stretchedHeight = StretchedFlexItemHeight(container, item, FlexItemEdges(item, 0_lu),
                                                         _definiteContentHeights[&container]);
          auto itemWidths = WithKnownHeights(item, {null, stretchedHeight},
                                             [&] { return FlexItemOuterIntrinsicWidths(item); });
          auto margin = ResolveBlockLayoutBoxEdges(item, 0_lu).Margin;
          auto leftToRight = style.GetWritingMode().IsBidiLTR();
          auto trimmed = 0_lu;
          if (&item == first && marginTrim.Contains(css::computed::MarginTrimSide::InlineStart))
          {
            trimmed += leftToRight ? margin.Left : margin.Right;
          }
          if (&item == last && marginTrim.Contains(css::computed::MarginTrimSide::InlineEnd))
          {
            trimmed += leftToRight ? margin.Right : margin.Left;
          }
          itemWidths = {itemWidths.Minimum - trimmed, itemWidths.Maximum - trimmed};
          if (!isRow)
          {
            widths.Minimum = std::max(widths.Minimum, itemWidths.Minimum);
            widths.Maximum = std::max(widths.Maximum, itemWidths.Maximum);
            continue;
          }
          widths.Maximum += itemWidths.Maximum;
          widths.Minimum =
            wraps ? std::max(widths.Minimum, itemWidths.Minimum) : widths.Minimum + itemWidths.Minimum;
        }
        if (isRow && count > 1)
        {
          // Percentages of the container's width don't resolve while it's measured.
          auto gaps = FlexGap(style.ColumnGap(), 0_lu, style) * (count - 1);
          widths.Maximum += gaps;
          if (!wraps)
          {
            widths.Minimum += gaps;
          }
        }
        widths.Maximum = std::max(widths.Minimum, widths.Maximum);
        return {std::max(0_lu, widths.Minimum), std::max(0_lu, widths.Maximum)};
      }

      /// @brief Has percentages of the height @p item is flexed to not resolve while what's returned lives,
      /// if that isn't definite: only in a column of definite height, @p containerHeight, or from a definite
      /// flex basis, is it.
      /// @see https://drafts.csswg.org/css-flexbox-1/#definite-sizes
      KRYS_NODISCARD auto MarkIndefiniteFlexedHeight(const FlexItemLayout &item,
                                                     Maybe<LayoutUnit> containerHeight) noexcept
      {
        const auto *box = item.InColumn && !containerHeight && !item.DefiniteBasis ? item.Box : nullptr;
        if (box)
        {
          _indefiniteFlexedHeights.insert(box);
        }
        return MakeScopeExit(
          [this, box]
          {
            if (box)
            {
              _indefiniteFlexedHeights.erase(box);
            }
          });
      }

      /// @brief Lays @p item out at its flexed size in a flex container @p width wide and @p containerHeight
      /// high, if that's definite; in a row, @p innerHeight high if it's given.
      KRYS_NODISCARD LaidOutBlockBox LayOutFlexedItem(const FlexItemLayout &item, LayoutUnit width,
                                                      Maybe<LayoutUnit> containerHeight,
                                                      Maybe<LayoutUnit> innerHeight,
                                                      PlacedFloats &floats) noexcept
      {
        auto marksIndefinite = MarkIndefiniteFlexedHeight(item, containerHeight);
        return item.InColumn ? LayoutBlockBox(*item.Box, width, containerHeight, 0_lu, 0_lu, floats, null,
                                              item.CrossSize, item.FlexedSize)
                             : LayoutBlockBox(*item.Box, width, containerHeight, 0_lu, 0_lu, floats, null,
                                              item.FlexedSize, innerHeight);
      }

      /// @brief Lays out the items of @p container, a flex container whose content box is @p width wide, and
      /// @p definiteHeight high if that's definite (with @p minHeight and @p maxHeight limiting an auto one),
      /// at @p contentOrigin in its border box, as the render tree does, adding their fragments to
      /// @p fragment in their order; and returns the height its content asks for and its baselines.
      /// @see https://drafts.csswg.org/css-flexbox-1/#layout-algorithm
      KRYS_NODISCARD FlexContentLayout LayoutFlexItems(const ElementBox &container, LayoutUnit width,
                                                       Maybe<LayoutUnit> definiteHeight,
                                                       Maybe<LayoutUnit> minHeight,
                                                       Maybe<LayoutUnit> maxHeight, LayoutPoint contentOrigin,
                                                       PlacedFloats &floats, BoxFragment &fragment) noexcept
      {
        const auto &style = container.Style();
        // What percentages of its height are of: none if it's flexed to one that isn't definite.
        auto percentageHeight = _indefiniteFlexedHeights.contains(&container) ? null : definiteHeight;
        auto direction = style.FlexDirection();
        auto isColumn = css::computed::IsColumnDirection(direction);
        auto reversed = direction == css::computed::FlexDirection::RowReverse
                        || direction == css::computed::FlexDirection::ColumnReverse;
        // The main axis runs from the end: up in a reversed column; leftwards in a right-to-left row, or a
        // left-to-right reversed one.
        auto flipped = isColumn ? reversed : style.GetWritingMode().IsBidiLTR() == reversed;
        // A right-to-left column's cross axis runs leftwards.
        auto crossFlipped = isColumn && !style.GetWritingMode().IsBidiLTR();
        auto wraps = style.FlexWrap() != css::computed::FlexWrap::NoWrap;
        auto wrapReverse = style.FlexWrap() == css::computed::FlexWrap::Reverse;
        // Column gaps are between items in a row, and between lines in a column.
        auto columnGap = FlexGap(style.ColumnGap(), width, style);
        auto rowGap = FlexGap(style.RowGap(), definiteHeight.value_or(0_lu), style);
        auto itemGap = isColumn ? rowGap : columnGap;
        auto lineGap = isColumn ? columnGap : rowGap;

        // The items in their order; absolutely positioned children aren't items.
        List<const ElementBox *> children;
        for (auto *child = container.FirstChild(); child; child = child->NextSibling())
        {
          const auto &childBox = Downcast<ElementBox>(*child);
          if (childBox.IsOutOfFlowPositioned())
          {
            BoxFragment placeholder;
            placeholder.GeneratingBox = ShareCheckedPtr<const Box>(&childBox);
            placeholder.BorderBoxRect = LayoutRect(contentOrigin, LayoutSize {});
            fragment.Children.push_back(krys::move(placeholder));
            continue;
          }
          if (childBox.IsRenderedLegend())
          {
            continue;
          }
          children.push_back(&childBox);
        }
        std::ranges::stable_sort(children, {},
                                 [](const ElementBox *child) { return child->Style().Order().Value; });

        // The inner width a size of an item's style gives it.
        auto innerWidthFromStyle = [&](const FlexItemLayout &item, const auto &size) -> Maybe<LayoutUnit>
        {
          const auto &[margin, border, padding, scrollbar] = item.Edges;
          auto borderAndPadding = item.Edges.HorizontalBorderAndPadding();
          auto scrollbars = scrollbar.Left + scrollbar.Right;
          const auto &itemStyle = item.Box->Style();
          auto content = BlockLayoutSizeLessScrollbars(size, width, borderAndPadding, scrollbars, itemStyle);
          if (!content)
          {
            // An intrinsic sizing keyword's, with the container's width less the item's margins available.
            content =
              IntrinsicKeywordWidth(*item.Box, size, width - margin.Left - margin.Right - borderAndPadding);
          }
          return content ? Maybe<LayoutUnit>(*content + scrollbars) : null;
        };
        // In a column, an item is as wide as its width says, or else, stretched in a single line, as its
        // container, or else as its content: within its min and max widths.
        auto columnItemWidth = [&](const FlexItemLayout &item) -> LayoutUnit
        {
          const auto &child = *item.Box;
          const auto &margin = item.Edges.Margin;
          auto crossWidth = innerWidthFromStyle(item, BlockLayoutFlowWidth(child));
          if (!crossWidth)
          {
            auto borderAndPadding = item.Edges.HorizontalBorderAndPadding() - item.Edges.Scrollbar.Left
                                    - item.Edges.Scrollbar.Right;
            auto available = width - margin.Left - margin.Right;
            // A replaced item keeps its own width until stretch alignment widens it, as the render tree has
            // it.
            auto stretches = !wraps && !child.IsReplacedBox()
                             && item.Alignment.Position() == css::used::SelfPosition::Stretch
                             && !BlockLayoutMargin(child, LogicalBoxSide::LogicalLeft).IsAuto()
                             && !BlockLayoutMargin(child, LogicalBoxSide::LogicalRight).IsAuto();
            if (stretches)
            {
              crossWidth = std::max(0_lu, available - borderAndPadding);
            }
            else if (auto known = _knownHeights.find(&child);
                     child.IsReplacedBox() && !BlockLayoutIsOrthogonal(child)
                     && ReplacedNaturalRatio(child, style.GetWritingMode()) && !child.HasNaturalWidth()
                     && !child.HasNaturalHeight())
            {
              // One with only a ratio fills the container, or is as wide as that makes its flexed height.
              auto flexedHeight = known == _knownHeights.end() ? null : known->second.Content;
              crossWidth = flexedHeight ? LayoutUnit(flexedHeight->ToDouble()
                                                     * *ReplacedNaturalRatio(child, style.GetWritingMode()))
                                        : std::max(0_lu, available - borderAndPadding);
            }
            else
            {
              auto intrinsic = BorderBoxIntrinsicWidths(child);
              crossWidth =
                std::min(std::max(intrinsic.Minimum, available), intrinsic.Maximum) - borderAndPadding;
            }
          }
          crossWidth =
            BlockLayoutClamp(*crossWidth, innerWidthFromStyle(item, BlockLayoutFlowMinWidth(child)),
                             innerWidthFromStyle(item, BlockLayoutFlowMaxWidth(child)));
          // A table is never narrower than its content.
          return child.Style().Display() == css::computed::Display::Table
                   ? std::max(*crossWidth, ContentIntrinsicWidths(child).Minimum)
                   : *crossWidth;
        };
        // A row's height, if it's definite, which stretched items take.
        auto rowHeight = isColumn ? null : _definiteContentHeights[&container];

        // Each item's flex base size and hypothetical main size: its flex basis, or its main size, if
        // definite, and else its content's (its maximum content width in a row, its height laid out at its
        // cross size in a column); limited by its min and max sizes, an auto min size being its content's
        // minimum (or its specified size, if less), unless it's a scroll container.
        // @see https://drafts.csswg.org/css-flexbox-1/#algo-main-item
        // @see https://drafts.csswg.org/css-flexbox-1/#min-size-auto
        List<FlexItemLayout> items;
        for (const auto *child : children)
        {
          const auto &itemStyle = child->Style();
          auto item = FlexItemLayout {child, FlexItemEdges(*child, width)};
          item.InColumn = isColumn;
          auto horizontalWithScrollbars = item.Edges.HorizontalBorderAndPadding();
          auto horizontalScrollbars = item.Edges.Scrollbar.Left + item.Edges.Scrollbar.Right;
          auto verticalWithScrollbars = item.Edges.VerticalBorderAndPadding();
          auto verticalScrollbars = item.Edges.Scrollbar.Top + item.Edges.Scrollbar.Bottom;
          // It's measured with the height it's stretched to.
          auto knownHeights = std::exchange(
            _knownHeights[child], BlockLayoutKnownHeights {
                                    null, StretchedFlexItemHeight(container, *child, item.Edges, rowHeight)});
          auto restoreHeights = MakeScopeExit([&] { _knownHeights.insert_or_assign(child, knownHeights); });
          auto innerHeightFromStyle = [&](const auto &size) -> Maybe<LayoutUnit>
          {
            auto content = ContentHeightFromStyle(*child, size, percentageHeight, item.Edges);
            if (!content && BlockLayoutIsOrthogonal(*child))
            {
              // An orthogonal item's is its own width, an intrinsic sizing keyword's too.
              auto available = definiteHeight.value_or(AvailableOrthogonalSize(*child))
                               - item.Edges.Margin.Top - item.Edges.Margin.Bottom - verticalWithScrollbars;
              content = InOwnAxes(*child, [&] { return IntrinsicKeywordWidth(*child, size, available); });
            }
            return content ? Maybe<LayoutUnit>(*content + verticalScrollbars) : null;
          };
          auto innerFromStyle = [&](const auto &size)
          {
            return isColumn ? innerHeightFromStyle(size) : innerWidthFromStyle(item, size);
          };
          const auto &mainSizeStyle = isColumn ? BlockLayoutFlowHeight(*child) : BlockLayoutFlowWidth(*child);
          const auto &minSizeStyle =
            isColumn ? BlockLayoutFlowMinHeight(*child) : BlockLayoutFlowMinWidth(*child);
          auto mainOverflow =
            isColumn ? BlockLayoutBlockOverflow(itemStyle) : BlockLayoutInlineOverflow(itemStyle);
          item.MainBorderAndPadding = isColumn ? verticalWithScrollbars - verticalScrollbars
                                               : horizontalWithScrollbars - horizontalScrollbars;
          item.Alignment = FlexItemAlignment(style, itemStyle);
          auto contentSize = Maybe<LayoutUnit> {};
          if (isColumn)
          {
            // Its minimum and maximum heights don't limit its flex base size, through a ratio either.
            item.CrossSize =
              WithKnownHeights(*child, {.IgnoresLimits = true}, [&] { return columnItemWidth(item); });
            // Its content's height, whatever its own says, with percentages in it unresolved.
            auto isTable = itemStyle.Display() == css::computed::Display::Table;
            auto measuresAuto = !child->IsReplacedBox() && _autoHeightBoxes.insert(child).second;
            auto laidOut =
              LayoutBlockBox(*child, width, null, 0_lu, 0_lu, floats, null, item.CrossSize, null);
            if (measuresAuto)
            {
              _autoHeightBoxes.erase(child);
            }
            if (isTable && !BlockLayoutIsOrthogonal(*child))
            {
              // Its sizes are its grid's, its captions beside them.
              item.MainBorderAndPadding =
                laidOut.Fragment.BorderBoxRect.Height() - laidOut.Fragment.ContentBoxRect.Height();
            }
            // A table's, or an orthogonal item's, is its height.
            contentSize = isTable && BlockLayoutIsOrthogonal(*child)
                            ? InOwnAxes(*child, [&] { return ContentIntrinsicWidths(*child); }).Maximum
                          : isTable || BlockLayoutIsOrthogonal(*child)
                            ? laidOut.Fragment.BorderBoxRect.Height() - item.MainBorderAndPadding
                            : laidOut.ContentHeight + laidOut.Fragment.LegendSpace.Top() + verticalScrollbars;
          }

          // An orthogonal item's content is measured along its own blocks, whatever its size there says.
          auto withAutoHeight = [&](const auto &measure)
          {
            auto measuresAuto =
              !isColumn && BlockLayoutIsOrthogonal(*child) && _autoHeightBoxes.insert(child).second;
            auto size = measure();
            if (measuresAuto)
            {
              _autoHeightBoxes.erase(child);
            }
            return size;
          };
          const auto &basis = itemStyle.FlexBasis();
          auto base = basis.IsAuto() ? innerFromStyle(mainSizeStyle) : null;
          if (!basis.IsAuto())
          {
            if (auto preferred = basis.TryPreferredSize())
            {
              base = withAutoHeight([&] { return innerFromStyle(*preferred); });
            }
          }
          item.DefiniteBasis = base.has_value();
          // An item with a ratio (a replaced item's natural one, or its `aspect-ratio`) and a definite cross
          // size takes its main size from them: its own cross size, or, stretched in a single line, its
          // container's less its margins; the cross axis's min and max sizes, carried through the ratio,
          // limit it.
          // @see https://drafts.csswg.org/css-flexbox-1/#algo-main-item
          auto ratio = Maybe<double> {};
          auto explicitCross = Maybe<LayoutUnit> {};
          auto transferredCross = Maybe<LayoutUnit> {};
          auto replaced =
            child->IsReplacedBox()
              ? Maybe<ReplacedBoxSizer>(std::in_place, *child,
                                        ReplacedSizeBasisOf(*child, width, percentageHeight, item.Edges),
                                        item.Edges, _tree.MissingImage(*child))
              : null;
          auto isReplacedRatio = replaced && replaced->Ratio();
          auto isStyleRatio = !replaced && itemStyle.AspectRatio().HasRatio()
                              && itemStyle.Display() != css::computed::Display::Table;
          if (isReplacedRatio || isStyleRatio)
          {
            // An orthogonal item's ratio is of its own axes.
            auto ownRatio = isReplacedRatio ? *replaced->Ratio() : itemStyle.LogicalAspectRatio();
            auto flowRatio = BlockLayoutIsOrthogonal(*child) ? 1 / ownRatio : ownRatio;
            ratio = isColumn ? 1 / flowRatio : flowRatio;
          }
          // A ratio alone with `box-sizing: border-box` is of the border boxes.
          auto crossBorderAndPadding = isColumn ? horizontalWithScrollbars : verticalWithScrollbars;
          auto ratioOfBorderBox = replaced
                                    ? replaced->IsRatioOfBorderBox()
                                    : isStyleRatio && itemStyle.AspectRatio().IsRatio()
                                        && itemStyle.BoxSizing() == css::computed::BoxSizing::BorderBox;
          auto crossFromStyle = [&](const auto &size) -> Maybe<LayoutUnit>
          {
            auto containerCross = isColumn ? Maybe<LayoutUnit>(width) : definiteHeight;
            if (!size.IsFillAvailable())
            {
              return BlockLayoutContentSize(size, containerCross, crossBorderAndPadding, itemStyle);
            }
            const auto &margin = item.Edges.Margin;
            auto margins = isColumn ? margin.Left + margin.Right : margin.Top + margin.Bottom;
            return containerCross
                     ? Maybe<LayoutUnit>(std::max(0_lu, *containerCross - margins - crossBorderAndPadding))
                     : null;
          };
          if (ratio)
          {
            const auto &crossSizeStyle =
              isColumn ? BlockLayoutFlowWidth(*child) : BlockLayoutFlowHeight(*child);
            auto cross = crossFromStyle(crossSizeStyle);
            explicitCross = cross;
            const auto &margin = item.Edges.Margin;
            auto hasAutoCrossMargins =
              isColumn ? BlockLayoutMargin(*child, LogicalBoxSide::LogicalLeft).IsAuto()
                           || BlockLayoutMargin(*child, LogicalBoxSide::LogicalRight).IsAuto()
                       : itemStyle.MarginBefore().IsAuto() || itemStyle.MarginAfter().IsAuto();
            auto containerCross = isColumn ? Maybe<LayoutUnit>(width) : rowHeight;
            if (!cross && crossSizeStyle.IsAuto() && !wraps && containerCross && !hasAutoCrossMargins
                && item.Alignment.Position() == css::used::SelfPosition::Stretch)
            {
              cross = *containerCross - (isColumn ? margin.Left + margin.Right : margin.Top + margin.Bottom)
                      - crossBorderAndPadding;
            }
            transferredCross = cross;
          }
          auto throughRatio = [&](LayoutUnit cross)
          {
            if (ratioOfBorderBox)
            {
              return std::max(0_lu, LayoutUnit((cross + crossBorderAndPadding).ToDouble() * *ratio)
                                      - item.MainBorderAndPadding);
            }
            return LayoutUnit(cross.ToDouble() * *ratio);
          };
          auto crossLimited = [&](LayoutUnit size)
          {
            if (auto maximum = crossFromStyle(isColumn ? BlockLayoutFlowMaxWidth(*child)
                                                       : BlockLayoutFlowMaxHeight(*child)))
            {
              size = std::min(size, throughRatio(*maximum));
            }
            if (auto minimum = crossFromStyle(isColumn ? BlockLayoutFlowMinWidth(*child)
                                                       : BlockLayoutFlowMinHeight(*child)))
            {
              size = std::max(size, throughRatio(*minimum));
            }
            return size;
          };
          // What its content makes its main size, whatever its style says of that: its ratio's from its width
          // in a column, or in a row, one with a ratio alone is as wide as the container lets it be.
          auto contentMainSize = [&]() -> LayoutUnit
          {
            if (isColumn)
            {
              // A replaced item's natural height is its own, within what its width's limits make of it.
              return replaced && ratio && child->HasNaturalHeight()
                       ? crossLimited(ReplacedNaturalSize(*child, style.GetWritingMode()).Height())
                     : ratio    ? throughRatio(item.CrossSize - horizontalScrollbars)
                     : replaced ? ReplacedNaturalSize(*child, style.GetWritingMode()).Height()
                                : *contentSize;
            }
            if (isReplacedRatio && !BlockLayoutIsOrthogonal(*child) && !child->HasNaturalWidth()
                && !child->HasNaturalHeight())
            {
              return replaced->ContentWidth();
            }
            return withAutoHeight([&] { return PreferredContentWidths(*child).Maximum; })
                   + horizontalScrollbars;
          };
          if (!base && transferredCross)
          {
            base = crossLimited(throughRatio(*transferredCross));
            item.DefiniteBasis = true;
          }
          if (!base)
          {
            base = contentMainSize();
          }
          item.BaseSize = std::max(0_lu, *base);
          // In a row, its minimum content width.
          auto rowContentMinimum = [&]
          {
            auto minimum = withAutoHeight([&] { return ContentIntrinsicWidths(*child).Minimum; });
            return minimum;
          };
          auto limitFromStyle = [&](const auto &size)
          {
            auto limit = innerFromStyle(size);
            return !limit && isColumn && BlockLayoutIsContentSize(size) ? Maybe<LayoutUnit>(contentMainSize())
                                                                        : limit;
          };
          item.MaxSize =
            limitFromStyle(isColumn ? BlockLayoutFlowMaxHeight(*child) : BlockLayoutFlowMaxWidth(*child));
          if (auto minimum = limitFromStyle(minSizeStyle))
          {
            item.MinSize = *minimum;
          }
          else if (minSizeStyle.IsAuto()
                   && (mainOverflow == css::computed::Overflow::Visible
                       || mainOverflow == css::computed::Overflow::Clip))
          {
            // A replaced item's content size is its size through its ratio from a cross size it's given, or
            // else in a column its natural height; and a size through its ratio from a definite cross size
            // caps its minimum, as the render tree has it.
            // An orthogonal item's main axis in a column is its own inline axis, so its minimum content
            // width there.
            auto content = isReplacedRatio && explicitCross ? throughRatio(*explicitCross)
                           : isColumn && BlockLayoutIsOrthogonal(*child)
                             ? InOwnAxes(*child, [&] { return ContentIntrinsicWidths(*child); }).Minimum
                                 + verticalScrollbars
                           : isColumn ? (replaced       ? replaced->ContentHeight()
                                         : isStyleRatio ? std::max(contentMainSize(), *contentSize)
                                                        : *contentSize)
                           : isStyleRatio
                             ? BorderBoxIntrinsicWidths(*child).Minimum - item.MainBorderAndPadding
                             : rowContentMinimum() + horizontalScrollbars;
            if (ratio)
            {
              content = crossLimited(content);
            }
            if (item.MaxSize)
            {
              content = std::min(content, *item.MaxSize);
            }
            if (auto specified = innerFromStyle(mainSizeStyle))
            {
              content = std::min(content, item.MaxSize ? std::min(*specified, *item.MaxSize) : *specified);
            }
            else if (transferredCross && isReplacedRatio)
            {
              content = std::min(content, crossLimited(throughRatio(*transferredCross)));
            }
            item.MinSize = content;
          }
          // A table is never narrower than its minimum width, as the render tree has it.
          if (!isColumn && itemStyle.Display() == css::computed::Display::Table)
          {
            item.MinSize = std::max(item.MinSize, rowContentMinimum());
          }
          item.HypotheticalSize = item.ConstrainedSize(item.BaseSize);
          items.push_back(krys::move(item));
        }

        // The items go into lines, as many as fit in each if it wraps (in a column, in its height or max
        // height), and each line's flexible lengths are resolved in the container's main size: in a column
        // with an auto height, what the line asks for, within its min and max heights.
        // @see https://drafts.csswg.org/css-flexbox-1/#algo-line-break
        auto lineBreakLength =
          isColumn ? (definiteHeight ? definiteHeight : maxHeight) : Maybe<LayoutUnit>(width);
        // `margin-trim` trims the main axis margins at the start and end of each line, an item fitting if its
        // trimmed end margin was all that didn't, and the cross axis margins at the start of the first line
        // and the end of the last, as the render tree has it.
        // @see https://drafts.csswg.org/css-box-4/#margin-trim-flex
        List<FlexLineLayout> lines;
        const auto &marginTrim = style.MarginTrim();
        auto leftToRight = style.GetWritingMode().IsBidiLTR();
        auto trimsMainStart = marginTrim.Contains(isColumn ? css::computed::MarginTrimSide::BlockStart
                                                           : css::computed::MarginTrimSide::InlineStart);
        auto trimsMainEnd = marginTrim.Contains(isColumn ? css::computed::MarginTrimSide::BlockEnd
                                                         : css::computed::MarginTrimSide::InlineEnd);
        auto trimsCrossStart = marginTrim.Contains(isColumn ? css::computed::MarginTrimSide::InlineStart
                                                            : css::computed::MarginTrimSide::BlockStart);
        auto trimsCrossEnd = marginTrim.Contains(isColumn ? css::computed::MarginTrimSide::InlineEnd
                                                          : css::computed::MarginTrimSide::BlockEnd);
        auto mainStartMarginOf = [&](FlexItemLayout &item) -> LayoutUnit &
        {
          auto &margin = item.Edges.Margin;
          return isColumn ? margin.Top : leftToRight ? margin.Left : margin.Right;
        };
        auto mainEndMarginOf = [&](FlexItemLayout &item) -> LayoutUnit &
        {
          auto &margin = item.Edges.Margin;
          return isColumn ? margin.Bottom : leftToRight ? margin.Right : margin.Left;
        };
        auto crossStartMarginOf = [&](FlexItemLayout &item) -> LayoutUnit &
        {
          auto &margin = item.Edges.Margin;
          return isColumn ? (leftToRight ? margin.Left : margin.Right) : margin.Top;
        };
        auto crossEndMarginOf = [&](FlexItemLayout &item) -> LayoutUnit &
        {
          auto &margin = item.Edges.Margin;
          return isColumn ? (leftToRight ? margin.Right : margin.Left) : margin.Bottom;
        };
        auto endLine = [&]
        {
          if (trimsMainEnd && !lines.empty() && !lines.back().Items.empty())
          {
            mainEndMarginOf(lines.back().Items.back()) = 0_lu;
          }
        };
        for (auto &item : items)
        {
          auto outer = item.HypotheticalSize + item.MainBorderAndPadding + item.MainMargins();
          auto startsLine = lines.empty();
          if (!startsLine && wraps && lineBreakLength)
          {
            // Each item counts the gap after it, as the render tree has it.
            auto used = 0_lu;
            for (const auto &placed : lines.back().Items)
            {
              used += placed.HypotheticalSize + placed.MainBorderAndPadding + placed.MainMargins() + itemGap;
            }
            startsLine = used + outer > *lineBreakLength
                         && !(trimsMainEnd && used + outer - mainEndMarginOf(item) <= *lineBreakLength);
          }
          if (startsLine)
          {
            endLine();
            lines.emplace_back();
            if (trimsMainStart)
            {
              mainStartMarginOf(item) = 0_lu;
            }
          }
          lines.back().Items.push_back(krys::move(item));
        }
        endLine();
        if (!lines.empty())
        {
          for (auto &item : lines.front().Items)
          {
            if (trimsCrossStart)
            {
              crossStartMarginOf(item) = 0_lu;
            }
          }
          for (auto &item : lines.back().Items)
          {
            if (trimsCrossEnd)
            {
              crossEndMarginOf(item) = 0_lu;
            }
          }
        }

        auto mainStartOverflow = 0_lu;
        auto crossStartOverflow = 0_lu;
        auto justify = css::ToUsed<css::used::ContentAlignment>(
          style.JustifyContent(),
          css::used::ContentAlignment {css::used::ContentPosition::Normal,
                                       css::used::ContentDistribution::Stretch},
          css::used::ContentAlignmentContext {isColumn ? LogicalBoxAxis::Block : LogicalBoxAxis::Inline,
                                              style.GetWritingMode(), reversed});
        // The ascent of an item aligned by its baseline: its first or last line's baseline, or else its
        // synthesized one (within it, for a scroll container); in a column, along its lines, from its cross
        // start, which `last baseline` items and those running the other way aren't aligned at.
        auto ascentOf = [&](FlexItemLayout &item)
        {
          const auto &margin = item.Edges.Margin;
          if (isColumn)
          {
            auto size = item.Fragment.BorderBoxRect.Size();
            auto baseline = GridItemBaselineIn(
              container, *item.Box, css::GridTrackSizingDirection::Columns, item.Alignment.Position(),
              {size.Width(), size.Height(), item.FirstBaseline, item.LastBaseline, item.FirstBaselineAcross,
               item.LastBaselineAcross},
              crossFlipped ? margin.Right : margin.Left, crossFlipped ? margin.Left : margin.Right);
            item.IsBaselineFromEnd = baseline.IsFromEnd;
            return baseline.IsFromEnd ? item.CrossMarginBoxSize() - baseline.Ascent : baseline.Ascent;
          }
          auto height = item.Fragment.BorderBoxRect.Height();
          auto laidOut = GridLaidOutItem {item.Fragment.BorderBoxRect.Width(),
                                          height,
                                          item.FirstBaseline,
                                          item.LastBaseline,
                                          item.FirstBaselineAcross,
                                          item.LastBaselineAcross};
          auto overflowY = BlockLayoutBlockOverflow(item.Box->Style());
          if (overflowY != css::computed::Overflow::Visible && overflowY != css::computed::Overflow::Clip)
          {
            for (auto *baseline : {&laidOut.FirstBaseline, &laidOut.LastBaseline})
            {
              if (*baseline)
              {
                *baseline = std::max(0_lu, std::min(**baseline, height));
              }
            }
          }
          auto baseline = GridItemBaselineIn(container, *item.Box, css::GridTrackSizingDirection::Rows,
                                             item.Alignment.Position(), laidOut, margin.Top, margin.Bottom);
          item.IsBaselineFromEnd = baseline.IsFromEnd;
          return baseline.IsFromEnd ? item.CrossMarginBoxSize() - baseline.Ascent : baseline.Ascent;
        };
        auto crossOffset = 0_lu;
        // How far the column's longest line reaches.
        auto mainExtent = 0_lu;
        for (auto &line : lines)
        {
          auto count = static_cast<uint32>(line.Items.size());
          auto gaps = itemGap * static_cast<int32>(count - 1);
          auto mainSize = width;
          if (isColumn)
          {
            auto hypothetical = gaps;
            for (const auto &item : line.Items)
            {
              hypothetical += item.HypotheticalSize + item.MainBorderAndPadding + item.MainMargins();
            }
            mainSize =
              definiteHeight ? *definiteHeight : BlockLayoutClamp(hypothetical, minHeight, maxHeight);
          }
          ResolveFlexibleLengths(line, mainSize, itemGap);

          // Each item is laid out at its flexed size, and placed along the main axis: what's left of the line
          // goes to its auto margins, or else as `justify-content` says.
          auto freeSpace = mainSize - gaps;
          auto autoMargins = 0;
          for (const auto &item : line.Items)
          {
            const auto &itemStyle = item.Box->Style();
            freeSpace -= item.FlexedSize + item.MainBorderAndPadding + item.MainMargins();
            autoMargins += isColumn ? itemStyle.MarginBefore().IsAuto() + itemStyle.MarginAfter().IsAuto()
                                    : BlockLayoutMargin(*item.Box, LogicalBoxSide::LogicalLeft).IsAuto()
                                        + BlockLayoutMargin(*item.Box, LogicalBoxSide::LogicalRight).IsAuto();
          }
          auto autoMargin = 0_lu;
          if (freeSpace > 0 && autoMargins)
          {
            autoMargin = freeSpace / autoMargins;
            freeSpace = 0_lu;
          }
          auto mainOffset = FlexContentStartOffset(justify, freeSpace, count, reversed);
          mainStartOverflow =
            std::max(mainStartOverflow, FlexContentStartOverflow(justify, freeSpace, reversed));
          auto spacing = FlexContentSpacing(justify.Distribution(), freeSpace, count);
          for (auto &item : line.Items)
          {
            const auto &itemStyle = item.Box->Style();
            // Its content's width, and its own through a ratio, may come from its flexed height.
            auto marksIndefinite = MarkIndefiniteFlexedHeight(item, percentageHeight);
            if (isColumn && WidthsMayDependOnHeight(*item.Box))
            {
              auto contentHeight =
                std::max(0_lu, item.FlexedSize - item.Edges.Scrollbar.Top - item.Edges.Scrollbar.Bottom);
              item.CrossSize =
                WithKnownHeights(*item.Box, {null, contentHeight}, [&] { return columnItemWidth(item); });
            }
            auto laidOut = LayOutFlexedItem(item, width, percentageHeight, null, floats);
            auto &margin = item.Edges.Margin;
            auto setAutoMargin = [&](const auto &marginStyle, LayoutUnit &used)
            {
              if (marginStyle.IsAuto())
              {
                used = autoMargin;
              }
            };
            auto &startMargin =
              isColumn ? (flipped ? margin.Bottom : margin.Top) : (flipped ? margin.Right : margin.Left);
            auto &endMargin =
              isColumn ? (flipped ? margin.Top : margin.Bottom) : (flipped ? margin.Left : margin.Right);
            if (isColumn)
            {
              setAutoMargin(itemStyle.MarginBefore(), margin.Top);
              setAutoMargin(itemStyle.MarginAfter(), margin.Bottom);
            }
            else
            {
              setAutoMargin(BlockLayoutMargin(*item.Box, LogicalBoxSide::LogicalLeft), margin.Left);
              setAutoMargin(BlockLayoutMargin(*item.Box, LogicalBoxSide::LogicalRight), margin.Right);
            }
            auto itemMainSize =
              isColumn ? laidOut.Fragment.BorderBoxRect.Height() : laidOut.Fragment.BorderBoxRect.Width();
            item.FirstBaseline = laidOut.FirstBaseline;
            item.LastBaseline = laidOut.LastBaseline;
            item.FirstBaselineAcross = laidOut.FirstBaselineAcross;
            item.LastBaselineAcross = laidOut.LastBaselineAcross;
            item.ContentHeight = isColumn ? 0_lu : FlowContentHeight(*item.Box, laidOut, item.Edges);
            mainOffset += startMargin;
            item.MainOffset = mainOffset;
            mainOffset += itemMainSize + endMargin;
            mainExtent = std::max(mainExtent, mainOffset);
            mainOffset += spacing + itemGap;
            item.Fragment = krys::move(laidOut.Fragment);
          }

          // The line is as thick as its thickest item's margin box, or as the largest ascent and descent of
          // the items aligned by their baselines (each kind of baseline its own ascent).
          // @see https://drafts.csswg.org/css-flexbox-1/#algo-cross-line
          auto lineSize = 0_lu;
          auto maxAscent = 0_lu;
          auto maxLastAscent = 0_lu;
          auto maxDescent = LayoutUnit::Min();
          for (auto &item : line.Items)
          {
            const auto &itemStyle = item.Box->Style();
            auto position = item.Alignment.Position();
            auto isBaseline = position == css::used::SelfPosition::Baseline;
            auto hasAutoCrossMargins =
              isColumn ? BlockLayoutMargin(*item.Box, LogicalBoxSide::LogicalLeft).IsAuto()
                           || BlockLayoutMargin(*item.Box, LogicalBoxSide::LogicalRight).IsAuto()
                       : itemStyle.MarginBefore().IsAuto() || itemStyle.MarginAfter().IsAuto();
            if ((!isBaseline && position != css::used::SelfPosition::LastBaseline) || hasAutoCrossMargins)
            {
              item.LineContribution = item.CrossMarginBoxSize();
              lineSize = std::max(lineSize, item.LineContribution);
              continue;
            }
            auto ascent = ascentOf(item);
            item.Ascent = ascent;
            maxDescent = std::max(maxDescent, item.CrossMarginBoxSize() - ascent);
            auto &kindAscent = item.IsBaselineFromEnd ? maxLastAscent : maxAscent;
            kindAscent = std::max(kindAscent, ascent);
            item.LineContribution = kindAscent + maxDescent;
            lineSize = std::max(lineSize, item.LineContribution);
          }
          line.CrossOffset = crossOffset;
          line.CrossSize = lineSize;
          crossOffset += lineSize;
        }

        // The container's auto height takes in its lines in a row, or its longest line in a column; a single
        // line is as thick as the container's content box, and `align-content` places several in it.
        // @see https://drafts.csswg.org/css-flexbox-1/#algo-cross-container
        auto contentHeight =
          isColumn ? mainExtent
                   : crossOffset + lineGap * static_cast<int32>(std::max<size_t>(lines.size(), 1) - 1);
        auto height =
          definiteHeight ? *definiteHeight : BlockLayoutClamp(contentHeight, minHeight, maxHeight);
        auto crossContainerSize = isColumn ? width : height;
        auto mainContainerSize = isColumn ? height : width;
        if (!wraps && !lines.empty())
        {
          lines.front().CrossSize = crossContainerSize;
        }
        else if (!lines.empty())
        {
          auto alignContent = css::ToUsed<css::used::ContentAlignment>(
            style.AlignContent(),
            css::used::ContentAlignment {css::used::ContentPosition::Normal,
                                         css::used::ContentDistribution::Stretch},
            css::used::ContentAlignmentContext {isColumn ? LogicalBoxAxis::Inline : LogicalBoxAxis::Block,
                                                style.GetWritingMode(), wrapReverse});
          auto lineCount = static_cast<uint32>(lines.size());
          auto available = crossContainerSize - lineGap * static_cast<int32>(lineCount - 1);
          for (const auto &line : lines)
          {
            available -= line.CrossSize;
          }
          if (alignContent.Position() != css::used::ContentPosition::Start || lineGap
              || alignContent.Overflow() == css::used::OverflowAlignment::Safe || wrapReverse)
          {
            crossStartOverflow = FlexContentStartOverflow(alignContent, available, wrapReverse);
            auto lineOffset = FlexContentStartOffset(alignContent, available, lineCount, wrapReverse, true);
            for (auto &line : lines)
            {
              line.CrossOffset += lineOffset;
              if (alignContent.Distribution() == css::used::ContentDistribution::Stretch && available > 0)
              {
                line.CrossSize += available / lineCount;
              }
              lineOffset +=
                FlexContentSpacing(alignContent.Distribution(), available, lineCount, true) + lineGap;
            }
          }
        }

        // Each item is laid out again as thick as its line if it's stretched across it, with an auto size and
        // margins that aren't, or fills it (or a limit on its size does), whatever its alignment; if it
        // fills it, unless it did so before the line was sized.
        // @see https://drafts.csswg.org/css-flexbox-1/#algo-stretch
        // @see https://drafts.csswg.org/css-sizing-4/#sizing-values
        for (auto &line : lines)
        {
          for (auto &item : line.Items)
          {
            const auto &child = *item.Box;
            const auto &sizeStyle = isColumn ? BlockLayoutFlowWidth(child) : BlockLayoutFlowHeight(child);
            const auto &minStyle =
              isColumn ? BlockLayoutFlowMinWidth(child) : BlockLayoutFlowMinHeight(child);
            const auto &maxStyle =
              isColumn ? BlockLayoutFlowMaxWidth(child) : BlockLayoutFlowMaxHeight(child);
            auto hasAutoMargins =
              BlockLayoutMargin(child, isColumn ? LogicalBoxSide::LogicalLeft : LogicalBoxSide::BlockStart)
                .IsAuto()
              || BlockLayoutMargin(child, isColumn ? LogicalBoxSide::LogicalRight : LogicalBoxSide::BlockEnd)
                   .IsAuto();
            auto isStretched = item.Alignment.Position() == css::used::SelfPosition::Stretch
                               && sizeStyle.IsAuto() && !hasAutoMargins;
            auto filled = isColumn ? Maybe<LayoutUnit>(width) : definiteHeight;
            auto fills =
              (sizeStyle.IsFillAvailable() || minStyle.IsFillAvailable() || maxStyle.IsFillAvailable())
              && filled != line.CrossSize;
            if (!isStretched && !fills)
            {
              continue;
            }
            const auto &[margin, border, padding, scrollbar] = item.Edges;
            auto borderAndPadding =
              isColumn ? item.Edges.HorizontalBorderAndPadding() : item.Edges.VerticalBorderAndPadding();
            auto scrollbars = isColumn ? scrollbar.Left + scrollbar.Right : scrollbar.Top + scrollbar.Bottom;
            auto margins = isColumn ? margin.Left + margin.Right : margin.Top + margin.Bottom;
            auto lineSize = std::max(-scrollbars, line.CrossSize - margins - borderAndPadding);
            auto sizeInLine = [&](const auto &size) -> Maybe<LayoutUnit>
            {
              if (size.IsFillAvailable())
              {
                return lineSize;
              }
              if (isColumn)
              {
                auto inner = innerWidthFromStyle(item, size);
                return inner ? Maybe<LayoutUnit>(*inner - scrollbars) : null;
              }
              return BlockLayoutIsContentSize(size)
                       ? Maybe<LayoutUnit>(item.ContentHeight)
                       : BlockLayoutSizeLessScrollbars(size, definiteHeight, borderAndPadding, scrollbars,
                                                       child.Style());
            };
            auto current =
              (isColumn ? item.Fragment.BorderBoxRect.Width() : item.Fragment.BorderBoxRect.Height())
              - borderAndPadding;
            auto size = BlockLayoutClamp(isStretched ? lineSize : sizeInLine(sizeStyle).value_or(current),
                                         sizeInLine(minStyle), sizeInLine(maxStyle));
            if (isColumn && child.Style().Display() == css::computed::Display::Table)
            {
              // A table is never narrower than its content.
              size = std::max(size, ContentIntrinsicWidths(child).Minimum);
            }
            // A row's items' heights are definite once they're stretched.
            if (isColumn && size == current)
            {
              continue;
            }
            auto innerSize = size + scrollbars;
            if (isColumn)
            {
              item.CrossSize = innerSize;
            }
            auto relaidOut = LayOutFlexedItem(item, width, definiteHeight, innerSize, floats);
            item.FirstBaseline = relaidOut.FirstBaseline;
            item.LastBaseline = relaidOut.LastBaseline;
            item.FirstBaselineAcross = relaidOut.FirstBaselineAcross;
            item.LastBaselineAcross = relaidOut.LastBaselineAcross;
            item.Fragment = krys::move(relaidOut.Fragment);
            if (item.Ascent)
            {
              item.Ascent = ascentOf(item);
            }
          }
        }

        // Each item is aligned in its line: by its auto margins, or by its baseline, its ascent meeting the
        // largest of those sharing its kind of baseline, or as `align-self` says. The items sharing a
        // baseline then move together towards their fallback alignment's side, which for last baselines (or
        // first ones, with `wrap-reverse`) is the cross end, as far as the closest to it can.
        // @see https://drafts.csswg.org/css-align-3/#align-by-baseline
        for (auto &line : lines)
        {
          for (auto fromEnd : {false, true})
          {
            auto groupAscent = 0_lu;
            for (const auto &item : line.Items)
            {
              if (item.Ascent && item.IsBaselineFromEnd == fromEnd)
              {
                groupAscent = std::max(groupAscent, *item.Ascent);
              }
            }
            auto towardsEnd = fromEnd != wrapReverse;
            auto roomAfter = LayoutUnit::Max();
            for (auto &item : line.Items)
            {
              if (item.Ascent && item.IsBaselineFromEnd == fromEnd)
              {
                item.CrossOffset = groupAscent - *item.Ascent;
                roomAfter =
                  std::min(roomAfter, line.CrossSize - item.CrossMarginBoxSize() - item.CrossOffset);
              }
            }
            if (towardsEnd && roomAfter != LayoutUnit::Max() && roomAfter)
            {
              for (auto &item : line.Items)
              {
                if (item.Ascent && item.IsBaselineFromEnd == fromEnd)
                {
                  item.CrossOffset += roomAfter;
                }
              }
            }
          }
          for (auto &item : line.Items)
          {
            if (item.Ascent)
            {
              continue;
            }
            const auto &crossStartStyle =
              isColumn ? (crossFlipped ? BlockLayoutMargin(*item.Box, LogicalBoxSide::LogicalRight)
                                       : BlockLayoutMargin(*item.Box, LogicalBoxSide::LogicalLeft))
                       : BlockLayoutMargin(*item.Box, LogicalBoxSide::BlockStart);
            const auto &crossEndStyle =
              isColumn ? (crossFlipped ? BlockLayoutMargin(*item.Box, LogicalBoxSide::LogicalLeft)
                                       : BlockLayoutMargin(*item.Box, LogicalBoxSide::LogicalRight))
                       : BlockLayoutMargin(*item.Box, LogicalBoxSide::BlockEnd);
            auto available = line.CrossSize - item.CrossMarginBoxSize();
            if (crossStartStyle.IsAuto() || crossEndStyle.IsAuto())
            {
              auto space = std::max(0_lu, available);
              item.CrossOffset = crossStartStyle.IsAuto() && crossEndStyle.IsAuto() ? space / 2
                                 : crossStartStyle.IsAuto()                         ? space
                                                                                    : 0_lu;
              continue;
            }
            auto isSafe = available < 0 && item.Alignment.Overflow() == css::used::OverflowAlignment::Safe;
            item.CrossOffset = FlexItemAlignmentOffset(
              available, isSafe ? css::used::SelfPosition::Start : item.Alignment.Position(), wrapReverse);
          }
        }

        // Each item goes where its line and its offsets along each axis say, measured from the end of an axis
        // that runs from it; `wrap-reverse` stacks the lines from the cross end.
        for (auto &line : lines)
        {
          auto lineOffset =
            wrapReverse ? crossContainerSize - line.CrossOffset - line.CrossSize : line.CrossOffset;
          for (auto &item : line.Items)
          {
            const auto &margin = item.Edges.Margin;
            auto &rect = item.Fragment.BorderBoxRect;
            auto mainSize = isColumn ? rect.Height() : rect.Width();
            auto crossSize = isColumn ? rect.Width() : rect.Height();
            auto main = flipped ? mainContainerSize - item.MainOffset - mainSize : item.MainOffset;
            auto crossStartMargin = isColumn ? (crossFlipped ? margin.Right : margin.Left) : margin.Top;
            auto cross = lineOffset + crossStartMargin + item.CrossOffset;
            if (crossFlipped)
            {
              cross = crossContainerSize - cross - crossSize;
            }
            auto location = isColumn ? LayoutPoint(contentOrigin.X() + cross, contentOrigin.Y() + main)
                                     : LayoutPoint(contentOrigin.X() + main, contentOrigin.Y() + cross);
            _layoutState->EnsureGeometryForBox(*item.Box).SetTopLeft(location);
            item.Top = location.Y();
            // Relative positioning moves the item where it's painted.
            location.Move(RelativePositionOffset(*item.Box, width, definiteHeight));
            rect = LayoutRect(location, rect.Size());
          }
        }

        if (auto *columns = PaginatingColumns(container); columns && !columns->Flow.IsRestarting())
        {
          auto rowItem = [&](FlexItemLayout &item)
          {
            auto rowItem =
              ColumnRowItem {item.Box, &item.Fragment, &item.Top, &item.FirstBaseline, &item.LastBaseline};
            rowItem.ContainingBlockWidth = width;
            rowItem.ContainingBlockHeight = definiteHeight;
            rowItem.HasIndefiniteHeight = isColumn && !definiteHeight && !item.DefiniteBasis;
            rowItem.HasContentHeight = isColumn && !definiteHeight && !item.DefiniteBasis
                                       && !BlockLayoutFlowHeight(*item.Box).IsAuto();
            if (!isColumn)
            {
              rowItem.Margin = item.Edges.Margin;
              rowItem.IsStretched = item.Alignment.Position() == css::used::SelfPosition::Stretch
                                    && BlockLayoutFlowHeight(*item.Box).IsAuto()
                                    && !BlockLayoutMargin(*item.Box, LogicalBoxSide::BlockStart).IsAuto()
                                    && !BlockLayoutMargin(*item.Box, LogicalBoxSide::BlockEnd).IsAuto();
            }
            return rowItem;
          };
          // The margins between the items of a column are gaps in it.
          auto itemsOf = [&](FlexLineLayout &line)
          {
            List<ColumnRowItem> lineItems;
            for (auto &item : line.Items)
            {
              lineItems.push_back(rowItem(item));
            }
            std::ranges::stable_sort(lineItems, {}, [](const ColumnRowItem &item) { return *item.Top; });
            return lineItems;
          };
          auto unbrokenEnd = contentOrigin.Y();
          auto end = unbrokenEnd;
          if (!isColumn && !lines.empty())
          {
            List<ColumnRow> rows;
            for (auto &line : lines)
            {
              auto lineOffset =
                wrapReverse ? crossContainerSize - line.CrossOffset - line.CrossSize : line.CrossOffset;
              auto &row = rows.emplace_back(ColumnRow {contentOrigin.Y() + lineOffset, line.CrossSize});
              for (auto &item : line.Items)
              {
                row.Items.push_back(rowItem(item));
              }
              unbrokenEnd = std::max(unbrokenEnd, row.Top + row.Height);
            }
            std::ranges::stable_sort(rows, {}, &ColumnRow::Top);
            rows.front().HasFixedHeight = !wraps && definiteHeight;
            for (size_t index = 0; index < rows.size(); ++index)
            {
              for (auto &item : rows[index].Items)
              {
                item.LastRow = index;
              }
            }
            end = PlaceRowsInColumns(*columns, container, contentOrigin.Y(), rows);
            _endsOfRows.insert_or_assign(&container, end);
          }
          else if (isColumn)
          {
            for (const auto &line : lines)
            {
              for (const auto &item : line.Items)
              {
                unbrokenEnd = std::max(unbrokenEnd, item.Top + item.Fragment.BorderBoxRect.Height());
              }
            }
            if (lines.size() == 1)
            {
              auto lineItems = itemsOf(lines.front());
              end = PlaceColumnItemsInColumns(*columns, container, contentOrigin.Y(), lineItems);
              // The end of its column cuts off the last item's margin below it.
              if (auto marginBelow = lines.front().Items.empty() || reversed
                                       ? 0_lu
                                       : lines.front().Items.back().Edges.Margin.Bottom;
                  marginBelow > 0 && !columns->Flow.IsRestarting())
              {
                auto flowTop = FlowTopOf(container);
                unbrokenEnd += marginBelow;
                end = columns->Flow.EndOfMargin(flowTop + end, flowTop + end + marginBelow) - flowTop;
              }
            }
            else if (lines.size() > 1)
            {
              // Its lines are beside each other, so each is in a flow of its own.
              auto &columnFlow = columns->Flow;
              auto flowTop = FlowTopOf(container);
              auto unbrokenLines = lines;
              auto extents = List<ColumnFlow::FloatExtent> {};
              auto top = PlaceRowTogether(
                columnFlow, columnFlow.Continue(flowTop + contentOrigin.Y()), BreakAppeal::LastResort,
                [&](LayoutUnit placedTop) -> Maybe<ColumnFlow::FloatExtent>
                {
                  lines = unbrokenLines;
                  extents.clear();
                  end = contentOrigin.Y();
                  for (auto &line : lines)
                  {
                    auto unbrokenItems = line.Items;
                    auto lineItems = itemsOf(line);
                    auto isAtTop = !lineItems.empty() && *lineItems.front().Top <= contentOrigin.Y();
                    auto start = columnFlow.BeginFloat(placedTop);
                    auto position = columnFlow.CurrentPosition();
                    auto lineEnd = PlaceColumnItemsInColumns(*columns, container, placedTop - flowTop,
                                                             lineItems, BreakAppeal::Allowed);
                    while (columnFlow.RestartsAfter(position))
                    {
                      columnFlow.GoBackTo(position);
                      line.Items = unbrokenItems;
                      lineItems = itemsOf(line);
                      lineEnd = PlaceColumnItemsInColumns(*columns, container, placedTop - flowTop, lineItems,
                                                          BreakAppeal::Allowed);
                    }
                    extents.push_back(columnFlow.EndFloat(krys::move(start)));
                    if (isAtTop && *lineItems.front().Top != placedTop - flowTop)
                    {
                      return extents.back();
                    }
                    end = std::max(end, lineEnd);
                  }
                  return null;
                });
              if (!columnFlow.IsRestarting())
              {
                for (const auto &extent : extents)
                {
                  columnFlow.TakeFloat(extent);
                }
                // The first and last items of each line are at the container's ends.
                auto breakBefore = ColumnBreak::Auto;
                auto breakAfter = ColumnBreak::Auto;
                for (auto &line : lines)
                {
                  auto lineItems = itemsOf(line);
                  breakBefore = std::max(breakBefore, BreakBefore(*lineItems.front().Box));
                  breakAfter = std::max(breakAfter, BreakAfter(*lineItems.back().Box));
                }
                SetBreakBeforeRows(*columns, container, breakBefore);
                _breaksAfterRows.insert_or_assign(&container, breakAfter);
                end = columnFlow.Fill(top, flowTop + end, true) - flowTop;
              }
            }
          }
          contentHeight += end - unbrokenEnd;
        }

        // The container's first baseline is that of the first item aligned by its baseline in its first line,
        // or else of its first item; its last that of the last such item in its last line, or else its last
        // item; each the item's line's baseline, or else its border box's bottom. Reversed directions and
        // `wrap-reverse` swap the first and last items and lines, as the render tree has it.
        // @see https://drafts.csswg.org/css-flexbox-1/#flex-baselines
        auto result = FlexContentLayout {contentHeight};
        if (!lines.empty() && !container.IsLayoutContainmentBox())
        {
          auto qualifies = [&](const FlexItemLayout &item)
          {
            const auto &itemStyle = item.Box->Style();
            auto position = item.Alignment.Position();
            return !isColumn
                   && (position == css::used::SelfPosition::Baseline
                       || position == css::used::SelfPosition::LastBaseline)
                   && !itemStyle.MarginBefore().IsAuto() && !itemStyle.MarginAfter().IsAuto();
          };
          auto firstOf = [&](const FlexLineLayout &line) -> const FlexItemLayout &
          {
            auto it = std::ranges::find_if(line.Items, qualifies);
            return it == line.Items.end() ? line.Items.front() : *it;
          };
          auto lastOf = [&](const FlexLineLayout &line) -> const FlexItemLayout &
          {
            auto it = std::ranges::find_if(line.Items | std::views::reverse, qualifies);
            return it == (line.Items | std::views::reverse).end() ? line.Items.back() : *it;
          };
          const auto &firstLine = wrapReverse ? lines.back() : lines.front();
          const auto &lastLine = wrapReverse ? lines.front() : lines.back();
          const auto &firstItem = reversed ? lastOf(firstLine) : firstOf(firstLine);
          const auto &lastItem = reversed ? firstOf(lastLine) : lastOf(lastLine);
          auto baselineOf = [&](const FlexItemLayout &item, const Maybe<LayoutUnit> &own)
          {
            return LayoutUnit(item.Top.ToInt())
                   + own.value_or(SynthesizedItemBaseline(container, item.Fragment.BorderBoxRect.Height()));
          };
          result.FirstBaseline = baselineOf(firstItem, firstItem.FirstBaseline);
          result.LastBaseline = baselineOf(lastItem, lastItem.LastBaseline);
        }
        for (auto &line : lines)
        {
          for (auto &item : line.Items)
          {
            result.ItemsBottom = std::max(result.ItemsBottom, item.Top + item.Fragment.BorderBoxRect.Height()
                                                                + item.Edges.Margin.Bottom);
            fragment.Children.push_back(krys::move(item.Fragment));
          }
        }
        SortByOrder(container, fragment);
        _alignmentStartOverflows.insert_or_assign(&container,
                                                  LayoutSize(mainStartOverflow, crossStartOverflow));
        return result;
      }

      /// @brief Lays out a table, as the render tree does in the separated borders model: its columns sized
      /// by the automatic table layout, its rows as high as their highest cell, or their cells' baselines
      /// need, and its cells stretched to their rows, with their content aligned in them by
      /// `vertical-align`.
      /// @see https://www.w3.org/TR/CSS2/tables.html
      KRYS_NODISCARD LaidOutBlockBox LayoutTableBox(const ElementBox &table, LayoutUnit containingBlockWidth,
                                                    Maybe<LayoutUnit> containingBlockHeight,
                                                    LayoutUnit contentLeft, LayoutUnit top,
                                                    Maybe<LayoutUnit> borderBoxWidthBesideFloats,
                                                    Maybe<LayoutUnit> givenWidth = null,
                                                    Maybe<LayoutUnit> givenHeight = null) noexcept
      {
        // FIXME: visibility: collapse on columns and column groups, which the render tree ignores.
        const auto &style = table.Style();
        auto grid = BuildTableGrid(_tree, table);
        auto collapsed = ResolveTableCollapsedBorders(table, grid);
        auto edges = UsedTableBoxEdges(table, grid, containingBlockWidth, collapsed);
        if (auto orthogonal = _orthogonalEdges.find(&table); orthogonal != _orthogonalEdges.end())
        {
          edges.Margin = orthogonal->second.Margin;
        }
        auto &[margin, border, padding, scrollbar] = edges;
        auto borderAndPadding = edges.HorizontalBorderAndPadding();
        auto widths = TableIntrinsicWidths(table, grid);
        auto spacing = TableBorderSpacing(style);

        // Its width: the specified one, or else as much of the containing block as its columns would take,
        // within min-width and max-width but at least its minimum.
        // A width it's given, as a flex item's border box, is its own, even below its minimum, as the render
        // tree has it.
        // An absolutely positioned table's is the space between its insets, but no more than its containing
        // block has.
        auto stretchedWidth = StretchedWidth(table, containingBlockWidth, margin);
        auto available = borderBoxWidthBesideFloats.value_or(
          std::min(stretchedWidth, containingBlockWidth - margin.Left - margin.Right));
        auto widthFromStyle = [&](const auto &size)
        {
          auto specified = TableSpecifiedWidth(table, size, containingBlockWidth, borderAndPadding);
          return specified ? specified : TableKeywordWidth(size, widths.Widths, available);
        };
        auto width = 0_lu;
        // With a ratio, an auto width comes from its height, if that's specified, and an auto height from its
        // width.
        // @see https://drafts.csswg.org/css-sizing-4/#aspect-ratio
        auto aspectRatio = BlockLayoutAspectRatioOf(table, edges);
        if (givenWidth)
        {
          width = *givenWidth;
        }
        else
        {
          auto specified = widthFromStyle(style.LogicalWidth());
          if (!specified && aspectRatio)
          {
            auto height = givenHeight
                            ? Maybe<LayoutUnit>(*givenHeight - edges.VerticalBorderAndPadding())
                            : TableContentHeight(table, style.LogicalHeight(),
                                                 edges.VerticalBorderAndPadding(), containingBlockHeight);
            specified =
              height ? Maybe<LayoutUnit>(aspectRatio->WidthFor(*height + edges.VerticalBorderAndPadding()))
                     : null;
          }
          width = specified ? *specified
                            : std::min(std::max(0_lu, available),
                                       std::max(widths.ScaledWidth + widths.BordersPaddingAndSpacing,
                                                widths.Widths.Maximum));
          width = BlockLayoutClamp(width, widths.Widths.Minimum, widthFromStyle(style.LogicalMaxWidth()));
          width = BlockLayoutClamp(width, widthFromStyle(style.LogicalMinWidth()), null);
        }
        // A float's, an inline table's and a flex item's auto margins are 0.
        if (!table.IsFloatingPositioned() && !table.IsInlineTableBox() && !table.IsFlexItem()
            && !table.IsGridItem() && !table.IsOutOfFlowPositioned() && !IsMathItem(table))
        {
          SolveBlockLayoutInlineMargins(table, margin, containingBlockWidth, width);
        }
        else if (auto remaining = containingBlockWidth - margin.Left - width - margin.Right;
                 remaining > 0 && !table.IsFloatingPositioned() && !table.IsInlineTableBox()
                 && !table.IsFlexItem())
        {
          auto leftIsAuto = BlockLayoutMargin(table, LogicalBoxSide::LogicalLeft).IsAuto();
          auto rightIsAuto = BlockLayoutMargin(table, LogicalBoxSide::LogicalRight).IsAuto();
          if (leftIsAuto && rightIsAuto)
          {
            margin.Left = remaining / 2;
            margin.Right = remaining - margin.Left;
          }
          else if (leftIsAuto)
          {
            margin.Left = remaining;
          }
        }

        // The columns' positions, each after the spacing before it.
        auto columnsWidth = (width - widths.BordersPaddingAndSpacing).ToFloat();
        List<LayoutUnit> columnPositions;
        if (css::computed::IsFixedTableLayout(style))
        {
          columnPositions =
            FixedTableColumnPositions(grid, widths.Columns, columnsWidth, spacing.Width().ToFloat());
        }
        else
        {
          DistributeTableColumnWidths(widths.Columns, columnsWidth, widths.HasPercent);
          columnPositions.push_back(0_lu);
          for (const auto &column : widths.Columns)
          {
            columnPositions.push_back(columnPositions.back() + LayoutUnit::FromFloatCeil(column.Computed)
                                      + spacing.Width());
          }
        }

        auto contentWidth = std::max(0_lu, width - edges.HorizontalBorderAndPadding());
        auto &geometry = _layoutState->EnsureGeometryForBox(table);
        SetBlockLayoutGeometryEdges(geometry, edges);
        geometry.SetContentBoxWidth(contentWidth);
        geometry.SetContentBoxHeight(0_lu);
        geometry.SetTopLeft({contentLeft + margin.Left, top});

        BoxFragment fragment;
        fragment.GeneratingBox = ShareCheckedPtr<const Box>(&table);
        auto collapsesInQuirksMode = CollapsesInQuirksMode(table, grid);
        fragment.PaintsOwnBorders = !collapsed && !collapsesInQuirksMode;
        if (collapsed)
        {
          fragment.CollapsedBorder =
            RectEdges<LayoutUnit> {border.Top, border.Right, border.Bottom, border.Left};
        }
        // The column flow it's in, if it's in one.
        auto *columns = PaginatingColumns(table);
        auto columnFlowTop = columns ? FlowTopOf(table) : 0_lu;
        // Captions go above or below the table box, as wide as the table.
        auto tableHeight = 0_lu;
        auto layoutCaptions = [&](css::computed::CaptionSide side)
        {
          for (const auto *caption : grid.Captions)
          {
            if (caption->Style().CaptionSide() != side)
            {
              continue;
            }
            auto captionMarginTop = ResolveBlockLayoutBoxEdges(*caption, width).Margin.Top;
            auto layOut = [&](LayoutUnit captionTop)
            {
              auto captionFloats = CreateBlockLayoutFloats(*caption);
              return LayoutBlockBox(*caption, width, null, 0_lu, captionTop, *captionFloats);
            };
            auto relativeOffset = RelativePositionOffset(*caption, width, null);
            auto laidOut = LaidOutBlockBox {};
            if (columns)
            {
              auto undo = [&, lineClamp = _lineClamp, textBoxTrim = _textBoxTrim]
              {
                _lineClamp = lineClamp;
                _textBoxTrim = textBoxTrim;
              };
              columns->ParallelBoxes.push_back(caption);
              laidOut = LayoutInColumns(
                columns->Flow, *caption, width, columnFlowTop, tableHeight + captionMarginTop,
                tableHeight > 0 ? BreakAppeal::Allowed : BreakAppeal::LastResort, layOut, undo);
              columns->ParallelBoxes.pop_back();
              columns->Placements.Blocks[caption].RelativeOffset = relativeOffset;
              auto bottom = columns->Flow.Continue(columnFlowTop + laidOut.Fragment.BorderBoxRect.MaxY());
              tableHeight = columns->Flow.EndOfMargin(bottom, bottom + laidOut.Margin.Bottom) - columnFlowTop;
            }
            else
            {
              laidOut = layOut(tableHeight + captionMarginTop);
              tableHeight +=
                laidOut.Margin.Top + laidOut.Fragment.BorderBoxRect.Height() + laidOut.Margin.Bottom;
            }
            laidOut.Fragment.BorderBoxRect.Move(relativeOffset);
            fragment.Children.push_back(krys::move(laidOut.Fragment));
          }
        };
        layoutCaptions(css::computed::CaptionSide::Top);
        auto tableBoxTop = tableHeight;
        auto contentTop = tableBoxTop + border.Top + padding.Top;
        // The baseline: the first row's, or the bottom of its cells' content, or its top if it has no cells.
        auto tableBaseline = Maybe<LayoutUnit> {};
        // The same for its last row.
        auto lastTableBaseline = Maybe<LayoutUnit> {};
        auto hasBaselineRow = false;
        auto rowGroupTop = contentTop;
        // Each cell's border box in the table, for its collapsed borders.
        List<List<LayoutRect>> cellRects;

        // Each row group's cells laid out at their columns' widths, and its rows' positions and baselines.
        struct RowGroupLayout
        {
          List<LaidOutBlockBox> Cells;
          List<BlockLayoutBoxEdges> CellEdges;
          /// @brief Where the row group starts in the table, in a column flow.
          LayoutUnit Top;

          List<LayoutUnit> RowPositions;
          List<LayoutUnit> RowEnds;
          List<LayoutUnit> RowBaselines;

          /// @brief How far a column flow has laid out each cell's content below its edges, to align it.
          List<LayoutUnit> ContentOffsets;
          List<TableRowHeight> RowHeights;
        };

        List<RowGroupLayout> rowGroupLayouts;
        auto totalRowGroupHeight = 0_lu;
        for (size_t group = 0; group < grid.RowGroups.size(); ++group)
        {
          const auto &rowGroup = grid.RowGroups[group];
          auto &rowGroupLayout = rowGroupLayouts.emplace_back();
          auto &cells = rowGroupLayout.Cells;
          auto &cellEdges = rowGroupLayout.CellEdges;
          for (size_t index = 0; index < rowGroup.Cells.size(); ++index)
          {
            const auto &cell = rowGroup.Cells[index];
            auto cellWidth =
              columnPositions[cell.Column + cell.ColumnSpan] - columnPositions[cell.Column] - spacing.Width();
            const auto &newCellEdges =
              cellEdges.emplace_back(TableCellBoxEdges(*cell.Box, contentWidth, collapsed, group, index));
            auto unusedFloats = CreateBlockLayoutFloats(*cell.Box);
            cells.push_back(
              LayoutBlockBox(*cell.Box, contentWidth, null, 0_lu, 0_lu, *unusedFloats, null,
                             std::max(0_lu, cellWidth - newCellEdges.HorizontalBorderAndPadding()), null,
                             newCellEdges.Border));
            if (!BlockLayoutIsOrthogonal(*cell.Box))
            {
              // Its borders and padding don't widen a column of a fixed table layout.
              cells.back().Fragment.BorderBoxRect.SetWidth(cellWidth);
            }
          }

          // The cells in each row, by column.
          auto rowCount = rowGroup.Rows.size();
          List<List<size_t>> rowCells(rowCount);
          for (size_t index = 0; index < rowGroup.Cells.size(); ++index)
          {
            const auto &cell = rowGroup.Cells[index];
            for (auto row = cell.Row; row < cell.Row + cell.RowSpan; ++row)
            {
              rowCells[row].push_back(index);
            }
          }
          for (auto &indices : rowCells)
          {
            std::ranges::stable_sort(indices, {}, [&](size_t index) { return rowGroup.Cells[index].Column; });
          }

          // Each row as high as its specified height, its highest cell, and what its baseline-aligned cells
          // need above and below the row's baseline, with the spacing after it (and before the first). A cell
          // spanning rows then shares what more it needs between them, as other browsers do; the render tree
          // gives it all to the last of them (webkit.org/b/52185).
          // @see https://github.com/w3c/csswg-drafts/issues/4418
          auto &rowPositions = rowGroupLayout.RowPositions;
          rowPositions.push_back(group ? 0_lu : spacing.Height());
          auto &rowBaselines = rowGroupLayout.RowBaselines;
          rowBaselines.resize(rowCount);
          auto rowSizingHeight = [&](size_t index)
          {
            const auto &cell = *rowGroup.Cells[index].Box;
            auto height = cells[index].Fragment.BorderBoxRect.Height();
            if (auto fixed = BlockLayoutFlowHeight(cell).TryFixed(); fixed && fixed->IsPositive())
            {
              // In quirks mode, it includes its borders and padding.
              // @see https://quirks.spec.whatwg.org/#the-table-cell-height-box-sizing-quirk
              auto specified = css::ToUsed<LayoutUnit>(*fixed, cell.Style().UsedZoomForLength());
              if (cell.Style().BoxSizing() != css::computed::BoxSizing::BorderBox
                  && !_tree.GetDocument().InQuirksMode())
              {
                specified += cellEdges[index].VerticalBorderAndPadding();
              }
              height = std::max(height, specified);
            }
            return height;
          };
          List<LayoutUnit> rowHeights(rowCount);
          List<bool> rowIsConstrained(rowCount);
          List<bool> rowStartsSpan(rowCount);
          for (size_t rowIndex = 0; rowIndex < rowCount; ++rowIndex)
          {
            // Its own and its single-row cells' specified heights; a percentage counts only once the table's
            // height is shared out.
            List<const ElementBox *> singleRowCells;
            for (const auto &cell : rowGroup.Cells)
            {
              if (cell.Row == rowIndex && cell.RowSpan == 1)
              {
                singleRowCells.push_back(cell.Box);
              }
              rowStartsSpan[rowIndex] = rowStartsSpan[rowIndex] || (cell.Row == rowIndex && cell.RowSpan > 1);
            }
            const auto &rowHeight = rowGroupLayout.RowHeights.emplace_back(
              TableRowSpecifiedHeight(*rowGroup.Rows[rowIndex], singleRowCells));
            rowIsConstrained[rowIndex] = rowHeight.Fixed && !rowHeight.Percent;
            auto &height = rowHeights[rowIndex];
            height = std::max(LayoutUnit(rowHeight.Percent ? 0.f : rowHeight.Fixed.value_or(0.f)), 0_lu);

            // A cell moved down to the row's baseline goes into the room its own height leaves it, as in
            // Chrome: only its content below its baseline makes the row higher.
            auto baselineDescent = 0_lu;
            for (auto index : rowCells[rowIndex])
            {
              const auto &cell = rowGroup.Cells[index];
              if (cell.Row != rowIndex)
              {
                continue;
              }
              const auto &thisCellEdges = cellEdges[index];
              auto cellHeight = rowSizingHeight(index);
              if (cell.RowSpan == 1)
              {
                height = std::max(height, cellHeight);
              }
              // The baseline is the first row's.
              if (TableCellIsBaselineAligned(*cell.Box))
              {
                auto cellBaseline = TableCellBaseline(cells[index], thisCellEdges);
                if (cellBaseline > thisCellEdges.Border.Top + thisCellEdges.Padding.Top)
                {
                  auto &baseline = rowBaselines[rowIndex];
                  baseline = std::max(baseline, cellBaseline);
                  // A spanning cell's descent doesn't count in its first row.
                  if (cell.RowSpan == 1)
                  {
                    baselineDescent =
                      std::max(baselineDescent, cells[index].Fragment.BorderBoxRect.Height() - cellBaseline);
                  }
                  height = std::max(height, baseline + baselineDescent);
                }
              }
            }
          }

          // Each spanning cell, those spanning fewer rows first, shares the height it needs past its rows'
          // and the spacing between them: between the rows after its first that start spanning cells of their
          // own, or else in proportion to their heights between the rows that have some and no fixed height,
          // or the last row if none has any, or else the rows that have some.
          List<size_t> spanningCells;
          for (size_t index = 0; index < rowGroup.Cells.size(); ++index)
          {
            if (rowGroup.Cells[index].RowSpan > 1)
            {
              spanningCells.push_back(index);
            }
          }
          std::ranges::stable_sort(spanningCells,
                                   [&](size_t a, size_t b)
                                   {
                                     const auto &first = rowGroup.Cells[a];
                                     const auto &second = rowGroup.Cells[b];
                                     return std::pair(first.RowSpan, first.Row)
                                            < std::pair(second.RowSpan, second.Row);
                                   });
          for (auto index : spanningCells)
          {
            const auto &cell = rowGroup.Cells[index];
            auto first = cell.Row;
            auto last = cell.Row + cell.RowSpan - 1;
            auto total = 0_lu;
            List<size_t> startingSpans;
            List<size_t> unconstrainedNonEmpty;
            List<size_t> nonEmpty;
            auto unconstrainedNonEmptyHeight = 0_lu;
            for (auto row = first; row <= last; ++row)
            {
              total += rowHeights[row];
              if (row != first && rowStartsSpan[row])
              {
                startingSpans.push_back(row);
              }
              if (rowHeights[row] > 0)
              {
                nonEmpty.push_back(row);
                if (!rowIsConstrained[row])
                {
                  unconstrainedNonEmpty.push_back(row);
                  unconstrainedNonEmptyHeight += rowHeights[row];
                }
              }
            }
            auto extra =
              rowSizingHeight(index) - spacing.Height() * static_cast<int32>(cell.RowSpan - 1) - total;
            if (extra <= 0)
            {
              continue;
            }
            // Shares @p extra between @p rows, each its share of @p whole by @p part, the last the rest.
            auto share = [&](const List<size_t> &rows, auto part, LayoutUnit whole)
            {
              auto remaining = extra;
              for (auto row : rows)
              {
                auto delta = LayoutUnit::FromRawValue(
                  static_cast<int32>(static_cast<int64>(extra.RawValue()) * part(row).RawValue()
                                     / std::max(whole.RawValue(), 1)));
                rowHeights[row] += delta;
                remaining -= delta;
              }
              rowHeights[rows.back()] += remaining;
            };
            if (!startingSpans.empty())
            {
              auto count = LayoutUnit(static_cast<int32>(startingSpans.size()));
              share(startingSpans, [](size_t) { return 1_lu; }, count);
            }
            else if (!unconstrainedNonEmpty.empty())
            {
              share(
                unconstrainedNonEmpty, [&](size_t row) { return rowHeights[row]; },
                unconstrainedNonEmptyHeight);
            }
            else if (nonEmpty.empty())
            {
              rowHeights[last] += extra;
            }
            else
            {
              share(nonEmpty, [&](size_t row) { return rowHeights[row]; }, total);
            }
          }
          for (size_t rowIndex = 0; rowIndex < rowCount; ++rowIndex)
          {
            rowPositions.push_back(rowPositions[rowIndex] + rowHeights[rowIndex] + spacing.Height());
          }
          // A row with visibility: collapse takes no height, nor spacing.
          for (size_t rowIndex = 0; rowIndex < rowCount; ++rowIndex)
          {
            if (rowGroup.Rows[rowIndex]->Style().Visibility() == css::computed::Visibility::Collapse)
            {
              if (auto delta = rowPositions[rowIndex + 1] - rowPositions[rowIndex]; delta > 0)
              {
                for (auto later = rowIndex + 1; later <= rowCount; ++later)
                {
                  rowPositions[later] -= delta;
                }
              }
            }
          }
          totalRowGroupHeight += rowPositions.back();
        }

        // A specified height gives the first body's rows the height they don't take, or else a table with no
        // rows that height.
        auto verticalBorderAndPadding = edges.VerticalBorderAndPadding();
        // What a height it's given, as a flex item's border box, or fills its containing block with, leaves
        // of it, which takes in its captions, above and below it, and its borders and padding.
        auto heightInside = [&](LayoutUnit height)
        {
          auto captionsBelow = 0_lu;
          for (const auto *caption : grid.Captions)
          {
            if (caption->Style().CaptionSide() == css::computed::CaptionSide::Bottom)
            {
              auto captionFloats = CreateBlockLayoutFloats(*caption);
              auto laidOut = LayoutBlockBox(*caption, width, null, 0_lu, 0_lu, *captionFloats);
              captionsBelow +=
                laidOut.Margin.Top + laidOut.Fragment.BorderBoxRect.Height() + laidOut.Margin.Bottom;
            }
          }
          return std::max(0_lu, height - verticalBorderAndPadding - tableBoxTop - captionsBelow);
        };
        auto heightFromStyle = [&](const auto &size)
        {
          if (size.IsFillAvailable())
          {
            auto stretched = StretchedHeight(table, containingBlockHeight, margin);
            return stretched ? Maybe<LayoutUnit>(heightInside(*stretched)) : null;
          }
          return TableContentHeight(table, size, verticalBorderAndPadding, containingBlockHeight);
        };
        // A flex item's main size is what it's flexed to, whatever its style says, and its grid's alone.
        auto isFlexedHeight = givenHeight && table.IsFlexItem()
                              && css::computed::IsColumnDirection(table.Parent().Style().FlexDirection())
                                   != BlockLayoutIsOrthogonal(table);
        auto measuresContentHeight = _autoHeightBoxes.contains(&table);
        auto specifiedHeight = measuresContentHeight ? 0_lu
                               : isFlexedHeight
                                 ? std::max(0_lu, *givenHeight - verticalBorderAndPadding)
                                 : std::max(heightFromStyle(style.LogicalHeight()).value_or(0_lu),
                                            givenHeight ? heightInside(*givenHeight) : 0_lu);
        if (aspectRatio && !TableSpecifiesHeight(table) && !givenHeight)
        {
          specifiedHeight = std::max(0_lu, aspectRatio->HeightFor(width) - verticalBorderAndPadding);
        }
        if (!measuresContentHeight)
        {
          specifiedHeight = BlockLayoutClamp(specifiedHeight, heightFromStyle(style.LogicalMinHeight()),
                                             heightFromStyle(style.LogicalMaxHeight()));
        }
        if (auto extra = specifiedHeight - totalRowGroupHeight; extra > 0 && grid.FirstBody)
        {
          const auto &body = grid.RowGroups[*grid.FirstBody];
          DistributeExtraTableRowHeight(rowGroupLayouts[*grid.FirstBody].RowPositions,
                                        rowGroupLayouts[*grid.FirstBody].RowHeights, extra,
                                        body.RowGroup->NextSibling() != nullptr);
        }

        for (auto &rowGroupLayout : rowGroupLayouts)
        {
          for (size_t row = 0; row + 1 < rowGroupLayout.RowPositions.size(); ++row)
          {
            rowGroupLayout.RowEnds.push_back(rowGroupLayout.RowPositions[row + 1] - spacing.Height());
          }
        }
        if (columns)
        {
          // Each row goes where the column flow puts it, and is as high as its cells come to be there.
          // @see https://drafts.csswg.org/css-tables-3/#fragmentation
          auto &columnFlow = columns->Flow;
          tableBoxTop = columnFlow.Place(columnFlowTop + tableBoxTop, border.Top + padding.Top,
                                         tableBoxTop > 0 ? BreakAppeal::Allowed : BreakAppeal::LastResort)
                        - columnFlowTop;
          contentTop = tableBoxTop + border.Top + padding.Top;
          rowGroupTop = contentTop;
          if (ClonesDecorations(table))
          {
            columnFlow.BeginClone(border.Top + padding.Top, border.Bottom + padding.Bottom,
                                  columnFlowTop + contentTop, null, false);
          }
          List<ColumnRow> rows;
          List<List<LayoutUnit>> cellTops;
          auto groupTop = contentTop;
          for (size_t group = 0; group < grid.RowGroups.size(); ++group)
          {
            const auto &rowGroup = grid.RowGroups[group];
            auto &rowGroupLayout = rowGroupLayouts[group];
            auto firstRow = rows.size();
            // Its rows are placed from the table's top until they're all there.
            SetTablePartGeometry(*rowGroup.RowGroup, LayoutRect {});
            for (size_t rowIndex = 0; rowIndex < rowGroup.Rows.size(); ++rowIndex)
            {
              const auto &rowBox = *rowGroup.Rows[rowIndex];
              SetTablePartGeometry(rowBox, LayoutRect {});
              auto isCollapsed =
                rowBox.Style().Visibility() == css::computed::Visibility::Collapse
                || rowGroup.RowGroup->Style().Visibility() == css::computed::Visibility::Collapse;
              auto rowTop = rowGroupLayout.RowPositions[rowIndex];
              auto &row = rows.emplace_back(ColumnRow {
                groupTop + rowTop, std::max(rowGroupLayout.RowEnds[rowIndex] - rowTop, 0_lu), isCollapsed});
              row.BreakBefore = ColumnBreakOf(rowBox.Style().BreakBefore());
              row.BreakAfter = ColumnBreakOf(rowBox.Style().BreakAfter());
              if (!rowIndex)
              {
                row.BreakBefore =
                  std::max(row.BreakBefore, ColumnBreakOf(rowGroup.RowGroup->Style().BreakBefore()));
              }
              if (rowIndex + 1 == rowGroup.Rows.size())
              {
                row.BreakAfter =
                  std::max(row.BreakAfter, ColumnBreakOf(rowGroup.RowGroup->Style().BreakAfter()));
              }
            }
            auto &tops = cellTops.emplace_back(rowGroup.Cells.size());
            rowGroupLayout.ContentOffsets.resize(rowGroup.Cells.size());
            for (size_t index = 0; index < rowGroup.Cells.size(); ++index)
            {
              const auto &cell = rowGroup.Cells[index];
              auto &laidOut = rowGroupLayout.Cells[index];
              const auto &cellEdges = rowGroupLayout.CellEdges[index];
              auto cellHeight = std::max(rowGroupLayout.RowEnds[cell.Row + cell.RowSpan - 1]
                                           - rowGroupLayout.RowPositions[cell.Row],
                                         0_lu);
              auto isOrthogonal = BlockLayoutIsOrthogonal(*cell.Box);
              auto offset = isOrthogonal ? 0_lu
                                         : TableCellContentOffset(*cell.Box, laidOut, cellEdges, cellHeight,
                                                                  rowGroupLayout.RowBaselines[cell.Row]);
              auto cellWidth = columnPositions[cell.Column + cell.ColumnSpan] - columnPositions[cell.Column]
                               - spacing.Width();
              auto &row = rows[firstRow + cell.Row];
              tops[index] = row.Top;
              laidOut.Fragment.BorderBoxRect = LayoutRect(
                0_lu, row.Top, isOrthogonal ? cellWidth : laidOut.Fragment.BorderBoxRect.Width(), cellHeight);
              auto &item = row.Items.emplace_back(ColumnRowItem {
                cell.Box, &laidOut.Fragment, &tops[index], &laidOut.FirstBaseline, &laidOut.LastBaseline});
              item.ContainingBlockWidth = contentWidth;
              item.IsStretched = true;
              item.LastRow = firstRow + cell.Row + cell.RowSpan - 1;
              item.CellEdges = cellEdges;
              item.AlignedContentOffset = offset;
              item.ContentOffset = &rowGroupLayout.ContentOffsets[index];
            }
            groupTop += rowGroupLayout.RowPositions.back();
          }
          if (!rows.empty())
          {
            auto end =
              columnFlowTop + PlaceRowsInColumns(*columns, table, rows.front().Top, rows, tableBoxTop > 0);
            end = columnFlow.EndOfMargin(end, end + spacing.Height()) - columnFlowTop;
            // Where they are in their row groups, each of which ends with its last row.
            for (size_t group = grid.RowGroups.size(), next = rows.size(); group-- > 0;)
            {
              auto &rowGroupLayout = rowGroupLayouts[group];
              auto rowCount = grid.RowGroups[group].Rows.size();
              auto firstRow = next - rowCount;
              auto groupStart = !group ? contentTop : rowCount ? rows[firstRow].Top : end;
              for (size_t row = 0; row < rowCount; ++row)
              {
                rowGroupLayout.RowPositions[row] = rows[firstRow + row].Top - groupStart;
                rowGroupLayout.RowEnds[row] = rowGroupLayout.RowPositions[row] + rows[firstRow + row].Height;
              }
              rowGroupLayout.Top = groupStart;
              rowGroupLayout.RowPositions.back() =
                rowCount ? std::min(end - groupStart, rowGroupLayout.RowEnds.back() + spacing.Height())
                         : end - groupStart;
              end = groupStart;
              next = firstRow;
            }
          }
        }

        // Relatively positioned parts of it are offset in its content box.
        auto offsetsBasis = specifiedHeight > 0 ? Maybe<LayoutUnit>(specifiedHeight) : null;
        // Those containing absolutely positioned boxes have no borders or padding of their own.
        auto placeOutOfFlowBoxes = [&](const ElementBox &part, BoxFragment &partFragment)
        {
          if (part.IsContainingBlockForOutOfFlowPosition())
          {
            PlaceOutOfFlowBoxes(part, partFragment,
                                LayoutRect(LayoutPoint {}, partFragment.BorderBoxRect.Size()));
          }
        };
        for (size_t group = 0; group < grid.RowGroups.size(); ++group)
        {
          const auto &rowGroup = grid.RowGroups[group];
          auto rowCount = rowGroup.Rows.size();
          auto &cells = rowGroupLayouts[group].Cells;
          const auto &cellEdges = rowGroupLayouts[group].CellEdges;
          const auto &rowPositions = rowGroupLayouts[group].RowPositions;
          const auto &rowEnds = rowGroupLayouts[group].RowEnds;
          auto &rowBaselines = rowGroupLayouts[group].RowBaselines;
          // The row group spans the table's content box, and its rows it; each cell stretches to the rows it
          // spans, with its content moved down to align it in there, in the fragment of the row it starts in.
          if (columns)
          {
            rowGroupTop = rowGroupLayouts[group].Top;
          }
          BoxFragment rowGroupFragment;
          rowGroupFragment.GeneratingBox = ShareCheckedPtr<const Box>(rowGroup.RowGroup);
          rowGroupFragment.PaintsOwnBorders = false;
          rowGroupFragment.PaintsOwnBackground = false;
          auto cellContentBottom = Maybe<LayoutUnit> {};
          auto lastCellContentBottom = Maybe<LayoutUnit> {};
          auto &groupCellRects = cellRects.emplace_back(rowGroup.Cells.size());
          rowGroupFragment.BorderBoxRect =
            LayoutRect(border.Left + padding.Left, rowGroupTop, contentWidth, rowPositions.back());
          SetTablePartGeometry(*rowGroup.RowGroup, rowGroupFragment.BorderBoxRect);
          // A row's or row group's images are positioned in it, less the border spacing at its ends, as the
          // render tree has them.
          auto ends = spacing.Width();
          auto groupTop = group ? 0_lu : spacing.Height();
          rowGroupFragment.CellsBackgroundRect = LayoutRect(
            ends, groupTop, contentWidth - ends - ends, rowPositions.back() - groupTop - spacing.Height());
          for (size_t rowIndex = 0; rowIndex < rowCount; ++rowIndex)
          {
            const auto &row = *rowGroup.Rows[rowIndex];
            // A collapsed row, or any row of a collapsed row group, is 0 high.
            auto rowHeight =
              row.Style().Visibility() == css::computed::Visibility::Collapse
                  || rowGroup.RowGroup->Style().Visibility() == css::computed::Visibility::Collapse
                ? 0_lu
                : rowEnds[rowIndex] - rowPositions[rowIndex];
            BoxFragment rowFragment;
            rowFragment.GeneratingBox = ShareCheckedPtr<const Box>(&row);
            rowFragment.PaintsOwnBorders = false;
            rowFragment.PaintsOwnBackground = false;
            rowFragment.BorderBoxRect = LayoutRect(0_lu, rowPositions[rowIndex], contentWidth, rowHeight);
            SetTablePartGeometry(row, rowFragment.BorderBoxRect);
            rowFragment.CellsBackgroundRect = LayoutRect(ends, 0_lu, contentWidth - ends - ends, rowHeight);
            for (size_t index = 0; index < rowGroup.Cells.size(); ++index)
            {
              const auto &cell = rowGroup.Cells[index];
              if (cell.Row != rowIndex)
              {
                continue;
              }
              auto &laidOut = cells[index];
              auto isOrthogonal = BlockLayoutIsOrthogonal(*cell.Box);
              // One that spans rows is only as high in a column flow as those were before it broke them, as
              // in Chrome.
              auto cellHeight = columns && cell.RowSpan > 1 && !isOrthogonal
                                  ? laidOut.Fragment.BorderBoxRect.Height()
                                  : rowEnds[cell.Row + cell.RowSpan - 1] - rowPositions[cell.Row];
              auto spannedWidth = columnPositions[cell.Column + cell.ColumnSpan]
                                  - columnPositions[cell.Column] - spacing.Width();
              if (!columns
                  && (isOrthogonal ? cellHeight > laidOut.Fragment.BorderBoxRect.Height()
                                   : TableCellResolvesPercentageHeights(*cell.Box, laidOut, cellHeight)))
              {
                // An orthogonal cell's lines are as long as its row is high. The percentage heights in
                // another are of its row's: it's laid out again that high, and may move the row's baseline.
                auto unusedFloats = CreateBlockLayoutFloats(*cell.Box);
                laidOut =
                  LayoutBlockBox(*cell.Box, contentWidth, null, 0_lu, 0_lu, *unusedFloats, null,
                                 std::max(0_lu, spannedWidth - cellEdges[index].HorizontalBorderAndPadding()),
                                 std::max(0_lu, cellHeight - cellEdges[index].VerticalBorderAndPadding()),
                                 cellEdges[index].Border);
                if (TableCellIsBaselineAligned(*cell.Box))
                {
                  auto baseline = TableCellBaseline(laidOut, cellEdges[index]);
                  if (baseline > cellEdges[index].Border.Top + cellEdges[index].Padding.Top)
                  {
                    rowBaselines[cell.Row] = std::max(rowBaselines[cell.Row], baseline);
                  }
                }
              }
              auto cellWidth = laidOut.Fragment.BorderBoxRect.Width();
              auto offset = 0_lu;
              auto contentOffset = 0_lu;
              if (isOrthogonal)
              {
                // An orthogonal cell is as wide as its columns along its own block axis, which its content is
                // aligned along, as the render tree has it; it has no baseline in its row.
                const auto &verticalAlign = cell.Box->Style().VerticalAlign();
                auto extra = std::max(0_lu, spannedWidth - cellWidth);
                contentOffset = verticalAlign.IsMiddle()   ? extra / 2
                                : verticalAlign.IsBottom() ? extra
                                                           : 0_lu;
                cellWidth = spannedWidth;
              }
              else if (columns)
              {
                offset = rowGroupLayouts[group].ContentOffsets[index];
              }
              else
              {
                offset = TableCellContentOffset(*cell.Box, laidOut, cellEdges[index], cellHeight,
                                                rowBaselines[rowIndex]);
                contentOffset = offset;
              }
              MoveTableCellContent(laidOut.Fragment, contentOffset);
              if (collapsed && !isOrthogonal)
              {
                const auto &cellBorder = cellEdges[index].Border;
                laidOut.Fragment.CollapsedBorder = RectEdges<LayoutUnit> {cellBorder.Top, cellBorder.Right,
                                                                          cellBorder.Bottom, cellBorder.Left};
              }
              laidOut.Fragment.BorderBoxRect =
                LayoutRect((style.GetWritingMode().IsBidiLTR()
                              ? columnPositions[cell.Column]
                              : columnPositions.back() - columnPositions[cell.Column + cell.ColumnSpan])
                             + spacing.Width(),
                           // It's as high as its rows, whatever its content's height; in a collapsed one
                           // that can be below 0, as in the render tree, where it's invisible.
                           0_lu, cellWidth, cellHeight);
              auto &cellGeometry = _layoutState->EnsureGeometryForBox(*cell.Box);
              cellGeometry.SetTopLeft(laidOut.Fragment.BorderBoxRect.Location());
              if (columns && !isOrthogonal)
              {
                // It was laid out with what's above its content in its top border.
                SetBlockLayoutGeometryEdges(cellGeometry, cellEdges[index]);
              }
              laidOut.Fragment.PaintsOwnBorders = !collapsed;
              if (TableCellHidesEmptyCell(*cell.Box, collapsed.has_value()))
              {
                laidOut.Fragment.PaintsOwnBorders = false;
                laidOut.Fragment.PaintsOwnBackground = false;
              }
              if (auto column = TableColumnAt(grid, cell.RealColumn))
              {
                laidOut.Fragment.TableColumn = column->Index;
              }
              if (auto contentHeight = laidOut.Fragment.ContentBoxRect.Height())
              {
                auto contentBottom = rowPositions[rowIndex] + offset + cellEdges[index].Border.Top
                                     + cellEdges[index].Padding.Top + contentHeight;
                if (rowIndex == 0)
                {
                  cellContentBottom = std::max(cellContentBottom.value_or(contentBottom), contentBottom);
                }
                if (rowIndex + rowGroup.Cells[index].RowSpan >= rowCount)
                {
                  lastCellContentBottom =
                    std::max(lastCellContentBottom.value_or(contentBottom), contentBottom);
                }
              }
              // Its content box moves with its content, and it places its absolutely positioned boxes, and
              // overflows, as stretched: an orthogonal cell's along its own axes.
              {
                auto &cellFragment = laidOut.Fragment;
                cellFragment.ContentBoxRect.Move(0_lu, contentOffset);
                auto ownEdges = cellEdges[index];
                if (isOrthogonal)
                {
                  auto flowWritingMode = BlockLayoutFlowWritingMode(*cell.Box);
                  auto writingMode = cell.Box->Style().GetWritingMode();
                  ownEdges.Border = BlockLayoutEdgesInFlow(ownEdges.Border, flowWritingMode, writingMode);
                  ownEdges.Padding = BlockLayoutEdgesInFlow(ownEdges.Padding, flowWritingMode, writingMode);
                }
                ownEdges.Scrollbar = ScrollbarSpace(*cell.Box);
                auto ownSize = isOrthogonal ? cellFragment.BorderBoxRect.Size().TransposedSize()
                                            : cellFragment.BorderBoxRect.Size();
                if (cell.Box->IsContainingBlockForOutOfFlowPosition())
                {
                  RestoreStaticPositionsInCell(*cell.Box, cellFragment, contentOffset);
                  const auto &ownBorder = ownEdges.Border;
                  const auto &ownScrollbar = ownEdges.Scrollbar;
                  if (columns)
                  {
                    columns->ParallelBoxes.push_back(cell.Box);
                  }
                  PlaceOutOfFlowBoxes(*cell.Box, cellFragment,
                                      LayoutRect(ownBorder.Left + ownScrollbar.Left,
                                                 ownBorder.Top + ownScrollbar.Top,
                                                 ownSize.Width() - ownBorder.Left - ownBorder.Right
                                                   - ownScrollbar.Left - ownScrollbar.Right,
                                                 ownSize.Height() - ownBorder.Top - ownBorder.Bottom
                                                   - ownScrollbar.Top - ownScrollbar.Bottom));
                  if (columns)
                  {
                    columns->ParallelBoxes.pop_back();
                  }
                }
                cellFragment.ScrollableOverflow =
                  ScrollableOverflowRect(*cell.Box, cellFragment, ownSize, ownEdges,
                                         cellFragment.ContentBoxRect.MaxY() + ownEdges.Padding.Bottom);
              }
              groupCellRects[index] = laidOut.Fragment.BorderBoxRect;
              groupCellRects[index].Move(rowGroupFragment.BorderBoxRect.X(),
                                         rowGroupFragment.BorderBoxRect.Y() + rowPositions[rowIndex]);
              laidOut.Fragment.BorderBoxRect.Move(
                RelativePositionOffset(*cell.Box, contentWidth, offsetsBasis));
              rowFragment.Children.push_back(krys::move(laidOut.Fragment));
            }
            placeOutOfFlowBoxes(row, rowFragment);
            rowFragment.ScrollableOverflow = TablePartOverflow(rowFragment);
            rowFragment.BorderBoxRect.Move(RelativePositionOffset(row, contentWidth, offsetsBasis));
            rowGroupFragment.Children.push_back(krys::move(rowFragment));
          }
          placeOutOfFlowBoxes(*rowGroup.RowGroup, rowGroupFragment);
          rowGroupFragment.ScrollableOverflow = TablePartOverflow(rowGroupFragment);
          rowGroupFragment.BorderBoxRect.Move(
            RelativePositionOffset(*rowGroup.RowGroup, contentWidth, offsetsBasis));
          if (rowCount && !hasBaselineRow)
          {
            // The first row group with rows gives the baseline.
            hasBaselineRow = true;
            auto rowGroupOffset = LayoutUnit(rowGroupTop.ToInt());
            if (rowBaselines[0])
            {
              tableBaseline = rowGroupOffset + rowPositions[0] + rowBaselines[0];
            }
            else if (cellContentBottom)
            {
              tableBaseline = rowGroupOffset + *cellContentBottom;
            }
            else if (!rowGroup.Rows[0]->FirstChild())
            {
              tableBaseline = rowGroupOffset;
            }
          }
          if (rowCount)
          {
            auto lastRowBaseline = rowBaselines.back()
                                     ? Maybe<LayoutUnit>(rowPositions[rowCount - 1] + rowBaselines.back())
                                     : lastCellContentBottom;
            lastTableBaseline =
              lastRowBaseline ? Maybe<LayoutUnit>(LayoutUnit(rowGroupTop.ToInt()) + *lastRowBaseline) : null;
          }
          rowGroupTop += rowPositions.back();
          fragment.Children.push_back(krys::move(rowGroupFragment));
        }
        if (grid.RowGroups.empty() && !collapsesInQuirksMode)
        {
          rowGroupTop += specifiedHeight;
          if (columns)
          {
            // Its columns break the height it has with no rows.
            rowGroupTop = columns->Flow.Fill(columnFlowTop + contentTop, columnFlowTop + rowGroupTop, true)
                          - columnFlowTop;
          }
        }

        // Its columns, and its column groups around theirs.
        auto nextColumn = size_t {0};
        auto columnGroup = Maybe<size_t> {};
        for (const auto &entry : grid.Columns)
        {
          auto &column = fragment.TableColumns.emplace_back();
          column.GeneratingBox = ShareCheckedPtr<const Box>(entry.Box);
          if (entry.IsGroupWithColumns)
          {
            columnGroup = fragment.TableColumns.size() - 1;
            continue;
          }
          auto first = std::min(TableEffectiveColumnOf(grid, nextColumn), grid.ColumnCount);
          nextColumn += entry.Span;
          auto end = std::min(TableEffectiveColumnOf(grid, nextColumn - 1) + 1, grid.ColumnCount);
          if (first < end)
          {
            auto left = style.GetWritingMode().IsBidiLTR() ? columnPositions[first]
                                                           : columnPositions.back() - columnPositions[end];
            column.Rect =
              LayoutRect(border.Left + padding.Left + left + spacing.Width(), contentTop + spacing.Height(),
                         columnPositions[end] - columnPositions[first] - spacing.Width(),
                         std::max(0_lu, rowGroupTop - contentTop - spacing.Height() * 2));
          }
          if (entry.Group)
          {
            column.Group = columnGroup;
            fragment.TableColumns[*columnGroup].Rect.Unite(column.Rect);
          }
        }

        if (collapsed)
        {
          // The table paints each distinct border, from the one with the lowest precedence to the highest,
          // along the cells that have it, from the last row group's bottom right cell to the first's top
          // left.
          List<CollapsedBorder> distinctBorders;
          for (const auto &groupBorders : collapsed->Cells)
          {
            for (const auto &cellBorders : groupBorders)
            {
              for (const auto *side :
                   {&cellBorders.Left, &cellBorders.Right, &cellBorders.Top, &cellBorders.Bottom})
              {
                if (side->Exists()
                    && std::ranges::none_of(distinctBorders, [&](const CollapsedBorder &other)
                                            { return other.IsSameIgnoringColor(*side); }))
                {
                  distinctBorders.push_back(*side);
                }
              }
            }
          }
          std::ranges::sort(distinctBorders, CollapsedBorderLoses);
          for (const auto &distinctBorder : distinctBorders)
          {
            for (auto group = grid.RowGroups.size(); group-- > 0;)
            {
              const auto &rowGroup = grid.RowGroups[group];
              for (auto row = rowGroup.Rows.size(); row-- > 0;)
              {
                for (auto column = grid.ColumnCount; column-- > 0;)
                {
                  auto index = rowGroup.Slots[row][column];
                  // An invisible cell paints none of its collapsed borders.
                  if (!index || rowGroup.Cells[*index].Row != row || rowGroup.Cells[*index].Column != column
                      || css::used::Visibility(rowGroup.Cells[*index].Box->Style())
                           != css::computed::Visibility::Visible)
                  {
                    continue;
                  }
                  AddCollapsedBorderLines(fragment.CollapsedBorders, collapsed->Cells[group][*index],
                                          cellRects[group][*index], distinctBorder, style.GetWritingMode(),
                                          style.DeviceScaleFactor());
                }
              }
            }
          }
        }

        if (columns)
        {
          if (ClonesDecorations(table) && columns->Flow.CloneCount())
          {
            columns->Flow.EndClones(columns->Flow.CloneCount() - 1);
          }
          rowGroupTop = columns->Flow.Place(columnFlowTop + rowGroupTop, border.Bottom + padding.Bottom,
                                            BreakAppeal::LastResort)
                        - columnFlowTop;
        }
        auto height = rowGroupTop - contentTop;
        geometry.SetContentBoxHeight(height);
        auto tableBoxHeight = height + edges.VerticalBorderAndPadding();
        tableHeight = tableBoxTop + tableBoxHeight;
        if (auto breakAfter = columns ? _breaksAfterRows.find(&table) : _breaksAfterRows.end();
            breakAfter != _breaksAfterRows.end() && breakAfter->second == ColumnBreak::Force
            && !EndTablePart(table, true))
        {
          // The columns break between it and the caption below it.
          auto forcedTop = columns->Flow.ForceBreak(columnFlowTop + tableHeight);
          tableHeight = forcedTop ? *forcedTop - columnFlowTop : tableHeight;
        }
        layoutCaptions(css::computed::CaptionSide::Bottom);
        fragment.BorderBoxRect = LayoutRect(contentLeft + margin.Left, top, width, tableHeight);
        if (!grid.Captions.empty())
        {
          fragment.DecorationRect = LayoutRect(0_lu, tableBoxTop, width, tableBoxHeight);
          if (table.IsInlineTableBox())
          {
            // They take room on its line too.
            geometry.SetContentBoxHeight(tableHeight - edges.VerticalBorderAndPadding());
          }
        }
        fragment.ContentBoxRect = LayoutRect(border.Left + padding.Left, contentTop, contentWidth, height);
        if (table.IsContainingBlockForOutOfFlowPosition())
        {
          // Its captions are in it too, but not in its borders, as in Chrome.
          PlaceOutOfFlowBoxes(table, fragment,
                              LayoutRect(border.Left, border.Top, width - border.Left - border.Right,
                                         tableHeight - border.Top - border.Bottom));
        }
        fragment.ScrollableOverflow = TablePartOverflow(fragment);
        auto topMargins = AdjoiningMargins {};
        topMargins.Add(margin.Top);
        auto bottomMargins = AdjoiningMargins {};
        bottomMargins.Add(margin.Bottom);
        // An inline-block it's in takes no baseline from it, as the render tree has it.
        auto laidOut = LaidOutBlockBox {krys::move(fragment), margin, topMargins, bottomMargins, false, null};
        if (!table.IsLayoutContainmentBox())
        {
          laidOut.FirstBaseline = tableBaseline;
          laidOut.LastBaseline = lastTableBaseline;
        }
        return laidOut;
      }

      /// @brief Gives the inline formatting context and float placement the geometry of a row group or row,
      /// at @p rect in its parent.
      void SetTablePartGeometry(const ElementBox &box, const LayoutRect &rect) noexcept
      {
        auto &geometry = _layoutState->EnsureGeometryForBox(box);
        SetBlockLayoutGeometryEdges(geometry, {});
        geometry.SetContentBoxWidth(rect.Width());
        geometry.SetContentBoxHeight(rect.Height());
        geometry.SetTopLeft(rect.Location());
      }

      /// @brief Whether @p box is a form control's, which sizes itself as a replaced box does; a fieldset
      /// isn't one.
      KRYS_NODISCARD bool IsFormControlBox(const Box &box) const noexcept
      {
        const auto *element = _tree.GeneratingElement(box);
        const auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
        return htmlElement && Is<HTMLFormControlElement>(*htmlElement)
               && !Is<HTMLFieldSetElement>(*htmlElement);
      }

      /// @brief Whether @p box, laid out in a table cell whose row isn't sized yet, is only as high as its
      /// minimum height, so that what it scrolls doesn't size the row: a scroll container with a percentage
      /// height directly in the cell, if the cell's height is fixed or its table's isn't auto. (In any other
      /// cell its content sizes it, as in Chrome.)
      /// @see https://drafts.csswg.org/css-tables-3/#row-layout
      KRYS_NODISCARD bool LeavesTableRowUnsized(const ElementBox &box) const noexcept
      {
        const auto &style = box.Style();
        auto overflow = BlockLayoutBlockOverflow(style);
        if (!style.LogicalHeight().IsPercentOrCalculated()
            || (overflow != css::computed::Overflow::Scroll && overflow != css::computed::Overflow::Auto)
            || box.IsInitialContainingBlock() || !box.Parent().IsTableCell() || !box.IsBlockLevelBox()
            || !box.IsInFlow() || box.IsReplacedBox() || IsFormControlBox(box))
        {
          return false;
        }
        const auto &cell = box.Parent();
        const auto &table = cell.Parent().Parent().Parent();
        return cell.Style().LogicalHeight().TryFixed() || TableSpecifiesHeight(table);
      }

      /// @brief Whether @p table's height is specified, rather than its content's.
      KRYS_NODISCARD static bool TableSpecifiesHeight(const ElementBox &table) noexcept
      {
        const auto &height = table.Style().LogicalHeight();
        return !height.IsAuto() && !BlockLayoutIsContentSize(height);
      }

      /// @brief Whether a cell, laid out @p laidOut and stretched @p height high, is laid out again that high
      /// for what's in it with percentage heights to resolve them against: if its own height is fixed, or the
      /// table has a height that stretches it. In any other cell they act as auto.
      /// @see https://drafts.csswg.org/css-tables-3/#row-layout
      KRYS_NODISCARD static bool TableCellResolvesPercentageHeights(const ElementBox &cell,
                                                                    const LaidOutBlockBox &laidOut,
                                                                    LayoutUnit height) noexcept
      {
        const auto &table = cell.Parent().Parent().Parent();
        if (!cell.Style().LogicalHeight().TryFixed()
            && (!TableSpecifiesHeight(table) || height <= laidOut.Fragment.BorderBoxRect.Height()))
        {
          return false;
        }
        // Those of what's in anonymous blocks and inline boxes, which aren't containing blocks, are of the
        // cell's height too.
        auto hasPercentageHeights = [](this auto &self, const ElementBox &container) -> bool
        {
          for (auto *child = container.FirstChild(); child; child = child->NextSibling())
          {
            const auto *childBox = DynamicDowncast<ElementBox>(*child);
            if (!childBox)
            {
              continue;
            }
            const auto &style = childBox->Style();
            auto isTransparent =
              childBox->IsInlineBox() || (childBox->IsAnonymous() && childBox->IsBlockBox());
            if (isTransparent ? self(*childBox) : HasHeightOfContainingBlock(style))
            {
              return true;
            }
          }
          return false;
        };
        return hasPercentageHeights(cell);
      }

      /// @brief Whether the image @p box takes no space, as the render tree's do: an inline one that failed
      /// to load with an empty `alt`, unless it's sized in quirks mode.
      KRYS_NODISCARD bool ImageCollapsesToEmpty(const ElementBox &box) const noexcept
      {
        const auto *missingImage = _tree.MissingImage(box);
        if (!missingImage || !missingImage->ShowsBrokenImage || !missingImage->AltText.empty()
            || box.Style().Display() != css::computed::Display::Inline)
        {
          return false;
        }
        auto *element = _tree.GeneratingElement(box);
        if (!element || !element->HasAttribute(u8"alt"))
        {
          return false;
        }
        return _tree.GetDocument().InNoQuirksMode()
               || (box.Style().LogicalWidth().IsAuto() && box.Style().LogicalHeight().IsAuto());
      }

      /// @brief Whether @p cell aligns its content to its row's baseline.
      KRYS_NODISCARD static bool TableCellIsBaselineAligned(const ElementBox &cell) noexcept
      {
        const auto &verticalAlign = cell.Style().VerticalAlign();
        return !verticalAlign.IsTop() && !verticalAlign.IsMiddle() && !verticalAlign.IsBottom()
               && !verticalAlign.IsWebkitBaselineMiddle();
      }

      /// @brief A cell's baseline from its border box's top: its first line's, or else the bottom of its
      /// content box.
      /// @see https://www.w3.org/TR/CSS2/tables.html#height-layout
      KRYS_NODISCARD static LayoutUnit TableCellBaseline(const LaidOutBlockBox &cell,
                                                         const BlockLayoutBoxEdges &edges) noexcept
      {
        return cell.FirstBaseline.value_or(cell.Fragment.BorderBoxRect.Height() - edges.Border.Bottom
                                           - edges.Padding.Bottom);
      }

      /// @brief How far a cell's content moves down to align it in a row @p rowHeight high whose baseline is
      /// @p rowBaseline: to the baseline, or the top, middle or bottom.
      KRYS_NODISCARD static LayoutUnit TableCellContentOffset(const ElementBox &cell,
                                                              const LaidOutBlockBox &laidOut,
                                                              const BlockLayoutBoxEdges &edges,
                                                              LayoutUnit rowHeight,
                                                              LayoutUnit rowBaseline) noexcept
      {
        const auto &verticalAlign = cell.Style().VerticalAlign();
        auto height = laidOut.Fragment.BorderBoxRect.Height();
        if (verticalAlign.IsMiddle())
        {
          return (rowHeight - height) / 2;
        }
        if (verticalAlign.IsBottom())
        {
          return rowHeight - height;
        }
        if (!TableCellIsBaselineAligned(cell))
        {
          return 0_lu;
        }
        auto baseline = TableCellBaseline(laidOut, edges);
        auto borderAndPaddingTop = edges.Border.Top + edges.Padding.Top;
        // One with no lines or blocks has nothing to align, and the static positions in it stay at its top.
        if (baseline == borderAndPaddingTop
            && (!cell.FirstInFlowChild() || (HasInlineContent(cell) && !laidOut.FirstBaseline)))
        {
          return 0_lu;
        }
        return baseline > borderAndPaddingTop || !height ? rowBaseline - baseline : 0_lu;
      }

      /// @brief Where a float avoider goes beside the floats: its border box's top left in its parent, and
      /// its border box width if that's auto and narrowed to fit.
      struct FloatAvoidance
      {
        LayoutUnit Top;
        LayoutUnit Left;
        Maybe<LayoutUnit> BorderBoxWidth;
      };

      /// @brief Whether @p box, a float avoider in a containing block @p width wide, narrows to the line
      /// beside the floats: its width is auto, or it (or a limit on it) fills what's available, or fits its
      /// content in that. A replaced box's auto width comes from its content, so it doesn't narrow, nor does
      /// a box in an orthogonal flow, whose width in this one is its height.
      KRYS_NODISCARD static bool NarrowsBesideFloats(const ElementBox &box, LayoutUnit width) noexcept
      {
        if (BlockLayoutIsOrthogonal(box))
        {
          return false;
        }
        auto isOfAvailable = [&](const auto &size)
        {
          return size.IsFillAvailable() || (size.IsFitContent() && !box.IsReplacedBox());
        };
        const auto &style = box.Style();
        return (!box.IsReplacedBox() && !BlockLayoutContentSize(style.LogicalWidth(), width, 0_lu, style))
               || isOfAvailable(style.LogicalWidth()) || isOfAvailable(style.LogicalMinWidth())
               || isOfAvailable(style.LogicalMaxWidth());
      }

      /// @brief The highest bottom below @p top in @p parent of a float's margin box.
      KRYS_NODISCARD Maybe<LayoutUnit> NextFloatBottom(const ElementBox &parent, LayoutUnit top,
                                                       const PlacedFloats &placedFloats) const noexcept
      {
        auto offset = OffsetInBlockFormattingContext(parent, placedFloats).Y();
        auto next = Maybe<LayoutUnit> {};
        for (const auto &item : placedFloats.GetList())
        {
          auto bottom = item.AbsoluteRectWithMargin().Bottom() - offset;
          if (bottom > top && (!next || bottom < *next))
          {
            next = bottom;
          }
        }
        return next;
      }

      /// @brief Where a float avoider that starts before floats in later columns goes, and what it leaves
      /// those there.
      struct PlaceBeforeFloats
      {
        LayoutUnit Left;
        Maybe<LayoutUnit> BorderBoxWidth;
        List<ColumnFlow::Skip> Skips;
      };

      /// @brief Where @p child, a float avoider in @p parent that's been laid out at @p borderBox, goes in
      /// @p columnFlow if it fits at @p top beside the floats in the column that's in, but not beside those
      /// in the columns after it that it goes on in, or nothing otherwise. @p columnFlowTop is where @p
      /// parent is in the flow.
      /// @see https://drafts.csswg.org/css-break-3/#varying-size-boxes
      KRYS_NODISCARD Maybe<PlaceBeforeFloats>
        PlaceBeforeFloatsInLaterColumns(const ColumnFlow &columnFlow, const ElementBox &parent,
                                        const ElementBox &child, LayoutUnit width, LayoutUnit contentLeft,
                                        LayoutUnit columnFlowTop, const LayoutRect &borderBox, LayoutUnit top,
                                        const PlacedFloats &placedFloats) const noexcept
      {
        auto endOfColumn = columnFlow.EndOfColumnAt(columnFlowTop + top);
        if (columnFlow.IsRestarting() || endOfColumn == LayoutUnit::Max()
            || IsMonolithic(child, _tree.GeneratingElement(child)))
        {
          return null;
        }
        auto heightHere = endOfColumn - columnFlowTop - top;
        if (borderBox.Height() <= heightHere)
        {
          return null;
        }
        auto borderBoxWidth = NarrowsBesideFloats(child, width) ? null : Maybe<LayoutUnit>(borderBox.Width());
        auto whole = AvoidFloats(parent, child, borderBoxWidth, width, contentLeft, top, borderBox.Height(),
                                 placedFloats);
        if (whole.Top == top && whole.BorderBoxWidth.value_or(1_lu) > 0)
        {
          return null;
        }
        auto here =
          AvoidFloats(parent, child, borderBoxWidth, width, contentLeft, top, heightHere, placedFloats);
        if (here.Top != top)
        {
          return null;
        }
        auto place = PlaceBeforeFloats {here.Left, here.BorderBoxWidth, {}};
        auto right = here.Left
                     + (borderBoxWidth        ? *borderBoxWidth
                        : here.BorderBoxWidth ? *here.BorderBoxWidth
                                              : contentLeft + width - here.Left);
        auto offset = OffsetInBlockFormattingContext(parent, placedFloats);
        auto lowest = 0_lu;
        for (const auto &item : placedFloats.GetList())
        {
          lowest = std::max(lowest, item.AbsoluteRectWithMargin().Bottom() - offset.Y() + columnFlowTop);
        }
        for (auto columnTop = columnFlow.NextColumnTopAt(columnFlowTop + top); columnTop < lowest;)
        {
          auto next = columnFlow.NextColumnTopAt(columnTop);
          auto skipped = 0_lu;
          for (const auto &item : placedFloats.GetList())
          {
            const auto &rect = item.AbsoluteRectWithMargin();
            auto floatTop = rect.Top() - offset.Y() + columnFlowTop;
            auto floatBottom = rect.Bottom() - offset.Y() + columnFlowTop;
            if (floatTop < next && floatBottom > columnTop && rect.Left() - offset.X() < right
                && rect.Right() - offset.X() > here.Left)
            {
              skipped = std::max(skipped, std::min(floatBottom, next) - columnTop);
            }
          }
          if (skipped > 0)
          {
            place.Skips.push_back({columnTop, skipped});
          }
          if (next <= columnTop)
          {
            break;
          }
          columnTop = next;
        }
        return place.Skips.empty() ? null : Maybe<PlaceBeforeFloats>(krys::move(place));
      }

      /// @brief A float avoider laid out beside the floats, with its border box's top left in its parent.
      struct LaidOutFloatAvoider
      {
        LaidOutBlockBox LaidOut;
        LayoutPoint TopLeft;
      };

      /// @brief Lays out @p child, a float avoider in @p parent that narrows beside the floats, in the first
      /// place from @p top down that it fits: as wide as the line there, or if it's higher than the floats
      /// leave that, as the narrower line it reaches down to; or else from the next float's bottom. It has
      /// been laid out at @p top already, as @p laidOut, in a line @p laidOutWidth wide (null for a whole
      /// one). In a column flow, @p layOut may put it further down than it's told.
      /// @see https://www.w3.org/TR/CSS2/visuren.html#bfc-next-to-float
      template <typename TLayOut>
      KRYS_NODISCARD LaidOutFloatAvoider LayoutBesideFloats(const ElementBox &parent, const ElementBox &child,
                                                            LayoutUnit width, LayoutUnit contentLeft,
                                                            LayoutUnit top, LaidOutBlockBox laidOut,
                                                            Maybe<LayoutUnit> laidOutWidth,
                                                            const PlacedFloats &placedFloats,
                                                            TLayOut layOut) noexcept
      {
        auto laidOutTop = top;
        for (auto height = 0_lu;;)
        {
          auto placement = AvoidFloats(parent, child, null, width, contentLeft, top, height, placedFloats);
          if (placement.Top != top)
          {
            // Nothing so high fits there at all.
            height = 0_lu;
            top = placement.Top;
          }
          if (top != laidOutTop || placement.BorderBoxWidth != laidOutWidth)
          {
            laidOut = layOut(top, placement.BorderBoxWidth);
            laidOutTop = laidOut.Fragment.BorderBoxRect.Y();
            laidOutWidth = placement.BorderBoxWidth;
            if (laidOutTop != top)
            {
              // It went to the next column, beside what floats are there.
              height = 0_lu;
              top = laidOutTop;
              continue;
            }
          }
          auto size = laidOut.Fragment.BorderBoxRect.Size();
          auto fitted =
            AvoidFloats(parent, child, size.Width(), width, contentLeft, top, size.Height(), placedFloats);
          if (fitted.Top == top && fitted.BorderBoxWidth == placement.BorderBoxWidth)
          {
            return {krys::move(laidOut), LayoutPoint(fitted.Left, top)};
          }
          if (size.Height() > height)
          {
            height = size.Height();
            continue;
          }
          auto next = NextFloatBottom(parent, top, placedFloats);
          if (!next)
          {
            return {krys::move(laidOut), LayoutPoint(fitted.Left, top)};
          }
          height = 0_lu;
          top = *next;
        }
      }

      /// @brief How far left and right a line from @p top to @p bottom in @p parent's content box, which goes
      /// from @p contentLeft to @p contentRight, reaches between the floats beside it.
      KRYS_NODISCARD Pair<LayoutUnit, LayoutUnit>
        LineBesideFloats(const ElementBox &parent, LayoutUnit contentLeft, LayoutUnit contentRight,
                         LayoutUnit top, LayoutUnit bottom, const PlacedFloats &placedFloats,
                         FloatingContext::FloatEdges floatEdges) const noexcept
      {
        auto constraints =
          FloatingContext(parent, *_layoutState, placedFloats)
            .GetConstraints(top, bottom, FloatingContext::MayBeAboveLastFloat::Yes, floatEdges);
        auto left = constraints.Start ? Maybe<LayoutUnit>(constraints.Start->X) : null;
        auto right = constraints.End ? Maybe<LayoutUnit>(constraints.End->X) : null;
        if (!parent.Style().GetWritingMode().IsBidiLTR())
        {
          // Right to left, they're measured from its right edge, and start there.
          auto parentWidth = _layoutState->GeometryForBox(parent).BorderBoxWidth();
          left = constraints.End ? Maybe<LayoutUnit>(parentWidth - constraints.End->X) : null;
          right = constraints.Start ? Maybe<LayoutUnit>(parentWidth - constraints.Start->X) : null;
        }
        return {left ? std::max(contentLeft, *left) : contentLeft,
                right ? std::min(contentRight, *right) : contentRight};
      }

      /// @brief Finds where @p child, a float avoider in @p parent's content box (@p contentLeft, @p width
      /// wide), goes from @p top so that a border box @p height high doesn't overlap the floats: the first
      /// position, from @p top down to each float's bottom in turn, where the line beside the floats is wide
      /// enough for @p borderBoxWidth, or for an auto width (null) at all. An auto width narrows to the line,
      /// less the margins the floats don't already take up.
      KRYS_NODISCARD FloatAvoidance AvoidFloats(const ElementBox &parent, const ElementBox &child,
                                                Maybe<LayoutUnit> borderBoxWidth, LayoutUnit width,
                                                LayoutUnit contentLeft, LayoutUnit top, LayoutUnit height,
                                                const PlacedFloats &placedFloats) const noexcept
      {
        auto narrows = NarrowsBesideFloats(child, width);
        auto margin = ResolveBlockLayoutBoxEdges(child, width).Margin;
        auto contentRight = contentLeft + width;
        auto leftIsAuto = BlockLayoutMargin(child, LogicalBoxSide::LogicalLeft).IsAuto();
        auto rightIsAuto = BlockLayoutMargin(child, LogicalBoxSide::LogicalRight).IsAuto();
        // Auto margins share out the line beside the floats, as the render tree has them. It goes to the
        // line's start: its right end, right to left.
        auto isLeftToRight = parent.Style().GetWritingMode().IsBidiLTR();
        auto placeIn = [&](LayoutUnit lineLeft, LayoutUnit lineRight)
        {
          auto lineWidth = lineRight - lineLeft;
          auto left = lineLeft == contentLeft ? contentLeft + margin.Left
                                              : std::max(contentLeft + margin.Left, lineLeft);
          if (!borderBoxWidth)
          {
            return left;
          }
          auto right = (lineRight == contentRight ? contentRight - margin.Right
                                                  : std::min(contentRight - margin.Right, lineRight))
                       - *borderBoxWidth;
          if (*borderBoxWidth < lineWidth && (leftIsAuto || rightIsAuto))
          {
            return leftIsAuto && rightIsAuto ? lineLeft + (lineWidth - *borderBoxWidth) / 2
                   : leftIsAuto              ? std::max(left, right)
                                             : std::min(left, right);
          }
          return isLeftToRight ? left : right;
        };
        for (auto candidateTop = top;;)
        {
          auto [lineLeft, lineRight] =
            LineBesideFloats(parent, contentLeft, contentRight, candidateTop, candidateTop + height,
                             placedFloats, FloatingContext::FloatEdges::MarginBox);
          if (lineLeft == contentLeft && lineRight == contentRight)
          {
            return {candidateTop, placeIn(contentLeft, contentRight), null};
          }

          auto lineWidth = lineRight - lineLeft;
          auto widthBesideFloats = borderBoxWidth.value_or(0_lu);
          if (narrows)
          {
            // A positive margin the floats already reach past isn't taken off again.
            widthBesideFloats = lineWidth - margin.Left - margin.Right;
            if (margin.Left > 0)
            {
              widthBesideFloats +=
                lineLeft > contentLeft + margin.Left ? margin.Left : lineLeft - contentLeft;
            }
            if (margin.Right > 0)
            {
              widthBesideFloats +=
                contentRight - lineRight > margin.Right ? margin.Right : contentRight - lineRight;
            }
          }
          auto left = placeIn(lineLeft, lineRight);
          // An auto width that narrowed as far as its content or min width lets it may still not fit.
          if (std::max(widthBesideFloats, borderBoxWidth.value_or(0_lu)) <= std::max(0_lu, lineWidth))
          {
            return {candidateTop, left, narrows ? Maybe<LayoutUnit>(widthBesideFloats) : null};
          }

          auto nextFloatBottom = NextFloatBottom(parent, candidateTop, placedFloats);
          if (!nextFloatBottom)
          {
            return {candidateTop, left, narrows ? Maybe<LayoutUnit>(widthBesideFloats) : null};
          }
          candidateTop = *nextFloatBottom;
        }
      }

      /// @brief Where the content of an empty line would start in place of @p child, an inline-level box
      /// among the blocks in @p parent that's absolutely positioned: a rectangle of no width in @p line,
      /// which spans the content box, beside the floats there, indented on the first line, and aligned as
      /// text is.
      /// @see https://drafts.csswg.org/css-position-3/#staticpos-rect
      KRYS_NODISCARD LayoutRect EmptyLineContentRect(const ElementBox &parent, const ElementBox &child,
                                                     const LayoutRect &line,
                                                     const PlacedFloats &placedFloats) const noexcept
      {
        const auto &style = parent.Style();
        auto [left, right] = LineBesideFloats(parent, line.X(), line.MaxX(), line.Y(), line.Y(), placedFloats,
                                              FloatingContext::FloatEdges::Shape);
        auto isFirstLine = true;
        for (const auto *sibling = child.PreviousSibling(); sibling; sibling = sibling->PreviousSibling())
        {
          isFirstLine = isFirstLine && !sibling->IsInFlow();
        }
        const auto &textIndent = style.TextIndent();
        auto indent = isFirstLine != textIndent.Hanging.has_value()
                        ? css::ToUsed<LayoutUnit>(textIndent.Length, line.Width(), style.UsedZoomForLength())
                        : 0_lu;
        auto offset = indent
                      + LayoutUnit(InlineFormattingUtils::HorizontalAlignmentOffset(
                        style, indent.ToFloat(), (right - left).ToFloat(), 0.f, false));
        return LayoutRect(style.GetWritingMode().IsBidiLTR() ? left + offset : right - offset, line.Y(), 0_lu,
                          0_lu);
      }

      /// @brief Gives @p box, if it's a float, the shape its `shape-outside` has content flow around, now
      /// that it's laid out as @p laidOut in a containing block @p containingBlockWidth wide.
      static void SetFloatShape(const ElementBox &box, const LaidOutBlockBox &laidOut,
                                LayoutUnit containingBlockWidth) noexcept
      {
        if (!box.IsFloatingPositioned() || (box.Style().ShapeOutside().IsNone() && !box.Shape()))
        {
          return;
        }
        auto flowWritingMode = BlockLayoutFlowWritingMode(box);
        auto ownWritingMode = box.Style().GetWritingMode();
        auto edges = ResolveBlockLayoutBoxEdges(box, containingBlockWidth);
        auto physical = [](const BlockLayoutEdges &logical, WritingMode writingMode)
        {
          return BlockLayoutPhysicalEdges({logical.Top, logical.Right, logical.Bottom, logical.Left},
                                          writingMode);
        };
        auto size = laidOut.Fragment.BorderBoxRect.Size();
        const_cast<ElementBox &>(box).SetShape(
          MakeFloatShape(box.Style(),
                         {flowWritingMode.IsVertical() ? size.TransposedSize() : size,
                          physical(laidOut.Margin, flowWritingMode), physical(edges.Border, ownWritingMode),
                          physical(edges.Padding, ownWritingMode)},
                         flowWritingMode, containingBlockWidth));
      }

      /// @brief Places a float child of @p parent, whose content box starts at @p contentLeft and is @p width
      /// wide, from its static position @p staticTop, and adds its fragment to @p fragment.
      /// @see https://www.w3.org/TR/CSS2/visuren.html#float-position
      void PlaceFloat(const ElementBox &floatBox, const ElementBox &parent, LayoutUnit width,
                      Maybe<LayoutUnit> containingBlockHeight, LayoutUnit contentLeft, LayoutUnit staticTop,
                      PlacedFloats &placedFloats, BoxFragment &fragment) noexcept
      {
        auto laidOut =
          LayoutBlockBox(floatBox, width, containingBlockHeight, contentLeft,
                         staticTop + ResolveBlockLayoutBoxEdges(floatBox, width).Margin.Top, placedFloats);
        SetFloatShape(floatBox, laidOut, width);
        auto &geometry = _layoutState->EnsureGeometryForBox(floatBox);
        auto floatingContext = FloatingContext(parent, *_layoutState, placedFloats);
        auto topLeft = floatingContext.PositionForFloat(floatBox, geometry, {contentLeft, width});
        geometry.SetTopLeft(topLeft);
        auto relativeOffset = RelativePositionOffset(floatBox, width, containingBlockHeight);
        if (auto *columns = PaginatingColumns(parent); columns && !columns->Flow.IsRestarting())
        {
          columns->Flow.TakeFloat(PlaceFloatInColumns(*columns, floatBox, parent, width,
                                                      containingBlockHeight, floatingContext,
                                                      {contentLeft, width}, placedFloats, laidOut));
          columns->Placements.Blocks[&floatBox].RelativeOffset = relativeOffset;
          topLeft = BoxGeometry::BorderBoxTopLeft(geometry);
        }
        placedFloats.Add(floatingContext.MakeFloatItem(floatBox, geometry));
        const auto &rect = laidOut.Fragment.BorderBoxRect;
        auto position = topLeft;
        position.Move(relativeOffset);
        laidOut.Fragment.BorderBoxRect = LayoutRect(position, rect.Size());
        fragment.Children.push_back(krys::move(laidOut.Fragment));
      }

      /// @brief Lays out @p floatBox, a float in @p container's content, in the column flow of @p columns,
      /// as @p laidOut: from where its geometry has it, or where @p floatingContext has it go within
      /// @p constraints once the flow has moved it to another column. The percentages in it are of
      /// @p containingBlockWidth and @p containingBlockHeight. Its geometry is left with what it takes of its
      /// first column, for what goes beside it, and @p placedFloats, the floats before it, are given what it
      /// takes of the others. Returns how far it reaches in the flow.
      KRYS_NODISCARD ColumnFlow::FloatExtent
        PlaceFloatInColumns(BlockLayoutColumns &columns, const ElementBox &floatBox,
                            const ElementBox &container, LayoutUnit containingBlockWidth,
                            Maybe<LayoutUnit> containingBlockHeight, const FloatingContext &floatingContext,
                            const HorizontalConstraints &constraints, PlacedFloats &placedFloats,
                            LaidOutBlockBox &laidOut) noexcept
      {
        auto &columnFlow = columns.Flow;
        auto columnFlowTop = FlowTopOf(container);
        auto &geometry = _layoutState->EnsureGeometryForBox(floatBox);
        auto marginAbove = std::max(geometry.MarginBefore(), 0_lu);
        auto marginBelow = geometry.MarginAfter();
        auto topLeft = BoxGeometry::BorderBoxTopLeft(geometry);
        auto unusedFloats = CreateBlockLayoutFloats(BlockFormattingContextRootOf(floatBox));
        auto undo = [&, lineClamp = _lineClamp, textBoxTrim = _textBoxTrim]
        {
          _lineClamp = lineClamp;
          _textBoxTrim = textBoxTrim;
        };
        auto layOut = [&](LayoutUnit top)
        {
          return LayoutBlockBox(floatBox, containingBlockWidth, containingBlockHeight, 0_lu, top,
                                *unusedFloats);
        };
        // It may have been placed already, on a line that it didn't stay on.
        (void)placedFloats.Remove(floatBox);
        columns.ParallelBoxes.push_back(&floatBox);
        for (;;)
        {
          undo();
          auto isAtColumnStart = marginAbove > 0 && columnFlow.StartsColumn(columnFlowTop + topLeft.Y());
          if (isAtColumnStart)
          {
            // Its top margin would fill the column before, and stays with it.
            topLeft.Move(0_lu, marginAbove);
          }
          auto start = columnFlow.BeginFloat(columnFlowTop + topLeft.Y() - marginAbove);
          auto floatStart = columnFlow.CurrentPosition();
          laidOut = LayoutInColumns(columnFlow, floatBox, containingBlockWidth, columnFlowTop, topLeft.Y(),
                                    BreakAppeal::Allowed, layOut, undo, marginAbove);
          // What overflows its column has nothing beside it in the next, and its bottom margin ends there.
          const auto &rect = laidOut.Fragment.BorderBoxRect;
          auto bottom = columnFlow.Continue(columnFlowTop + rect.MaxY());
          auto floatTop = columnFlowTop + rect.Y() - marginAbove;
          if (auto columnEnd = columnFlow.EndOfColumnAt(floatTop);
              !columnFlow.IsRestarting() && bottom <= columnEnd && bottom + marginBelow > columnEnd
              && !columnFlow.IsAtColumnTop(floatTop))
          {
            // It goes to the next column if only its bottom margin has no room, as in Chrome.
            columnFlow.GoBackTo(floatStart);
            topLeft.SetY(columnFlow.TryPlace(floatTop, bottom + marginBelow - floatTop, BreakAppeal::Allowed)
                         + marginAbove - columnFlowTop);
            (void)columnFlow.EndFloat(krys::move(start));
            geometry.SetTopLeft(topLeft);
            topLeft = floatingContext.PositionForFloat(floatBox, geometry, constraints);
            geometry.SetTopLeft(topLeft);
            continue;
          }
          auto marginBottom = columnFlow.EndOfMargin(bottom, bottom + marginBelow);
          auto extent = columnFlow.EndFloat(krys::move(start));

          geometry.SetTopLeft({topLeft.X(), rect.Y()});
          auto isInPlace = rect.Y() == topLeft.Y();
          if (!isInPlace || isAtColumnStart)
          {
            // The floats beside it there may be others.
            topLeft = floatingContext.PositionForFloat(floatBox, geometry, constraints);
            isInPlace = rect.Y() == topLeft.Y();
            geometry.SetTopLeft(topLeft);
          }
          if (isInPlace)
          {
            columns.ParallelBoxes.pop_back();
            auto &shifts = columns.Placements.Blocks[&floatBox].Shifts;
            shifts.clear();
            // What's cut from it at the end of its column.
            auto cutAt = [&](LayoutUnit end)
            {
              auto overflow = columnFlowTop + rect.MaxY() - end;
              geometry.SetContentBoxHeight(std::max(geometry.ContentBoxHeight() - overflow, 0_lu));
            };
            auto columnEnd = columnFlow.EndOfColumnAt(columnFlowTop + rect.Y());
            if (floatBox.Shape() || marginBottom <= columnEnd)
            {
              // FIXME: A float with a shape isn't placed again in its later columns, nor given a shape for
              // each piece by `box-decoration-break: clone`.
              cutAt(bottom);
              geometry.SetVerticalMargin({geometry.MarginBefore(), marginBottom - bottom});
              return extent;
            }
            // In the columns it goes on to, it goes beside the floats there.
            // @see https://drafts.csswg.org/css-break-3/#varying-size-boxes
            auto piece = geometry;
            piece.SetVerticalMargin({});
            piece.SetVerticalBorder({});
            piece.SetVerticalPadding({});
            for (auto top = columnFlow.StartOfColumnAfter(columnFlowTop + rect.Y()); top < marginBottom;)
            {
              auto pieceEnd = std::min(columnFlow.EndOfColumnAt(top), marginBottom);
              piece.SetContentBoxHeight(pieceEnd - top);
              piece.SetTopLeft({topLeft.X(), top - columnFlowTop});
              piece.SetTopLeft(floatingContext.PositionForFloat(floatBox, piece, constraints));
              shifts.push_back(BoxGeometry::BorderBoxTopLeft(piece).X()
                               - BoxGeometry::BorderBoxTopLeft(geometry).X());
              placedFloats.Add(floatingContext.MakeFloatItem(floatBox, piece));
              top = columnFlow.StartOfColumnAfter(top);
            }
            cutAt(columnEnd);
            geometry.SetVerticalMargin({geometry.MarginBefore(), 0_lu});
            return extent;
          }
        }
      }

      /// @brief Lays out @p box, a float or an atomic inline-level box the inline formatting context met, for
      /// it to place, giving an inline-block's baseline to the line it's on. Its border box is
      /// @p borderBoxWidth wide if that's given (a ruby annotation stretched over its base).
      void LayoutBoxInInlineContent(const ElementBox &box, Maybe<LayoutUnit> borderBoxWidth = null) noexcept
      {
        // A list marker's geometry is set with the inline boxes'.
        if (box.IsListMarkerBox())
        {
          return;
        }
        auto width = _layoutState->GeometryForBox(FormattingContext::ContainingBlock(box)).ContentBoxWidth();
        // It establishes its own block formatting context, or is replaced, so these floats are never placed
        // in.
        auto unusedFloats = CreateBlockLayoutFloats(BlockFormattingContextRootOf(box));
        auto insetContentWidth = Maybe<LayoutUnit> {};
        if (borderBoxWidth)
        {
          insetContentWidth = std::max(
            0_lu, *borderBoxWidth - ResolveBlockLayoutBoxEdges(box, width).HorizontalBorderAndPadding());
        }
        auto laidOut = LayoutBlockBox(box, width, ContainingBlockHeight(box), 0_lu, 0_lu, *unusedFloats, null,
                                      insetContentWidth);
        SetFloatShape(box, laidOut, width);
        if (ListBoxOf(_tree.GeneratingElement(box)))
        {
          // A list box's is a little above its bottom margin edge, as the render tree gives it, or at it with
          // layout containment, which leaves it none.
          auto aboveBottom = box.IsLayoutContainmentBox() ? 0_lu : 7_lu;
          auto marginBoxHeight =
            laidOut.Margin.Top + laidOut.Fragment.BorderBoxRect.Height() + laidOut.Margin.Bottom;
          const_cast<ElementBox &>(box).SetBaselineForIntegration(
            LayoutUnit(std::round(marginBoxHeight.ToFloat())) - aboveBottom);
          _inlineContentLayouts.insert_or_assign(&box, krys::move(laidOut));
          return;
        }
        if (SliderOf(_tree.GeneratingElement(box)))
        {
          // A slider stands on the line, its bottom margin below it, unless its writing mode isn't the line's
          // or layout containment leaves it no baseline.
          if (!box.IsLayoutContainmentBox()
              && box.Style().GetWritingMode().ComputedWritingMode()
                   == box.Parent().Style().GetWritingMode().ComputedWritingMode())
          {
            const_cast<ElementBox &>(box).SetBaselineForIntegration(
              laidOut.Margin.Top + laidOut.Fragment.BorderBoxRect.Height());
          }
          _inlineContentLayouts.insert_or_assign(&box, krys::move(laidOut));
          return;
        }
        const auto *control = TextControlOf(_tree.GeneratingElement(box));
        // An inline-block's baseline is its last line box's, unless it has none or it's a scroll container
        // (a file input or fieldset doesn't count, as in Chrome), when it's the bottom margin edge (which the
        // line takes when the box gives none).
        // @see https://www.w3.org/TR/CSS2/visudet.html#propdef-vertical-align
        // An inline table's is its first row's, an inline flex container's its first line's, and an inline
        // grid container's its first row's.
        auto baseline = box.IsInlineTableBox() || box.Style().Display() == css::computed::Display::InlineFlex
                            || box.Style().Display() == css::computed::Display::InlineGrid
                            || box.Style().Display() == css::computed::Display::InlineGridLanes
                            || box.IsMathBox()
                          ? laidOut.FirstBaseline
                        : (control && IsSingleLineTextControl(*control)) || box.IsImplicitFlexBox()
                            || FileInputOf(_tree.GeneratingElement(box)) || box.IsFieldset()
                            || (!control && !box.IsScrollContainer())
                          ? laidOut.Baseline
                          : null;
        if (!box.IsFloatingPositioned() && baseline)
        {
          // The line takes it from its over edge, which is the box's bottom in inverted lines.
          const_cast<ElementBox &>(box).SetBaselineForIntegration(
            BlockLayoutParentWritingMode(box).IsLineInverted()
              ? laidOut.Margin.Bottom + laidOut.Fragment.BorderBoxRect.Height() - *baseline
              : laidOut.Margin.Top + *baseline);
        }
        else if (!box.IsFloatingPositioned() && IsThemedCheckable(box))
        {
          // A checkbox or radio button the theme draws stands on the line, its bottom margin below it.
          const_cast<ElementBox &>(box).SetBaselineForIntegration(
            laidOut.Margin.Top + LayoutUnit(laidOut.Fragment.BorderBoxRect.Height().ToInt()));
        }
        else if (!box.IsFloatingPositioned() && box.IsImplicitFlexBox()
                 && !MenuListOf(_tree.GeneratingElement(box)))
        {
          // A button with no baseline has its content's bottom edge as one, rounded to a whole pixel, as the
          // render tree gives it.
          auto edges = ResolveBlockLayoutBoxEdges(box, width);
          auto contentBottom =
            laidOut.Fragment.BorderBoxRect.Height() - edges.Border.Bottom - edges.Padding.Bottom;
          const_cast<ElementBox &>(box).SetBaselineForIntegration(
            laidOut.Margin.Top + LayoutUnit(std::round(contentBottom.ToFloat())));
        }
        else if (!box.IsFloatingPositioned()
                 && (control || MenuListOf(_tree.GeneratingElement(box))
                     || (box.IsReplacedBox() && box.Style().Display() == css::computed::Display::Inline)))
        {
          // An inline replaced box's or a `textarea`'s baseline is its bottom margin edge, rounded to a whole
          // pixel, as the render tree gives it.
          auto marginBoxHeight =
            laidOut.Margin.Top + laidOut.Fragment.BorderBoxRect.Height() + laidOut.Margin.Bottom;
          const_cast<ElementBox &>(box).SetBaselineForIntegration(
            LayoutUnit(std::round(marginBoxHeight.ToFloat())));
        }
        else if (!box.IsFloatingPositioned() && !box.IsReplacedBox() && !box.IsInlineTableBox()
                 && box.Style().Display() == css::computed::Display::InlineBlock
                 && box.Style().GetWritingMode().ComputedWritingMode()
                      != BlockLayoutParentWritingMode(box).ComputedWritingMode()
                 && (HasInlineContent(box) ? !laidOut.Fragment.Lines.empty() : box.FirstChild() != nullptr))
        {
          // An inline-block with content in a writing mode other than its line's sits on its bottom margin
          // edge, rounded to a whole pixel, as the render tree gives it.
          auto marginBoxHeight =
            laidOut.Margin.Top + laidOut.Fragment.BorderBoxRect.Height() + laidOut.Margin.Bottom;
          const_cast<ElementBox &>(box).SetBaselineForIntegration(
            LayoutUnit(std::round(marginBoxHeight.ToFloat())));
        }
        _inlineContentLayouts.insert_or_assign(&box, krys::move(laidOut));
      }

      /// @brief Gives the inline formatting context the margins, borders and padding of the inline boxes in
      /// @p container, and of the floats among them, and the geometry of its list marker. An outside marker
      /// is placed from its list item's edge once @p container is being laid out, in place.
      void SetInlineBoxGeometries(const ElementBox &container, LayoutUnit containingBlockWidth,
                                  bool isInPlace = false) noexcept
      {
        for (auto *child = container.FirstChild(); child; child = child->NextSibling())
        {
          auto *inlineBox = DynamicDowncast<ElementBox>(*child);
          if (!inlineBox)
          {
            continue;
          }
          if (inlineBox->IsListMarkerBox())
          {
            SetListMarkerGeometry(*inlineBox, isInPlace);
            continue;
          }
          auto setEdges = [&](BoxGeometry &geometry, const css::ComputedStyle &style)
          {
            auto edges =
              ResolveBlockLayoutBoxEdges(style, containingBlockWidth, BlockLayoutFlowWritingMode(*inlineBox));
            edges.Border = BlockLayoutEdgesOnFlowSides(*inlineBox, edges.Border);
            edges.Padding = BlockLayoutEdgesOnFlowSides(*inlineBox, edges.Padding);
            SetBlockLayoutGeometryEdges(geometry, edges);
            SetInlineContentEdgeOrder(geometry, *inlineBox);
          };
          setEdges(_layoutState->EnsureGeometryForBox(*inlineBox), inlineBox->Style());
          if (inlineBox->IsInlineBox())
          {
            auto onFirstLine = UniquePtr<BoxGeometry> {};
            if (&inlineBox->FirstLineStyle() != &inlineBox->Style())
            {
              onFirstLine = CreateUnique<BoxGeometry>();
              setEdges(*onFirstLine, inlineBox->FirstLineStyle());
            }
            _layoutState->SetFirstLineGeometryForBox(*inlineBox, krys::move(onFirstLine));
            SetInlineBoxGeometries(*inlineBox, containingBlockWidth, isInPlace);
          }
        }
      }

      /// @brief Gives the inline formatting context a list marker's geometry, as the render tree's markers
      /// size themselves: a bullet is a square a third of the ascent across with a margin, and text is as
      /// wide as it measures; both are as high as the font. An outside marker's margins pull it out of the
      /// line to its start, by its width and a gap, from the list item's content edge when @p fromListItem.
      /// @see https://drafts.csswg.org/css-lists-3/#list-style-position-property
      void SetListMarkerGeometry(const ElementBox &marker, bool fromListItem) noexcept
      {
        const auto &style = marker.Style();
        const auto &metrics = style.MetricsOfPrimaryFont();
        auto roundedAscent = metrics.RoundedAscent();
        auto text = _tree.MarkerText(marker);
        auto isBullet = IsBulletMarker(style);
        auto width = isBullet ? LayoutUnit((roundedAscent * 2 / 3 + 1) / 2 + 2)
                              : LayoutUnit(style.GetFontCascade().Width(TextRun {.Text = text}));

        // The gap between an outside marker and the line is 7px, and for a bullet, a third of the ascent
        // more on each side.
        constexpr auto markerGap = 7;
        auto offset = roundedAscent * 2 / 3;
        auto marginStart = 0_lu;
        auto marginEnd = 0_lu;
        auto height = LayoutUnit(metrics.RoundedHeight());
        auto isImage = marker.IsListMarkerImage();
        if (isImage)
        {
          // An image is as large as it is, 7px from the line.
          auto naturalSize = ReplacedNaturalSize(marker, marker.Style().GetWritingMode());
          width = naturalSize.Width();
          height = naturalSize.Height();
          marginStart = marker.IsListMarkerOutside() ? -width - markerGap : 0_lu;
          marginEnd = LayoutUnit(markerGap);
        }
        else if (!marker.IsListMarkerOutside())
        {
          if (isBullet)
          {
            marginStart = LayoutUnit(-1);
            marginEnd = LayoutUnit(roundedAscent) - width + 1;
          }
        }
        else if (isBullet)
        {
          marginStart = LayoutUnit(-offset - markerGap - 1);
          marginEnd = LayoutUnit(offset + markerGap + 1) - width;
        }
        else if (!text.empty())
        {
          auto isString = style.ListStyleType().IsString();
          marginStart = -width - (isString ? 0_lu : LayoutUnit(offset / 2));
          marginEnd = isString ? 0_lu : LayoutUnit(offset / 2);
        }
        if (marker.IsListMarkerOutside() && fromListItem)
        {
          // Its margins are from the list item's content edge, not its line's.
          auto fromLine = 0_lu;
          const auto *listItem = &marker.Parent();
          for (;; listItem = &listItem->Parent())
          {
            const auto &geometry = _layoutState->GeometryForBox(*listItem);
            fromLine -= geometry.BorderStart() + geometry.PaddingStart();
            if (listItem->Style().Display() == css::computed::Display::ListItem
                || Is<InitialContainingBlock>(*listItem))
            {
              break;
            }
            fromLine -= geometry.MarginStart();
          }
          marginStart += fromLine;
          marginEnd -= fromLine;
          // On a nested list's first line, a marker of an item further up goes as if on a line of its own,
          // from that item's content edge: the line's inline formatting context moves it, keeping it clear of
          // the floats beside the line.
          const auto *ownListItem = _tree.GeneratingElement(marker);
          if (ownListItem && _tree.GeneratingElement(*listItem) != ownListItem)
          {
            auto nestedOffset = -_layoutState->GeometryForBox(*listItem).MarginStart();
            for (const auto *ancestor = &listItem->Parent(); !Is<InitialContainingBlock>(*ancestor);
                 ancestor = &ancestor->Parent())
            {
              const auto &geometry = _layoutState->GeometryForBox(*ancestor);
              nestedOffset -= geometry.BorderStart() + geometry.PaddingStart();
              if (_tree.GeneratingElement(*ancestor) == ownListItem)
              {
                break;
              }
              nestedOffset -= geometry.MarginStart();
            }
            _nestedListMarkerOffsets.insert_or_assign(&marker, nestedOffset);
          }
        }

        auto &geometry = _layoutState->EnsureGeometryForBox(marker);
        geometry.SetBorder({});
        geometry.SetPadding({});
        geometry.SetHorizontalMargin({marginStart, marginEnd});
        geometry.SetVerticalMargin({});
        geometry.SetContentBoxWidth(width);
        geometry.SetContentBoxHeight(height);

        // An image's baseline is its bottom.
        auto &mutableMarker = const_cast<ElementBox &>(marker);
        if (isImage)
        {
          mutableMarker.SetListMarkerLayoutBounds({height.ToFloat(), 0.f});
          return;
        }
        // Its baseline is its font's, centred in its line height.
        auto fontHeight = std::round(LayoutUnit(metrics.Ascent).ToFloat())
                          + std::round(LayoutUnit(metrics.Descent).ToFloat());
        auto lineHeight = LayoutUnit::FromFloatCeil(style.ComputedLineHeight()).ToFloat();
        mutableMarker.SetBaselineForIntegration(
          LayoutUnit(std::floor(LayoutUnit(roundedAscent + (lineHeight - fontHeight) / 2).ToFloat())));
        mutableMarker.SetListMarkerLayoutBounds(ListMarkerLayoutBounds(style, text));
      }

      /// @brief How far @p line's content reaches for scrolling, as the render tree has it: its content, and
      /// past its end by the end padding of a container that clips its overflow (or an editing host's caret).
      KRYS_NODISCARD LayoutRect LineScrollableOverflow(const ElementBox &container,
                                                       const auto &line) const noexcept
      {
        auto rect = LayoutRect(line.ContentOverflow());
        const auto &style = container.Style();
        auto leftToRight = style.GetWritingMode().IsBidiLTR();
        auto horizontal = style.GetWritingMode().IsHorizontal();
        auto logicalWidth = horizontal ? rect.Width() : rect.Height();
        // Hanging right-to-left content is left out of the overflow on purpose.
        if (!leftToRight && line.ContentLogicalWidth() > logicalWidth.ToFloat())
        {
          return rect;
        }
        auto clips = container.ClipsOverflow();
        const auto &geometry = _layoutState->GeometryForBox(container);
        auto endPadding = !clips ? 0_lu : leftToRight ? geometry.PaddingEnd() : geometry.PaddingStart();
        auto *element = _tree.GeneratingElement(container);
        if (!endPadding && clips && element && element->IsRootEditableElement() && leftToRight)
        {
          endPadding = LayoutUnit(CaretWidth());
        }
        auto overflow = LayoutUnit(line.ContentLogicalWidth()) + endPadding - logicalWidth;
        if (overflow > 0)
        {
          if (horizontal)
          {
            rect.SetX(leftToRight ? rect.X() : rect.X() - overflow);
            rect.SetWidth(rect.Width() + overflow);
          }
          else
          {
            rect.SetY(leftToRight ? rect.Y() : rect.Y() - overflow);
            rect.SetHeight(rect.Height() + overflow);
          }
        }
        return rect;
      }

      /// @brief Lays out @p container's inline content in lines @p width wide (and @p height high, if that's
      /// definite) from @p contentTopLeft, with the inline formatting context, around the floats in
      /// @p placedFloats, adding its lines, the floats in it and its absolutely positioned boxes' static
      /// positions to @p fragment.
      /// @brief What a block container's content changes of the `text-box-trim` it's under, to be undone
      /// after.
      struct BlockLayoutTextBoxTrimScope
      {
        Maybe<BlockLayoutTextBoxTrim> Previous;
        bool Restores {false};
      };

      /// @brief Whether @p box, a block container, is an in-flow block among others, so that its formatted
      /// lines are those of the boxes around it, whether or not it establishes a formatting context.
      /// @see https://drafts.csswg.org/css-pseudo-4/#first-text-line
      KRYS_NODISCARD static bool IsLaidOutAsBlock(const Box &box) noexcept
      {
        const auto &parent = box.Parent();
        return box.IsBlockContainer() && box.IsBlockLevelBox() && box.IsInFlow() && parent.IsBlockContainer()
               && !parent.IsFlexBox() && !parent.IsGridFormattingContext();
      }

      /// @brief Whether @p box is an in-flow block whose lines aren't formatted lines of what it's in, so
      /// that there are none past it either: a flex container, a grid or a table.
      KRYS_NODISCARD static bool EndsFormattedLines(const Box &box) noexcept
      {
        return box.IsBlockLevelBox() && box.IsInFlow() && !box.IsListMarkerBox() && !IsLaidOutAsBlock(box)
               && box.Parent().IsBlockContainer() && !box.Parent().IsFlexBox()
               && !box.Parent().IsGridFormattingContext();
      }

      /// @brief Whether what comes first in @p box, a multi-column container, spans its columns.
      KRYS_NODISCARD bool StartsWithSpanner(const ElementBox &box) const noexcept
      {
        const auto *first = box.FirstChild() ? DynamicDowncast<ElementBox>(*box.FirstChild()) : nullptr;
        return IsBlockLayoutMulticol(box) && first && SpannedMulticol(*first) == &box;
      }

      /// @brief Whether a block container's first or last formatted line can be past @p fragment's, as the
      /// render tree has it: one that isn't laid out as a block, or an anonymous block with nothing on its
      /// first line.
      KRYS_NODISCARD static bool IsPassedForFormattedLines(const BoxFragment &fragment) noexcept
      {
        const auto &box = *fragment.GeneratingBox;
        if (box.EstablishesBlockFormattingContext() && !IsLaidOutAsBlock(box))
        {
          return true;
        }
        return box.IsAnonymous()
               && (fragment.Lines.empty()
                   || (!HasLeafItem(fragment.Lines.front()) && !fragment.Lines.front().HeldBlock));
      }

      /// @brief Whether @p line holds a leaf box: text, an atomic inline-level box or a line break, rather
      /// than only inline boxes' ends.
      KRYS_NODISCARD static bool HasLeafItem(const LineFragment &line) noexcept
      {
        return std::ranges::any_of(line.Items,
                                   [](const InlineFragment &item)
                                   {
                                     const auto &box = *item.GeneratingBox;
                                     return Is<InlineTextBox>(box) || box.IsAtomicInlineBox()
                                            || box.IsLineBreakBox();
                                   });
      }

      /// @brief Whether @p fragment, a block container's, has a line with content, or a block on one.
      KRYS_NODISCARD static bool HasContentfulLine(const BoxFragment &fragment) noexcept
      {
        return std::ranges::any_of(fragment.Lines, [](const LineFragment &line)
                                   { return HasLeafItem(line) || line.HeldBlock; });
      }

      /// @brief Whether a block container's formatted lines are looked for in @p fragment, a child of it: a
      /// block container in its block formatting context, but not a first letter, nor a block inside an
      /// inline box (which its lines hold).
      KRYS_NODISCARD bool HoldsFormattedLines(const BoxFragment &fragment) const noexcept
      {
        const auto &box = *fragment.GeneratingBox;
        return box.IsBlockContainer() && !box.IsListMarkerBox()
               && (!box.EstablishesBlockFormattingContext() || IsLaidOutAsBlock(box)
                   || fragment.IsColumnSpanner)
               && !box.Parent().IsInlineBox()
               && box.Style().GetPseudoElementType() != css::PseudoElementType::FirstLetter;
      }

      /// @brief The block container under @p fragment whose inline content holds its last formatted line, as
      /// the render tree finds it: a block on that line's, if the line holds one.
      KRYS_NODISCARD const BoxFragment *LastFormattedLineRoot(const BoxFragment &fragment) const noexcept
      {
        if (HasContentfulLine(fragment))
        {
          for (auto line = fragment.Lines.rbegin(); line != fragment.Lines.rend(); ++line)
          {
            if (!line->HeldBlock)
            {
              if (!HasLeafItem(*line))
              {
                continue;
              }
              break;
            }
            for (auto child = fragment.Children.rbegin(); child != fragment.Children.rend(); ++child)
            {
              const auto &childBox = *child->GeneratingBox;
              if (childBox.IsBlockLevelBox() && childBox.IsInFlow() && childBox.IsBlockContainer())
              {
                if (const auto *root = LastFormattedLineRoot(*child))
                {
                  return root;
                }
                if (std::ranges::any_of(child->Lines, HasLeafItem))
                {
                  return &*child;
                }
                break;
              }
            }
            break;
          }
        }
        for (auto child = fragment.Children.rbegin(); child != fragment.Children.rend(); ++child)
        {
          if (!HoldsFormattedLines(*child))
          {
            if (EndsFormattedLines(*child->GeneratingBox))
            {
              return nullptr;
            }
            continue;
          }
          if (child->BorderBoxRect.Height() > child->ContentBoxRect.MaxY())
          {
            return nullptr;
          }
          if (HasContentfulLine(*child))
          {
            const auto *root = LastFormattedLineRoot(*child);
            return root ? root : &*child;
          }
          if (const auto *root = LastFormattedLineRoot(*child))
          {
            return root;
          }
          if (!IsPassedForFormattedLines(*child))
          {
            return nullptr;
          }
        }
        return nullptr;
      }

      /// @brief Puts the content of @p box, a block container whose block-start border and padding are
      /// @p borderAndPaddingBefore, under its `text-box-trim`, as the render tree does: its own trims its
      /// first formatted line (or keeps the one it's in trimming it) and its last, that of its own inline
      /// content or the one found for it; with none, one that isn't laid out as a block trims nothing in it,
      /// and border or padding before its content stops its first line being trimmed.
      KRYS_NODISCARD BlockLayoutTextBoxTrimScope EnterTextBoxTrim(const ElementBox &box,
                                                                  LayoutUnit borderAndPaddingBefore) noexcept
      {
        auto trim = box.Style().TextBoxTrim();
        // What's in a multi-column container's columns, or spans them, is trimmed with what's around it.
        auto isMulticol = IsBlockLayoutMulticol(box);

        auto startsWithSpanner = StartsWithSpanner(box);
        if (trim == css::computed::TextBoxTrim::None)
        {
          if (isMulticol && _textBoxTrim)
          {
            auto scope = BlockLayoutTextBoxTrimScope {_textBoxTrim, true};
            _textBoxTrim =
              BlockLayoutTextBoxTrim {_textBoxTrim->TrimsFirstFormattedLine && !startsWithSpanner,
                                      _textBoxTrim->LastFormattedLineRoot};
            return scope;
          }
          if (box.EstablishesBlockFormattingContext() && !IsLaidOutAsBlock(box) && !SpannedMulticol(box))
          {
            return {std::exchange(_textBoxTrim, null), true};
          }
          if (_textBoxTrim && _textBoxTrim->TrimsFirstFormattedLine && borderAndPaddingBefore)
          {
            _textBoxTrim->TrimsFirstFormattedLine = false;
          }
          return {};
        }
        auto scope = BlockLayoutTextBoxTrimScope {_textBoxTrim, true};
        auto trimsFirst = trim == css::computed::TextBoxTrim::TrimStart
                          || trim == css::computed::TextBoxTrim::TrimBoth
                          || (_textBoxTrim && _textBoxTrim->TrimsFirstFormattedLine);
        const Box *lastRoot = nullptr;
        if (trim == css::computed::TextBoxTrim::TrimEnd || trim == css::computed::TextBoxTrim::TrimBoth)
        {
          if (auto it = _textBoxTrimEndRoots.find(&box); it != _textBoxTrimEndRoots.end())
          {
            lastRoot = it->second;
          }
          else if (HasInlineContent(box))
          {
            lastRoot = &box;
          }
          else if (isMulticol && !EndsWithAnySpanner(box))
          {
            // Balancing goes by how high its flow is with that trimmed.
            lastRoot = LastInlineRoot(box);
          }
        }
        if (!lastRoot && _textBoxTrim)
        {
          lastRoot = _textBoxTrim->LastFormattedLineRoot;
        }
        auto entered = BlockLayoutTextBoxTrim {trimsFirst && !startsWithSpanner, lastRoot};
        if (isMulticol)
        {
          if (trim != css::computed::TextBoxTrim::TrimEnd && !startsWithSpanner)
          {
            entered.StartsOfColumns = &box;
          }
          if (trim != css::computed::TextBoxTrim::TrimStart)
          {
            entered.EndsOfColumns = &box;
          }
        }
        else if (_textBoxTrim)
        {
          // What a box in the columns trims itself isn't trimmed in each of them.
          entered.StartsOfColumns =
            trim == css::computed::TextBoxTrim::TrimEnd ? _textBoxTrim->StartsOfColumns : nullptr;
          entered.EndsOfColumns =
            trim == css::computed::TextBoxTrim::TrimStart ? _textBoxTrim->EndsOfColumns : nullptr;
        }
        _textBoxTrim = entered;
        return scope;
      }

      /// @brief Whether the last of @p box's content is @p spanner, which spans the columns it's in.
      KRYS_NODISCARD static bool EndsWithSpanner(const ElementBox &box, const Box &spanner) noexcept
      {
        const auto *last = box.LastChild();
        while (last && !last->IsInFlow())
        {
          last = last->PreviousSibling();
        }
        if (last == &spanner)
        {
          return true;
        }
        const auto *element = last ? DynamicDowncast<ElementBox>(*last) : nullptr;
        return element && !element->EstablishesBlockFormattingContext() && EndsWithSpanner(*element, spanner);
      }

      /// @brief Whether @p box has a border or padding below its content, which keeps that from being trimmed
      /// with what's around the box.
      KRYS_NODISCARD bool HasSpaceBelowContent(const ElementBox &box) const noexcept
      {
        // It may not have been laid out yet. Any width will do for telling whether there's some.
        auto edges = ResolveBlockLayoutBoxEdges(box, 100_lu);
        return edges.Border.Bottom + edges.Padding.Bottom > 0;
      }

      /// @brief The block container with the last inline content in @p box, itself or a block at its end.
      KRYS_NODISCARD const ElementBox *LastInlineRoot(const ElementBox &box) const noexcept
      {
        if (HasInlineContent(box))
        {
          return &box;
        }
        const auto *last = box.LastChild();
        while (last && !last->IsInFlow())
        {
          last = last->PreviousSibling();
        }
        const auto *element = last ? DynamicDowncast<ElementBox>(*last) : nullptr;
        return element && element->IsBlockContainer()
                   && (!element->EstablishesBlockFormattingContext() || IsLaidOutAsBlock(*element))
                   && !HasSpaceBelowContent(*element)
                 ? LastInlineRoot(*element)
                 : nullptr;
      }

      /// @brief How a multi-column container @p box has @p spanner trimmed, which is its first content if
      /// @p isFirst: with what's around that, or by its own `text-box-trim`.
      KRYS_NODISCARD Maybe<BlockLayoutTextBoxTrim>
        SpannerTextBoxTrim(const ElementBox &box, const ElementBox &spanner, bool isFirst) const noexcept
      {
        auto trim = box.Style().TextBoxTrim();
        auto result = BlockLayoutTextBoxTrim {};
        if (_textBoxTrim)
        {
          result.TrimsFirstFormattedLine = _textBoxTrim->TrimsFirstFormattedLine && isFirst;
          result.LastFormattedLineRoot = _textBoxTrim->LastFormattedLineRoot;
        }
        if (isFirst
            && (trim == css::computed::TextBoxTrim::TrimStart
                || trim == css::computed::TextBoxTrim::TrimBoth))
        {
          result.TrimsFirstFormattedLine = true;
        }

        if ((trim == css::computed::TextBoxTrim::TrimEnd || trim == css::computed::TextBoxTrim::TrimBoth)
            && EndsWithSpanner(box, spanner))
        {
          result.LastFormattedLineRoot = LastInlineRoot(spanner);
        }
        if (!result.TrimsFirstFormattedLine && !result.LastFormattedLineRoot)
        {
          return null;
        }
        return result;
      }

      /// @brief Puts back the `text-box-trim` from before @p scope, once a block container's content, in
      /// @p fragment, is laid out: its first formatted line, if it had it, isn't to be trimmed again.
      void LeaveTextBoxTrim(const BlockLayoutTextBoxTrimScope &scope, const BoxFragment &fragment) noexcept
      {
        if (scope.Restores)
        {
          _textBoxTrim = scope.Previous;
        }
        // A spanner that starts it is yet to be laid out.
        if (_textBoxTrim && _textBoxTrim->TrimsFirstFormattedLine && !IsPassedForFormattedLines(fragment)
            && !StartsWithSpanner(Downcast<ElementBox>(*fragment.GeneratingBox)))
        {
          _textBoxTrim->TrimsFirstFormattedLine = false;
        }
      }

      /// @brief What a block container's content changes of the `line-clamp` it's under, to be undone after.
      struct BlockLayoutLineClampScope
      {
        Maybe<BlockLayoutState::LineClamp> Previous;
        bool StartsLineClamp {false};
        bool SkipsLineCounting {false};
      };

      /// @brief Whether @p box, a block container, establishes an independent formatting context whose lines
      /// a `line-clamp` around it skips over, as the render tree has them: a float, a block scroll container,
      /// a box with layout or paint containment, a size query container, or a grid item that isn't a subgrid.
      /// (An absolutely positioned box is laid out once its containing block is, outside the clamp.)
      /// @see https://drafts.csswg.org/css-overflow-4/#line-clamp
      // FIXME: A block with `block-step-size` too, once block layout steps blocks.
      KRYS_NODISCARD bool SkipsLineClamp(const ElementBox &box) const noexcept
      {
        const auto &style = box.Style();
        auto display = style.Display();
        auto isBlockScrollContainer = css::computed::IsBlockType(display)
                                      && css::computed::GeneratesBlockContainer(display)
                                      && style.OverflowX() != css::computed::Overflow::Visible
                                      && style.OverflowX() != css::computed::Overflow::Clip;
        const auto *element = _tree.GeneratingElement(box);
        return box.IsFloatingPositioned() || isBlockScrollContainer
               || css::used::Contain(style).Contains(css::computed::ContainValue::Layout)
               || style.ContainerType() != css::computed::ContainerType::Normal
               || (element && css::used::ShouldApplyPaintContainment(style, *element))
               || (box.IsGridItem() && !style.GridTemplateColumns().Subgrid
                   && !style.GridTemplateRows().Subgrid);
      }

      /// @brief Puts the content of @p box, a block container, under its `line-clamp`, as the render tree
      /// does: a new one if it has `max-lines`, else the one it's in, unless it's skipped over (and its lines
      /// don't count); its own `continue: discard` discards what's after it too.
      KRYS_NODISCARD BlockLayoutLineClampScope EnterLineClamp(const ElementBox &box) noexcept
      {
        auto scope = BlockLayoutLineClampScope {_lineClamp};
        const auto &style = box.Style();
        auto discards = style.OverflowContinue() == css::computed::OverflowContinue::Discard;
        if (auto maxLines = style.MaxLines().TryValue())
        {
          _lineClamp = BlockLayoutState::LineClamp {static_cast<size_t>(maxLines->Value), discards};
          scope.StartsLineClamp = true;
        }
        else if (_lineClamp && SkipsLineClamp(box))
        {
          _lineClamp = null;
          scope.SkipsLineCounting = true;
        }
        else if (_lineClamp)
        {
          _lineClamp->ShouldDiscardOverflow |= discards;
        }
        return scope;
      }

      /// @brief Takes the lines a block container laid out off the `line-clamp` it was under before
      /// @p scope: those of its inline content (@p lineCount) and of the blocks in it in the same block
      /// formatting context (which the render tree loses), none if it was skipped over, and only its own if
      /// it had a clamp of its own.
      void LeaveLineClamp(const BlockLayoutLineClampScope &scope, size_t lineCount) noexcept
      {
        auto inner = std::exchange(_lineClamp, scope.Previous);
        if (!_lineClamp || scope.SkipsLineCounting)
        {
          return;
        }
        auto remaining = scope.StartsLineClamp || !inner ? _lineClamp->MaximumLines : inner->MaximumLines;
        _lineClamp->MaximumLines = remaining - std::min(remaining, lineCount);
      }

      KRYS_NODISCARD InlineContentLayout LayoutInlineContent(const ElementBox &container, LayoutUnit width,
                                                             Maybe<LayoutUnit> height,
                                                             LayoutPoint contentTopLeft,
                                                             PlacedFloats &placedFloats, BlockFlow &flow,
                                                             BoxFragment &fragment) noexcept
      {
        SetInlineBoxGeometries(container, width, true);
        auto floatsBefore = placedFloats.GetList().size();
        auto previousInlineContentTopLeft = std::exchange(_inlineContentTopLeft, contentTopLeft);
        auto *previousFlow = std::exchange(_inlineContentFlow, &flow);
        // Its first and last formatted lines are trimmed at their start and end (the other way round in
        // inverted lines), if `text-box-trim` asks for them.
        auto trimSides = BlockLayoutState::TextBoxTrim {};
        if (_textBoxTrim)
        {
          auto inverted = container.GetWritingMode().IsLineInverted();
          if (_textBoxTrim->TrimsFirstFormattedLine)
          {
            trimSides.Add(inverted ? BlockLayoutState::TextBoxTrimSide::End
                                   : BlockLayoutState::TextBoxTrimSide::Start);
          }
          if (_textBoxTrim->LastFormattedLineRoot == &container)
          {
            trimSides.Add(inverted ? BlockLayoutState::TextBoxTrimSide::Start
                                   : BlockLayoutState::TextBoxTrimSide::End);
          }
        }
        // Where lines run up (`sideways-lr`), the inline formatting context flips its rects in the root's
        // border box, which it takes as tall as the content box is from its top and bottom alike, so they're
        // flipped back here.
        auto rootBorderBoxSize = LayoutSize {width, 0_lu};
        auto flipped = false;
        if (auto writingMode = container.Style().GetWritingMode();
            writingMode.IsVertical() && !writingMode.IsLogicalLeftLineLeft())
        {
          rootBorderBoxSize = LayoutSize {0_lu, contentTopLeft.X() * 2 + width};
          flipped = true;
        }
        auto constraints = ConstraintsForInlineContent {
          ConstraintsForInFlowContent {HorizontalConstraints {contentTopLeft.X(), width}, contentTopLeft.Y()},
          contentTopLeft.X(), rootBorderBoxSize};
        auto nestedListMarkerOffsets = std::exchange(_nestedListMarkerOffsets, {});
        // In a column flow, each line goes where that puts it once it's laid out.
        auto *columns = PaginatingColumns(container);
        auto *columnFlow = columns ? &columns->Flow : nullptr;
        auto columnFlowTop = columns ? FlowTopOf(container) : 0_lu;
        auto columnLines = Maybe<BlockLayoutColumnLines> {};
        // How far a `<br>` ending the last line goes past it to clear floats.
        auto clearanceBelow = 0_lu;
        auto *previousColumnLines = std::exchange(_inlineContentColumnLines, nullptr);
        auto layOutLines = [&]
        {
          auto marginState = BlockLayoutState::MarginState {};
          marginState.CanCollapseMarginBeforeWithChildren = flow.TopAdjoins;
          auto parentBlockLayoutState = BlockLayoutState {placedFloats, marginState, _lineClamp, trimSides,
                                                          container.Style().TextBoxEdge()};
          if (columnFlow)
          {
            _inlineContentColumnLines =
              &columnLines.emplace(*columnFlow, placedFloats, columnFlowTop, container.Style());
            parentBlockLayoutState.SetLinePlacement([&](const BlockLayoutState::LineExtent &line)
                                                    { return columnLines->Place(line); });
            if (_textBoxTrim)
            {
              // A multi-column container's own trims the lines of each column before its first spanner at
              // their start, and of any at their end, as in Chrome.
              auto starts =
                _textBoxTrim->StartsOfColumns == columns->Container && !columnFlow->CurrentSetIndex();
              auto ends = _textBoxTrim->EndsOfColumns == columns->Container;
              columnLines->TrimColumns(starts, ends);
              if (starts || ends)
              {
                parentBlockLayoutState.SetLineTrim(
                  [&, inverted = container.GetWritingMode().IsLineInverted()](LayoutUnit top)
                  {
                    auto sides = BlockLayoutState::TextBoxTrim {};
                    if (columnLines->TrimsStartAt(top))
                    {
                      sides.Add(inverted ? BlockLayoutState::TextBoxTrimSide::End
                                         : BlockLayoutState::TextBoxTrimSide::Start);
                    }
                    if (columnLines->TrimsEndAt(top))
                    {
                      sides.Add(inverted ? BlockLayoutState::TextBoxTrimSide::Start
                                         : BlockLayoutState::TextBoxTrimSide::End);
                    }
                    return sides;
                  });
              }
            }
            parentBlockLayoutState.SetFloatPlacement(
              [&](const Box &box, const FloatingContext &floatingContext,
                  const HorizontalConstraints &floatConstraints)
              {
                // An initial letter stays with its line.
                if (columnFlow->IsRestarting()
                    || (box.Style().GetPseudoElementType() == css::PseudoElementType::FirstLetter
                        && box.Style().InitialLetter().Drop()))
                {
                  return;
                }
                const auto &floatBox = Downcast<ElementBox>(box);
                // Its own layout may add to those of the inline content, which moves them.
                auto laidOut = LaidOutBlockBox {};
                auto extent =
                  PlaceFloatInColumns(*columns, floatBox, container, width, ContainingBlockHeight(floatBox),
                                      floatingContext, floatConstraints, placedFloats, laidOut);
                _inlineContentLayouts.insert_or_assign(&floatBox, krys::move(laidOut));
                columnLines->AddFloat(floatBox, extent);
              });
          }
          auto inlineFormattingContext =
            InlineFormattingContext {container, *_layoutState, parentBlockLayoutState};
          inlineFormattingContext.GetLayoutState().SetNestedListMarkerOffsets(nestedListMarkerOffsets);
          auto content = inlineFormattingContext.Layout(constraints);
          clearanceBelow = LayoutUnit(inlineFormattingContext.GetLayoutState().ClearGapAfterLastLine());
          return content;
        };
        auto flowBefore = flow;
        auto lineClampBefore = _lineClamp;
        auto columnFlowPosition = columnFlow ? columnFlow->CurrentPosition() : ColumnFlow::Position {};
        auto result = layOutLines();
        if (columnFlow)
        {
          columnLines->End();
          while (columnFlow->RestartsAfter(columnFlowPosition))
          {
            // The flow breaks before one of them.
            columnFlow->GoBackTo(columnFlowPosition);
            RemoveFloatsAfter(placedFloats, floatsBefore);
            flow = flowBefore;
            _lineClamp = lineClampBefore;
            result = layOutLines();
            columnLines->End();
          }
        }
        const auto &displayContent = result.DisplayContent;

        // The inline formatting context's rects are visual but for the block direction: in vertical writing
        // modes, transposed from the logical coordinates block layout works in.
        auto vertical = container.Style().GetWritingMode().IsVertical();
        auto unflipped = [&](auto rect)
        {
          if (flipped)
          {
            rect.SetX(decltype(rect.X())(rootBorderBoxSize.Height()) - rect.MaxX());
          }
          return rect;
        };
        auto logicalRect = [&](const auto &visual)
        {
          auto rect = LayoutRect(visual);
          return vertical ? unflipped(rect.TransposedRect()) : rect;
        };

        auto laidOut = InlineContentLayout {};
        // The first and last baselines of each line with content.
        List<std::pair<Maybe<LayoutUnit>, Maybe<LayoutUnit>>> lineBaselines;
        List<ColumnPlacements::Line> linePlacements;
        auto placedLineCount = size_t {0};
        for (const auto &line : displayContent.LineList)
        {
          LineFragment lineFragment;
          lineFragment.LineBoxRect = logicalRect(line.LineBoxRect());
          lineFragment.IsFirst = fragment.Lines.empty();
          if (columnFlow)
          {
            // The column flow had those with content come to it in order.
            auto &placement = linePlacements.emplace_back();
            if (line.HasContentfulInFlowBox() && !line.HasBlockLevelBox())
            {
              placement.Column = columnLines->Columns()[placedLineCount++];
            }
          }
          lineFragment.ContentTop = LayoutUnit(line.EnclosingContentLogicalTop());
          lineFragment.ContentBottom = LayoutUnit(line.EnclosingContentLogicalBottom());
          lineFragment.ScrollableOverflow = logicalRect(LineScrollableOverflow(container, line));
          if (auto ellipsis = line.GetEllipsis())
          {
            lineFragment.EllipsisRect = logicalRect(ellipsis->VisualRect);
            lineFragment.EllipsisText = utf8_string(ellipsis->Text.View());
          }
          fragment.Lines.push_back(krys::move(lineFragment));
          auto &baselines = lineBaselines.emplace_back();
          if (line.HasContentfulInFlowBox())
          {
            // It's from the line's over edge, which is its far one in inverted lines, and rounded towards
            // that.
            auto snapped = [&](float baseline)
            {
              return LayoutUnit(InlineFormattingUtils::SnapToInt(
                baseline, container, InlineFormattingUtils::SnapDirection::Floor));
            };
            baselines.first = baselines.second =
              container.GetWritingMode().IsLineInverted()
                ? LayoutUnit(line.LineBoxLeft() + line.LineBoxWidth()) - snapped(line.Baseline())
                : snapped((vertical ? line.LineBoxLeft() : line.LineBoxTop()) + line.Baseline());
          }
        }
        laidOut.LineCount = displayContent.LineList.size();
        auto firstLine = fragment.Lines.size() - displayContent.LineList.size();
        // Relatively positioned inline boxes move with what's in them.
        HashMap<const Box *, LayoutSize> relativeOffsets;
        HashMap<const Box *, LayoutSize> firstLineRelativeOffsets;
        auto relativeOffset = [&](const Box &box, bool isOnFirstLine = false)
        {
          auto offset = LayoutSize {};
          auto &offsets = isOnFirstLine ? firstLineRelativeOffsets : relativeOffsets;
          for (const auto *ancestor = &box; ancestor != &container; ancestor = &ancestor->Parent())
          {
            auto it = offsets.find(ancestor);
            if (it == offsets.end())
            {
              it =
                offsets
                  .insert_or_assign(ancestor, RelativePositionOffset(*ancestor, width, height, isOnFirstLine))
                  .first;
            }
            offset += it->second;
          }
          return offset;
        };
        // Each box's first and last display boxes, which the inline formatting context leaves unmarked on
        // lines with bidi content, as the render tree's integration marks them.
        HashMap<const Box *, std::pair<size_t, size_t>> firstAndLastDisplayBoxes;
        for (size_t index = 0; index < displayContent.BoxList.size(); ++index)
        {
          const auto &displayBox = displayContent.BoxList[index];
          if (displayBox.IsRootInlineBox())
          {
            continue;
          }
          auto [entry, isNew] = firstAndLastDisplayBoxes.try_emplace(&BoxInTree(displayBox.LayoutBox()),
                                                                     std::pair {index, index});
          entry->second.second = index;
        }
        // The text fragments of the line that are shaped as one, from line-left, with where each starts.
        List<std::pair<size_t, float>> shapedItems;
        for (size_t index = 0; index < displayContent.BoxList.size(); ++index)
        {
          const auto &displayBox = displayContent.BoxList[index];
          auto &lineFragment = fragment.Lines[firstLine + displayBox.LineIndex()];
          if (displayBox.IsRootInlineBox())
          {
            lineFragment.RootInlineBoxRect = logicalRect(displayBox.VisualRectIgnoringBlockDirection());
            continue;
          }
          // A block inside an inline box has a fragment of its own, which its line doesn't hold.
          if (displayBox.LayoutBox().IsBlockLevelBox() && displayBox.LayoutBox().IsInFlow())
          {
            lineFragment.HeldBlock = ShareCheckedPtr<const Box>(&displayBox.LayoutBox());
            if (columnFlow)
            {
              linePlacements[displayBox.LineIndex()].HeldBlock = &displayBox.LayoutBox();
            }
            // Its baselines are the line's, if it has any.
            auto &baselines = lineBaselines[displayBox.LineIndex()];
            baselines = {};
            if (auto block = _inlineContentLayouts.find(&displayBox.LayoutBox());
                block != _inlineContentLayouts.end())
            {
              auto fromContainer = [&](Maybe<LayoutUnit> baseline) -> Maybe<LayoutUnit>
              {
                if (!baseline)
                {
                  return null;
                }
                auto top = block->second.Fragment.BorderBoxRect.Y();
                return LayoutUnit(InlineFormattingUtils::SnapToInt(
                  (top + *baseline).ToFloat(), container, InlineFormattingUtils::SnapDirection::Floor));
              };
              baselines = {fromContainer(block->second.FirstBaseline), fromContainer(block->second.Baseline)};
              if (columnFlow)
              {
                PlaceBaselinesInColumns(Downcast<ElementBox>(displayBox.LayoutBox()),
                                        {baselines.first, baselines.second, baselines.second}, columnFlowTop);
              }
            }
            continue;
          }
          InlineFragment item;
          item.IsOnFirstLine = displayBox.IsFirstFormattedLine();
          item.GeneratingBox = ShareCheckedPtr<const Box>(&BoxInTree(displayBox.LayoutBox()));
          auto visualRect = displayBox.VisualRectIgnoringBlockDirection();
          if (vertical)
          {
            visualRect = unflipped(visualRect.TransposedRect());
          }
          item.Rect = LayoutRect(visualRect);
          auto itemOffset = relativeOffset(displayBox.LayoutBox(), item.IsOnFirstLine);
          item.Rect.Move(itemOffset);
          item.TextLeft = visualRect.X() + itemOffset.Width().ToFloat();
          item.TextTop = visualRect.Y() + itemOffset.Height().ToFloat();
          item.LineLeft = item.TextLeft;
          item.LineRight = item.TextLeft + visualRect.Width();
          const auto &[firstDisplayBox, lastDisplayBox] =
            firstAndLastDisplayBoxes.at(&BoxInTree(displayBox.LayoutBox()));
          item.IsFirstForBox = index == firstDisplayBox;
          item.IsLastForBox = index == lastDisplayBox;
          item.IsFullyTruncated = displayBox.IsFullyTruncated();
          if (displayBox.IsText())
          {
            auto inkOverflow = displayBox.InkOverflow();
            item.InkOverflow =
              EnclosingLayoutRect(vertical ? unflipped(inkOverflow.TransposedRect()) : inkOverflow);
            item.InkOverflow.Move(itemOffset);
            const auto &line = displayContent.LineList[displayBox.LineIndex()];
            const auto &text = displayBox.GetText();
            auto expansion = displayBox.GetExpansion();
            const auto &textBox = Downcast<InlineTextBox>(displayBox.LayoutBox());
            item.TextStart = textBox.OffsetInTree(text.Start());
            item.TextEnd = textBox.OffsetInTree(text.End());
            item.RenderedText = utf8_string(text.RenderedContent());
            item.LeadingWordSpacing =
              displayBox.IsWordSeparator() ? displayBox.Style().GetFontCascade().WordSpacing() : 0.f;
            item.VisibleTextLength = text.PartiallyVisibleContentLength();
            item.VisibleTextIsAtEnd =
              container.Style().GetWritingMode().IsBidiLTR() == (displayBox.BidiLevel() % 2 == 1);
            item.TextLogicalLeft =
              visualRect.X()
              - ((vertical ? line.LineBoxTop() : line.LineBoxLeft()) + line.ContentLogicalLeft());
            item.Expansion = expansion.HorizontalExpansion;
            item.ExpansionBehavior = expansion.Behavior;
            item.Direction = displayBox.BidiLevel() % 2 ? text::TextDirection::RTL : text::TextDirection::LTR;
          }
          else if (const auto &box = displayBox.LayoutBox(); box.IsListMarkerBox())
          {
            // A list marker's fragment goes where the line put it.
            const auto &geometry = _layoutState->GeometryForBox(box);
            BoxFragment markerFragment;
            markerFragment.GeneratingBox = ShareCheckedPtr<const Box>(&box);
            markerFragment.BorderBoxRect = LayoutRect(item.Rect.Location(), geometry.ContentBoxSize());
            markerFragment.ContentBoxRect = LayoutRect(LayoutPoint {}, geometry.ContentBoxSize());
            markerFragment.MarkerText = utf8_string(_tree.MarkerText(box));
            markerFragment.GeneratedImage = _tree.GeneratedImage(box);
            fragment.Children.push_back(krys::move(markerFragment));
          }
          else if (displayBox.IsAtomicInlineBox())
          {
            // An atomic inline-level box's own fragment goes where the line put it, with its content.
            if (auto it = _inlineContentLayouts.find(&displayBox.LayoutBox());
                it != _inlineContentLayouts.end())
            {
              auto atomicFragment = krys::move(it->second.Fragment);
              _inlineContentLayouts.erase(it);
              atomicFragment.BorderBoxRect =
                LayoutRect(item.Rect.Location(), atomicFragment.BorderBoxRect.Size());
              fragment.Children.push_back(krys::move(atomicFragment));
            }
          }
          auto &items = fragment.Lines[firstLine + displayBox.LineIndex()].Items;
          items.push_back(krys::move(item));
          if (displayBox.IsText())
          {
            // Text shaped as one runs from right to left, so its end comes first.
            const auto &text = displayBox.GetText();
            if (text.IsAtShapingBoundaryEnd())
            {
              shapedItems.clear();
            }
            if (text.IsAtShapingBoundaryEnd() || !shapedItems.empty())
            {
              shapedItems.emplace_back(items.size() - 1, visualRect.X());
            }
            if (text.IsAtShapingBoundaryStart() && !shapedItems.empty())
            {
              StringBuilder shapedText;
              for (const auto &[itemIndex, left] : shapedItems | std::views::reverse)
              {
                items[itemIndex].Shaped = ShapedText {
                  {}, static_cast<uint32>(shapedText.Length()), shapedItems.front().second - left};
                shapedText.Append(items[itemIndex].RenderedText);
              }
              for (const auto &[itemIndex, left] : shapedItems)
              {
                items[itemIndex].Shaped->Text = shapedText.ToString();
              }
              shapedItems.clear();
            }
          }
        }

        // The blocks moved the flow as they were laid out; the lines after them do if any has content, rather
        // than only collapsed white space.
        for (auto index = displayContent.LineList.size(); index-- > 0;)
        {
          const auto &lineFragment = fragment.Lines[firstLine + index];
          if (lineFragment.HeldBlock)
          {
            break;
          }
          if (displayContent.LineList[index].HasContentfulInFlowBox())
          {
            auto bottom = lineFragment.LineBoxRect.MaxY();
            if (columnFlow)
            {
              auto end = columnFlow->Continue(columnFlowTop + bottom);
              bottom = columnFlow->Fill(end, end + clearanceBelow, true) - columnFlowTop;
            }
            else
            {
              bottom += clearanceBelow;
            }
            flow.MoveTo(bottom - contentTopLeft.Y());
            break;
          }
        }

        for (size_t index = 0; index < lineBaselines.size(); ++index)
        {
          const auto &[firstBaseline, lastBaseline] = lineBaselines[index];
          laidOut.FirstBaseline = laidOut.FirstBaseline ? laidOut.FirstBaseline : firstBaseline;
          laidOut.Baseline = lastBaseline ? lastBaseline : laidOut.Baseline;
          if (columnFlow && columns->ParallelBoxes.empty() && linePlacements[index].Column && firstBaseline
              && lastBaseline)
          {
            linePlacements[index].ContentBaselines = {
              columnFlowTop + *firstBaseline, columnFlowTop + *lastBaseline, columnFlowTop + *lastBaseline};
          }
        }
        if (columnFlow)
        {
          krys_debug_assert(columnFlow->IsRestarting() || placedLineCount == columnLines->Columns().size());
          columns->Placements.Lines.insert_or_assign(&container, krys::move(linePlacements));
        }

        // The floats the lines placed, where they put them in the container.
        const auto &floats = placedFloats.GetList();
        for (auto index = floatsBefore; index < floats.size(); ++index)
        {
          const auto *floatBox = floats[index].LayoutBox();
          auto it = floatBox ? _inlineContentLayouts.find(floatBox) : _inlineContentLayouts.end();
          if (it == _inlineContentLayouts.end())
          {
            continue;
          }
          auto floatFragment = krys::move(it->second.Fragment);
          _inlineContentLayouts.erase(it);
          const auto &rect = floatFragment.BorderBoxRect;
          auto position = BoxGeometry::BorderBoxTopLeft(_layoutState->GeometryForBox(*floatBox));
          auto offset = relativeOffset(*floatBox);
          position.Move(offset);
          if (columns && columns->Placements.Blocks.contains(floatBox))
          {
            columns->Placements.Blocks[floatBox].RelativeOffset = offset;
          }
          floatFragment.BorderBoxRect = LayoutRect(position, rect.Size());
          fragment.Children.push_back(krys::move(floatFragment));
        }

        // The blocks inside inline boxes, where their lines put them.
        AddBlocksInInlineContent(container, fragment, relativeOffset);
        _inlineContentTopLeft = previousInlineContentTopLeft;
        _inlineContentFlow = previousFlow;
        _inlineContentColumnLines = previousColumnLines;

        // The absolutely positioned boxes in the lines, at the static positions the lines gave them, and
        // placed now if a positioned inline box on them contains them.
        AddOutOfFlowPlaceholders(container, fragment, relativeOffset, contentTopLeft.X() + width,
                                 container.Style().GetWritingMode().IsBidiLTR()
                                   ? null
                                   : Maybe<LayoutUnit>(contentTopLeft.X() * 2 + width));
        PlaceOutOfFlowBoxesInInlineBoxes(container, fragment);
        return laidOut;
      }

      /// @brief Places the absolutely positioned boxes that the inline boxes in @p container's inline content
      /// contain, in @p fragment, which holds its lines.
      void PlaceOutOfFlowBoxesInInlineBoxes(const ElementBox &container, BoxFragment &fragment) noexcept
      {
        for (auto *child = container.FirstChild(); child; child = child->NextSibling())
        {
          auto *inlineBox = DynamicDowncast<ElementBox>(*child);
          if (!inlineBox || !inlineBox->IsInlineBox())
          {
            continue;
          }
          if (inlineBox->IsContainingBlockForOutOfFlowPosition())
          {
            if (auto paddingBox = InlineBoxContainingBlockRect(*inlineBox, fragment))
            {
              PlaceOutOfFlowBoxes(*inlineBox, fragment, *paddingBox);
            }
          }
          PlaceOutOfFlowBoxesInInlineBoxes(*inlineBox, fragment);
        }
      }

      /// @brief The containing block @p inlineBox forms on @p fragment's lines, relative to its border box:
      /// from the start padding edge of its first fragment to the end padding edge of its last, across the
      /// padding boxes' extent over its lines; or nothing if it has no fragments.
      /// @see https://www.w3.org/TR/CSS2/visudet.html#containing-block-details
      KRYS_NODISCARD Maybe<LayoutRect> InlineBoxContainingBlockRect(const ElementBox &inlineBox,
                                                                    const BoxFragment &fragment) noexcept
      {
        auto first = Maybe<LayoutRect> {};
        auto last = LayoutRect {};
        auto top = LayoutUnit {};
        auto bottom = LayoutUnit {};
        for (const auto &line : fragment.Lines)
        {
          for (const auto &item : line.Items)
          {
            if (item.GeneratingBox.get() != &inlineBox)
            {
              continue;
            }
            auto border =
              ResolveBlockLayoutBoxEdges(item.Style(), 0_lu, BlockLayoutFlowWritingMode(inlineBox)).Border;
            last = LayoutRect(item.Rect.X() + border.Left, item.Rect.Y() + border.Top,
                              item.Rect.Width() - border.Left - border.Right,
                              item.Rect.Height() - border.Top - border.Bottom);
            top = first ? std::min(top, last.Y()) : last.Y();
            bottom = first ? std::max(bottom, last.MaxY()) : last.MaxY();
            first = first ? *first : last;
          }
        }
        if (!first)
        {
          return {};
        }
        auto isLeftToRight = inlineBox.Style().GetWritingMode().IsBidiLTR();
        auto left = (isLeftToRight ? *first : last).X();
        auto right = (isLeftToRight ? last : *first).MaxX();
        return LayoutRect(left, top, std::max(0_lu, right - left), std::max(0_lu, bottom - top));
      }

      /// @brief Lays out @p block, a block-level box inside an inline box, on a line of its own whose top
      /// left is @p lineTopLeft, as a block in the flow of the block container whose inline content it's in.
      /// @p inlineLayoutState keeps the margins between the blocks and the lines.
      /// @see https://www.w3.org/TR/CSS2/visuren.html#anonymous-block-level
      void LayoutBlockInInlineContent(const ElementBox &block, LayoutPoint lineTopLeft,
                                      InlineLayoutState &inlineLayoutState) noexcept
      {
        const auto *container = &block.Parent();
        while (container->IsInlineBox())
        {
          container = &container->Parent();
        }
        auto width = _layoutState->GeometryForBox(*container).ContentBoxWidth();
        auto contentTopLeft = _inlineContentTopLeft;
        auto &flow = *_inlineContentFlow;
        auto &blockLayoutState = inlineLayoutState.ParentBlockLayoutState();
        auto &marginState = blockLayoutState.GetMarginState();
        auto *columns = PaginatingColumns(*container);
        // The lines since the last block may have taken up the margins below it.
        if (!marginState.AtBeforeSideOfBlock)
        {
          auto bottom = lineTopLeft.Y();
          if (columns)
          {
            auto columnFlowTop = FlowTopOf(*container);
            bottom = columns->Flow.Continue(columnFlowTop + bottom) - columnFlowTop;
          }
          flow.MoveTo(bottom - contentTopLeft.Y(), {marginState.PositiveMargin, -marginState.NegativeMargin});
        }
        auto *columnLines = columns ? _inlineContentColumnLines : nullptr;
        if (columnLines && columnLines->End())
        {
          flow.HasContentBefore = true;
          flow.BreakAfter = ColumnBreak::Auto;
        }

        auto rect = LayoutRect(contentTopLeft, LayoutSize {width, 0_lu});
        if (columns && block.Style().ColumnSpan() == css::computed::ColumnSpan::All
            && SpannedMulticol(block) == columns->Container)
        {
          PassColumnSpanner(block, *container, contentTopLeft.Y(), blockLayoutState.GetPlacedFloats(),
                            *columns, flow);
          // The line holds an empty block in its place; the spanner's laid out with the column sets.
          auto &geometry = _layoutState->EnsureGeometryForBox(block);
          SetBlockLayoutGeometryEdges(geometry, {});
          geometry.SetContentBoxWidth(width);
          geometry.SetContentBoxHeight(0_lu);
        }
        else
        {
          auto percentageBasis = Maybe<LayoutUnit> {};
          if (auto it = _definiteContentHeights.find(container); it != _definiteContentHeights.end())
          {
            percentageBasis = it->second;
          }
          // Past the first line, the first formatted line is behind it.
          auto textBoxTrim = _textBoxTrim;
          if (_textBoxTrim && inlineLayoutState.LineCount())
          {
            _textBoxTrim->TrimsFirstFormattedLine = false;
          }
          auto laidOut = LayoutBlockInFlow(block, *container, width, percentageBasis, contentTopLeft,
                                           blockLayoutState.GetPlacedFloats(), flow);
          _textBoxTrim = textBoxTrim;
          rect = laidOut.Fragment.BorderBoxRect;
          _inlineContentLayouts.insert_or_assign(&block, krys::move(laidOut));
        }

        marginState.ResetMarginValues();
        if (marginState.AtBeforeSideOfBlock && !flow.IsAtTop)
        {
          marginState.ResetBeforeSideOfBlock();
        }
        marginState.PositiveMargin = flow.PendingMargins.Positive;
        marginState.NegativeMargin = -flow.PendingMargins.Negative;
        // The line reaches as far as the flow has got.
        auto marginBefore = contentTopLeft.Y() + flow.Height - rect.Height() - lineTopLeft.Y();
        auto &geometry = _layoutState->EnsureGeometryForBox(block);
        geometry.SetTopLeft({rect.X() - contentTopLeft.X(), marginBefore});
        geometry.SetVerticalMargin({marginBefore, 0_lu});
        if (columnLines)
        {
          columnLines->Begin(true);
        }
      }

      /// @brief Adds the fragments of the blocks inside @p container's inline boxes, which their lines laid
      /// out, to @p fragment, each moved by the relative positions of it and those boxes, @p relativeOffset.
      template <typename TOffset>
      void AddBlocksInInlineContent(const ElementBox &container, BoxFragment &fragment,
                                    TOffset &relativeOffset) noexcept
      {
        for (auto *child = container.FirstChild(); child; child = child->NextSibling())
        {
          auto *childBox = DynamicDowncast<ElementBox>(*child);
          if (childBox && childBox->IsInlineBox())
          {
            AddBlocksInInlineContent(*childBox, fragment, relativeOffset);
          }
          else if (childBox && childBox->IsBlockLevelBox() && childBox->IsInFlow())
          {
            if (auto it = _inlineContentLayouts.find(childBox); it != _inlineContentLayouts.end())
            {
              auto &blockFragment = fragment.Children.emplace_back(krys::move(it->second.Fragment));
              auto offset = relativeOffset(*childBox);
              blockFragment.BorderBoxRect.Move(offset);
              if (auto *columns = PaginatingColumns(container))
              {
                columns->Placements.Blocks[childBox].RelativeOffset = offset;
              }
              _inlineContentLayouts.erase(it);
            }
          }
        }
      }

      /// @brief Adds a fragment at the static position the inline formatting context gave each absolutely
      /// positioned box in @p container's inline content to @p fragment, for its containing block to place,
      /// moved by the relative positions of the inline boxes it's in, @p relativeOffset. One that would be
      /// block-level spans the lines to their end, @p contentRight, as it would in flow. Where the lines run
      /// from right to left, one that would be inline is as far from their right as its position says it is
      /// from their left, the sum of which is @p contentLeftAndRight.
      template <typename TOffset>
      void AddOutOfFlowPlaceholders(const ElementBox &container, BoxFragment &fragment,
                                    TOffset &relativeOffset, LayoutUnit contentRight,
                                    Maybe<LayoutUnit> contentLeftAndRight) noexcept
      {
        for (auto *child = container.FirstChild(); child; child = child->NextSibling())
        {
          auto *childBox = DynamicDowncast<ElementBox>(*child);
          if (!childBox || childBox->IsFloatingPositioned())
          {
            continue;
          }
          if (!childBox->IsOutOfFlowPositioned())
          {
            if (childBox->IsInlineBox())
            {
              AddOutOfFlowPlaceholders(*childBox, fragment, relativeOffset, contentRight,
                                       contentLeftAndRight);
            }
            continue;
          }
          BoxFragment placeholder;
          placeholder.GeneratingBox = ShareCheckedPtr<const Box>(childBox);
          auto staticPosition = BoxGeometry::BorderBoxTopLeft(_layoutState->GeometryForBox(*childBox));
          auto isInline = css::computed::IsInlineType(childBox->Style().OriginalDisplay());
          auto staticWidth = isInline ? 0_lu : std::max(0_lu, contentRight - staticPosition.X());
          if (isInline && contentLeftAndRight)
          {
            staticPosition.SetX(*contentLeftAndRight - staticPosition.X());
          }
          staticPosition.Move(relativeOffset(*childBox));
          placeholder.BorderBoxRect = LayoutRect(staticPosition, LayoutSize {staticWidth, 0_lu});
          fragment.Children.push_back(krys::move(placeholder));
        }
      }

      /// @brief Moves the absolutely positioned boxes under @p parent that @p cell contains, as it placed
      /// them before its row stretched it, back to their static positions, @p offset further down.
      void RestoreStaticPositionsInCell(const ElementBox &cell, BoxFragment &parent,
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

      /// @brief Places the absolutely positioned boxes whose containing block is @p containingBlock, whose
      /// fragment is @p fragment, in its padding box @p paddingBox (from its border box's top left),
      /// replacing the fragments at their static positions.
      void PlaceOutOfFlowBoxes(const ElementBox &containingBlock, BoxFragment &fragment,
                               const LayoutRect &paddingBox) noexcept
      {
        // Where that is in the column flow, if it's in one, for them to break there.
        const auto &fragmentBox = Downcast<ElementBox>(*fragment.GeneratingBox);
        auto *columns = PaginatingColumns(fragmentBox);
        auto flowTop = columns && !columns->Flow.IsRestarting()
                         ? Maybe<LayoutUnit>(FlowTopOf(fragmentBox) + paddingBox.Y())
                         : null;
        auto outerFlowTop = std::exchange(_outOfFlowContainingBlockFlowTop, flowTop);
        PlaceOutOfFlowBoxesUnder(containingBlock, fragment, fragment, paddingBox, {});
        _outOfFlowContainingBlockFlowTop = outerFlowTop;
      }

      /// @brief Has @p box, an absolutely positioned one that @p layOut lays out with its border box's top
      /// where it's given, break in the column flow that its containing block is in, if it's in one, with its
      /// top at @p top in that. Returns null if it doesn't break. It never moves down for its content's sake,
      /// as in Chrome.
      /// @see https://drafts.csswg.org/css-break-3/#parallel-flows
      template <typename TLayOut>
      KRYS_NODISCARD Maybe<BoxFragment> LayoutOutOfFlowBoxInColumns(const ElementBox &box, LayoutUnit width,
                                                                    LayoutUnit top,
                                                                    const TLayOut &layOut) noexcept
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

      /// @brief Places the absolutely positioned boxes that @p containingBlock contains under @p parent,
      /// which is down @p path from its fragment @p root, which the anchors they're positioned by are in,
      /// and has been moved down by @p relativeOffset by relative positioning.
      void PlaceOutOfFlowBoxesUnder(const ElementBox &containingBlock, const BoxFragment &root,
                                    BoxFragment &parent, const LayoutRect &paddingBox,
                                    const List<const BoxFragment *> &path,
                                    LayoutUnit relativeOffset = {}) noexcept
      {
        for (auto &child : parent.Children)
        {
          const auto &childBox = Downcast<ElementBox>(*child.GeneratingBox);
          if (childBox.IsOutOfFlowPositioned() && &childBox.OutOfFlowContainingBlock() == &containingBlock)
          {
            // Where a grid container is its containing block, its grid area is. As the container's child,
            // it's aligned there too.
            // @see https://drafts.csswg.org/css-grid-2/#abspos-items
            auto area = _gridOutOfFlowAreas.find(&childBox);
            auto alignedArea = area == _gridOutOfFlowAreas.end()
                                 ? paddingBox
                                 : GridOutOfFlowAreaRect(area->second, paddingBox);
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
              child =
                LayoutOutOfFlowBox(childBox, areaRect.Size(), LayoutPoint {}, null, stretchesHorizontally,
                                   stretchesVertically, alignment ? &*alignment : nullptr);
              _outOfFlowContainingBlockFlowTop = paddingBoxFlowTop;
              auto margin = ResolveBlockLayoutBoxEdges(childBox.Style(), areaRect.Width(),
                                                       containingBlock.Style().GetWritingMode())
                              .Margin;
              if (horizontalStatic && !stretchesHorizontally)
              {
                auto marginBoxWidth = child.BorderBoxRect.Width() + margin.Left + margin.Right;
                auto offset =
                  AlignedStaticPosition(GridOutOfFlowAlignment(containingBlock, childBox, true),
                                        marginBoxWidth, 0_lu, areaRect.Width(), 0_lu, areaRect.Width());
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
            auto childPath = path;
            childPath.push_back(&child);
            PlaceOutOfFlowBoxesUnder(containingBlock, root, child, paddingBox, childPath);
            continue;
          }
          auto childPath = path;
          childPath.push_back(&child);
          auto height = _definiteContentHeights.find(parent.GeneratingBox.get());
          auto offset =
            RelativePositionOffset(childBox, parent.ContentBoxRect.Width(),
                                   height == _definiteContentHeights.end() ? null : height->second);
          PlaceOutOfFlowBoxesUnder(containingBlock, root, child, paddingBox, childPath,
                                   relativeOffset + offset.Height());
        }
      }

      /// @brief The used `justify-self` (along @p inlineAxis) or `align-self` of an absolutely positioned
      /// child
      /// of @p container, its containing block: `normal` as `start`, as the render tree has it.
      KRYS_NODISCARD static css::used::SelfAlignment
        GridOutOfFlowAlignment(const ElementBox &container, const ElementBox &child, bool inlineAxis) noexcept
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

      /// @brief The grid area of an absolutely positioned child of a grid container, from the container's
      /// border
      /// box's top left: its lines' positions in its content box, or the edges of its padding box @p
      /// paddingBox where they're auto, columns from the right in a right-to-left grid.
      KRYS_NODISCARD static LayoutRect GridOutOfFlowAreaRect(const GridOutOfFlowArea &area,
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

      /// @brief Where a margin box @p size long starts along an axis on which its static position rectangle
      /// runs from @p start to @p end and its containing block from @p outerStart to @p outerEnd, aligned by
      /// @p alignment, or by its start if that's `normal` or `stretch`. What's safely aligned and has no room
      /// in the part of the containing block that its alignment leaves it starts where that does.
      /// @see https://drafts.csswg.org/css-position-3/#resolving-insets
      KRYS_NODISCARD static LayoutUnit AlignedStaticPosition(css::used::SelfAlignment alignment,
                                                             LayoutUnit size, LayoutUnit start,
                                                             LayoutUnit end, LayoutUnit outerStart,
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

      /// @brief The static position of an absolutely positioned child of @p container, whose fragment is
      /// @p containerFragment, with a margin box of @p marginBoxSize, in its border box: where it would go if
      /// it were the container's only item, placed along the main axis by `justify-content` and across it by
      /// its `align-self`, as the render tree places it.
      /// @see https://drafts.csswg.org/css-flexbox-1/#abspos-items
      KRYS_NODISCARD static LayoutPoint FlexStaticPosition(const ElementBox &container,
                                                           const BoxFragment &containerFragment,
                                                           const css::ComputedStyle &childStyle,
                                                           LayoutSize marginBoxSize,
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
          place.SetX(rightToLeft ? -marginBoxSize.Width()
                                     - keepSafe(-place.X() - marginBoxSize.Width(), marginBoxSize.Width(),
                                                -content.MaxX(), -content.X(), -containingBlock.MaxX(),
                                                -containingBlock.X())
                                 : keepSafe(place.X(), marginBoxSize.Width(), content.X(), content.MaxX(),
                                            containingBlock.X(), containingBlock.MaxX()));
        }
        if (isSafe(false))
        {
          place.SetY(keepSafe(place.Y(), marginBoxSize.Height(), content.Y(), content.MaxY(),
                              containingBlock.Y(), containingBlock.MaxY()));
        }
        return place;
      }

      /// @brief The same for a child of a grid container that isn't its containing block, whose padding box
      /// is
      /// @p containingBlock: where it would go if it were the only item in a grid area that's the container's
      /// content box, by its `justify-self` and `align-self`.
      /// @see https://drafts.csswg.org/css-grid-2/#static-position
      KRYS_NODISCARD static LayoutPoint GridStaticPosition(const ElementBox &container,
                                                           const BoxFragment &containerFragment,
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

      /// @brief How an absolutely positioned box goes in the area it's positioned in, besides by its insets.
      /// @see https://drafts.csswg.org/css-position-3/#abspos-layout
      struct OutOfFlowAlignment
      {
        /// @brief Whether its default anchor box places it along an axis, so that its auto insets and margins
        /// are 0 there.
        bool IsAnchoredAcross {false};
        bool IsAnchoredDown {false};

        /// @brief Whether an auto width or height is its content's, rather than filling what's between its
        /// insets. These are all physical axes.
        bool FitsWidth {false};
        bool FitsHeight {false};

        /// @brief Where a border box goes, from the area's top left, both in the writing mode of its parent.
        Func<LayoutRect(const LayoutRect &)> Align;
      };

      /// @brief @p rect, in the coordinates of what's in @p fragment, which are in its box's writing mode, in
      /// those of its parent's fragment.
      KRYS_NODISCARD static LayoutRect RectInParent(const BoxFragment &fragment,
                                                    const LayoutRect &rect) noexcept
      {
        const auto &box = *fragment.GeneratingBox;
        auto writingMode = box.Style().GetWritingMode();
        auto parentWritingMode = BlockLayoutParentWritingMode(box);
        auto size = fragment.BorderBoxRect.Size();
        auto ownSize =
          writingMode.IsVertical() == parentWritingMode.IsVertical() ? size : size.TransposedSize();
        auto inParent = BlockLayoutRectInFlow(rect, writingMode, parentWritingMode, ownSize);
        inParent.MoveBy(fragment.BorderBoxRect.Location());
        return inParent;
      }

      /// @brief The other way round.
      KRYS_NODISCARD static LayoutRect RectFromParent(const BoxFragment &fragment, LayoutRect rect) noexcept
      {
        const auto &box = *fragment.GeneratingBox;
        rect.MoveBy(-fragment.BorderBoxRect.Location());
        return BlockLayoutRectInFlow(rect, BlockLayoutParentWritingMode(box), box.Style().GetWritingMode(),
                                     fragment.BorderBoxRect.Size());
      }

      /// @brief The bounding rect of the border boxes of @p element in @p fragment, whose top left is at
      /// @p offset, if there are any.
      KRYS_NODISCARD Maybe<LayoutRect> BoundsOfElementIn(const BoxFragment &fragment, LayoutPoint offset,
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

      /// @brief Where the track of a `position-area` puts a box along one axis of @p range, its containing
      /// block, with its anchor at @p anchor.
      /// @see https://drafts.csswg.org/css-anchor-position-1/#resolving-spans
      KRYS_NODISCARD static LayoutRange PositionAreaRange(LayoutRange range, LayoutRange anchor,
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

      /// @brief How @p box, absolutely positioned in @p containingBlock, whose fragment is @p fragment, is
      /// aligned in @p area, that being its containing block's padding box @p paddingBox or its grid area,
      /// which its `position-area` changes. All of them are in the containing block's writing mode. Null if
      /// only its insets place it.
      /// @see https://drafts.csswg.org/css-anchor-position-1/#positioning
      KRYS_NODISCARD Maybe<OutOfFlowAlignment> OutOfFlowAlignmentOf(const ElementBox &containingBlock,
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
                   ? css::ToUsed<css::used::SelfAlignment>(style.JustifySelf(),
                                                           css::used::SelfPosition::Normal, context)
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
            auto margins = isAcross ? child.Margin.Left() + child.Margin.Right()
                                    : child.Margin.Top() + child.Margin.Bottom();
            auto outerSize = (isAcross ? child.BorderBoxRect.Width() : child.BorderBoxRect.Height())
                             + std::max(margins, 0_lu);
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
                     && position != css::used::SelfPosition::Stretch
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

      /// @brief Lays out an absolutely positioned box in a containing block of @p containingBlockSize, from
      /// its insets, or else its static position @p staticPosition there, or where its parent is right to
      /// left, the static position's line-right end @p staticRight. Its fragment comes back at its border
      /// box's position from the containing block's top left.
      /// @see https://www.w3.org/TR/CSS2/visudet.html#abs-non-replaced-width
      /// @see https://www.w3.org/TR/CSS2/visudet.html#abs-non-replaced-height
      KRYS_NODISCARD BoxFragment LayoutOutOfFlowBox(const ElementBox &box, LayoutSize containingBlockSize,
                                                    LayoutPoint staticPosition,
                                                    Maybe<LayoutUnit> staticRight = {},
                                                    bool stretchesHorizontally = false,
                                                    bool stretchesVertically = false,
                                                    const OutOfFlowAlignment *alignment = nullptr) noexcept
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
            fragment.BorderBoxRect = BlockLayoutRectInFlow(fragment.BorderBoxRect, writingMode,
                                                           parentWritingMode, ownContainingBlockSize);
            if (alignment)
            {
              fragment.BorderBoxRect = alignment->Align(fragment.BorderBoxRect);
            }
            return fragment;
          }
        }
        return LayoutOutOfFlowBoxInOwnWritingMode(box, containingBlockSize, staticPosition, staticRight, null,
                                                  stretchesHorizontally, stretchesVertically, alignment,
                                                  true);
      }

      /// @brief `LayoutOutOfFlowBox` in @p box's own writing mode, which its containing block's size
      /// @p containingBlockSize and its static position @p staticPosition are in. @p staticRight and
      /// @p staticBottom are where the right and bottom of its margin box go instead, if its static position
      /// is there. @p alignment, if there is one, places it here if it @p isAlignedHere.
      KRYS_NODISCARD BoxFragment LayoutOutOfFlowBoxInOwnWritingMode(
        const ElementBox &box, LayoutSize containingBlockSize, LayoutPoint staticPosition,
        Maybe<LayoutUnit> staticRight, Maybe<LayoutUnit> staticBottom, bool stretchesHorizontally,
        bool stretchesVertically, const OutOfFlowAlignment *alignment, bool isAlignedHere = false) noexcept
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
        auto edges = ResolveBlockLayoutBoxEdges(box, isAcrossContainingBlock ? containingBlockHeight
                                                                             : containingBlockWidth);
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
            return {placeBetweenInsets(LogicalBoxSide::LogicalLeft, LogicalBoxSide::LogicalRight, *left,
                                       *right, margin.Left, margin.Right, *width + horizontalBorderAndPadding,
                                       containingBlockWidth),
                    *width};
          }
          if (!left && !right)
          {
            return {staticPosition.X() + margin.Left,
                    width ? *width : shrinkToFit(rest - staticPosition.X())};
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
          auto laidOutTable =
            LayoutTableBox(box, containingBlockWidth, containingBlockHeight, 0_lu, 0_lu, null);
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
            box, containingBlockWidth, tableRect.Y(),
            [&](LayoutUnit tableTop)
            {
              return LayoutTableBox(box, containingBlockWidth, containingBlockHeight, 0_lu, tableTop, null);
            });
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
        if ((widthFromRatio
             || (aspectRatio && contentHeight && BlockLayoutIsContentSize(style.LogicalWidth())))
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
          return LayoutBlockBox(box, containingBlockWidth, containingBlockHeight, 0_lu, 0_lu, *unusedFloats,
                                null, horizontal.Width, usedHeight);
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
          auto relaidOut = LayoutOutOfFlowBoxInOwnWritingMode(
            box, containingBlockSize, staticPosition, staticRight, staticBottom, stretchesHorizontally,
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
            return LayoutBlockBox(box, containingBlockWidth, containingBlockHeight, 0_lu, flowTop,
                                  *unusedFloats, null, horizontal.Width,
                                  isLimitedByContent && !fillsHeight ? null : contentHeight);
          });
        if (broken)
        {
          broken->BorderBoxRect.SetX(horizontal.Left);
          return krys::move(*broken);
        }
        return krys::move(laidOut.Fragment);
      }

      /// @brief The top left of @p box's border box in the block formatting context @p placedFloats belongs
      /// to.
      KRYS_NODISCARD LayoutPoint
        OffsetInBlockFormattingContext(const ElementBox &box, const PlacedFloats &placedFloats) const noexcept
      {
        auto offset = LayoutPoint {};
        for (const auto *ancestor = &box; ancestor != &placedFloats.BlockFormattingContextRoot();
             ancestor = &ancestor->Parent())
        {
          offset.MoveBy(BoxGeometry::BorderBoxTopLeft(_layoutState->GeometryForBox(*ancestor)));
        }
        return offset;
      }

      static void RemoveFloatsAfter(PlacedFloats &placedFloats, size_t count) noexcept
      {
        List<const Box *> boxes;
        const auto &floats = placedFloats.GetList();
        for (auto index = count; index < floats.size(); ++index)
        {
          boxes.push_back(floats[index].LayoutBox());
        }
        for (const auto *box : boxes)
        {
          (void)placedFloats.Remove(*box);
        }
      }

      /// @brief Gives the atomic inline-level boxes and floats in @p container's inline content one of their
      /// intrinsic widths, @p width, for the inline formatting context to measure the content with.
      void SetAtomicInlineBoxIntrinsicWidths(const ElementBox &container,
                                             LayoutUnit IntrinsicWidths::*width) noexcept
      {
        for (auto *child = container.FirstChild(); child; child = child->NextSibling())
        {
          auto *childBox = DynamicDowncast<ElementBox>(*child);
          if (!childBox)
          {
            continue;
          }
          if (childBox->IsInlineBox())
          {
            SetAtomicInlineBoxIntrinsicWidths(*childBox, width);
            continue;
          }
          // A block inside an inline box takes a line of its own, as wide as it is too.
          if ((!childBox->IsAtomicInlineBox() && !childBox->IsFloatingPositioned()
               && !(childBox->IsBlockLevelBox() && childBox->IsInFlow()))
              || childBox->IsListMarkerBox())
          {
            continue;
          }
          auto &geometry = _layoutState->EnsureGeometryForBox(*childBox);
          auto childEdges = ResolveBlockLayoutBoxEdges(*childBox, 0_lu);
          auto childBorder = BlockLayoutEdgesOnFlowSides(*childBox, childEdges.Border);
          auto childPadding = BlockLayoutEdgesOnFlowSides(*childBox, childEdges.Padding);
          auto borderAndPadding =
            childBorder.Left + childBorder.Right + childPadding.Left + childPadding.Right;
          if (childBox->IsInlineTableBox())
          {
            // A table's borders and padding can be collapsed ones.
            auto grid = BuildTableGrid(_tree, *childBox);
            auto edges =
              UsedTableBoxEdges(*childBox, grid, 0_lu, ResolveTableCollapsedBorders(*childBox, grid));
            SetBlockLayoutGeometryEdges(geometry, edges);
            borderAndPadding = edges.HorizontalBorderAndPadding();
          }
          geometry.SetContentBoxWidth(
            std::max(0_lu, BorderBoxIntrinsicWidths(*childBox).*width - borderAndPadding));
          // The floats need some height, to keep each other out of their places.
          geometry.SetContentBoxHeight(childBox->IsFloatingPositioned() ? 1_lu : 0_lu);
        }
      }

      /// @brief The content width the intrinsic sizing keyword @p size gives @p box, with @p available of
      /// its containing block's width left for its content: `min-content` and `max-content` its content's,
      /// `fit-content` its maximum within what's available but at least its minimum, and `stretch` what's
      /// available; nothing for any other value.
      /// @see https://drafts.csswg.org/css-sizing-3/#sizing-values
      template <typename TSize>
      KRYS_NODISCARD Maybe<LayoutUnit> IntrinsicKeywordWidth(const ElementBox &box, const TSize &size,
                                                             LayoutUnit available) noexcept
      {
        if (size.IsFillAvailable())
        {
          return std::max(0_lu, available);
        }
        if (!size.IsMinContent() && !size.IsMaxContent() && !size.IsFitContent())
        {
          return null;
        }
        auto widths = PreferredContentWidths(box);
        if (size.IsMinContent())
        {
          return widths.Minimum;
        }
        if (size.IsMaxContent())
        {
          return widths.Maximum;
        }
        return std::max(widths.Minimum, std::min(widths.Maximum, available));
      }

      /// @brief @p widths, the intrinsic widths of @p box's content, within what @p minimum and @p maximum,
      /// its minimum and maximum widths, allow: @p contentWidthFromStyle gives what one is with percentages
      /// of a basis, if it's known, and keywords are its content's. With nothing to resolve against,
      /// percentages in its minimum width are of zero, and a maximum width with them, and `stretch`, don't
      /// limit them.
      /// @see https://drafts.csswg.org/css-sizing-3/#intrinsic-contribution
      /// @see https://drafts.csswg.org/css-sizing-3/#cyclic-percentage-contribution
      KRYS_NODISCARD IntrinsicWidths LimitIntrinsicWidths(const ElementBox &box,
                                                          const IntrinsicWidths &widths,
                                                          const css::computed::MinimumSize &minimum,
                                                          const css::computed::MaximumSize &maximum,
                                                          const auto &contentWidthFromStyle) noexcept
      {
        auto limit = [&](LayoutUnit width, LayoutUnit available)
        {
          auto used = [&](const auto &size, Maybe<LayoutUnit> basis)
          {
            auto fixed = contentWidthFromStyle(size, basis);
            return fixed || size.IsFillAvailable() ? fixed : IntrinsicKeywordWidth(box, size, available);
          };
          return BlockLayoutClamp(width, used(minimum, 0_lu), used(maximum, null));
        };
        return {limit(widths.Minimum, 0_lu), limit(widths.Maximum, LayoutUnit::Max())};
      }

      /// @brief What @p measure gives of @p box, measured along its own axes, in an orthogonal flow too.
      KRYS_NODISCARD auto InOwnAxes(const ElementBox &box, const auto &measure) noexcept
      {
        if (!BlockLayoutIsOrthogonal(box) || _orthogonalEdges.contains(&box))
        {
          return measure();
        }
        _orthogonalEdges.insert_or_assign(
          &box, ResolveBlockLayoutBoxEdges(box.Style(), 0_lu, box.Style().GetWritingMode()));
        // The heights known are along its flow's axes.
        auto result = WithKnownHeights(box, {}, measure);
        _orthogonalEdges.erase(&box);
        return result;
      }

      /// @brief Whether @p box has size containment, and whether it has inline-size containment.
      /// @see https://drafts.csswg.org/css-contain-2/#size-containment
      KRYS_NODISCARD std::pair<bool, bool> SizeContainment(const ElementBox &box) const noexcept
      {
        const auto *element = _tree.GeneratingElement(box);
        if (!element)
        {
          return {false, false};
        }
        return {css::used::ShouldApplySizeContainment(box.Style(), *element),
                css::used::ShouldApplyInlineSizeContainment(box.Style(), *element)};
      }

      /// @brief The size @p box's size containment gives its content along its inline axis (@p inlineAxis)
      /// or block axis: its `contain-intrinsic-size`, or its last remembered size where that's `auto` and its
      /// content is skipped, as the render tree's explicit intrinsic inner size is.
      /// @see https://drafts.csswg.org/css-sizing-4/#intrinsic-size-override
      KRYS_NODISCARD Maybe<LayoutUnit> ExplicitIntrinsicInnerSize(const ElementBox &box,
                                                                  bool inlineAxis) const noexcept
      {
        const auto &style = box.Style();
        const auto &size = inlineAxis == style.GetWritingMode().IsHorizontal()
                             ? style.ContainIntrinsicWidth()
                             : style.ContainIntrinsicHeight();
        if (size.IsNone())
        {
          return null;
        }
        const auto *element = _tree.GeneratingElement(box);
        if (size.HasAuto() && element && css::used::IsSkippedContentRoot(style, *element))
        {
          if (auto remembered =
                inlineAxis ? element->LastRememberedLogicalWidth() : element->LastRememberedLogicalHeight())
          {
            return remembered;
          }
        }
        if (auto length = size.TryLength())
        {
          return LayoutUnit {length->ResolveZoom(style.UsedZoomForLength())};
        }
        return null;
      }

      /// @brief The content widths of @p box, @p control's, with `field-sizing: fixed`: its attributes', and
      /// as little as nothing with a percentage width, or what a calculation gives.
      KRYS_NODISCARD IntrinsicWidths TextControlIntrinsicWidths(
        const ElementBox &box, const HTMLTextFormControlElement &control) const noexcept
      {
        const auto &style = box.Style();
        // The caret goes past the end of text that can be edited.
        auto caretWidth = 0_lu;
        if (const auto *innerText = BoxOfPart(box, control.InnerTextElement().get());
            innerText && _tree.GeneratingElement(*innerText)->IsRootEditableElement()
            && innerText->Style().GetWritingMode().IsBidiLTR()
            && !ResolveBlockLayoutBoxEdges(*innerText, 0_lu).Padding.Right)
        {
          caretWidth = LayoutUnit(CaretWidth());
        }
        // A scrollbar that shows takes its room from the width.
        auto scrollbars = ScrollbarSpace(box);
        auto maximum = std::max(0_lu, TextControlContentWidth(control, style, caretWidth) - scrollbars.Left
                                        - scrollbars.Right);
        return {MinimumFromControlWidth(style, maximum), maximum};
      }

      /// @brief The minimum content width of a control @p maximum wide by itself: as little as nothing with a
      /// percentage width in @p style, or what a calculation gives.
      /// @see https://drafts.csswg.org/css-sizing-3/#min-content-zero
      KRYS_NODISCARD static LayoutUnit MinimumFromControlWidth(const css::ComputedStyle &style,
                                                               LayoutUnit maximum) noexcept
      {
        const auto &width = style.LogicalWidth();
        return width.IsCalculated()
                 ? std::max(0_lu, css::ToUsed<LayoutUnit>(width, 0_lu, style.UsedZoomForLength()))
               : width.IsPercent() ? 0_lu
                                   : maximum;
      }

      /// @brief @p box's minimum and maximum content widths, along its flow's inline axis: for a block
      /// container with columns, those its columns need, as the render tree takes them (one column, if their
      /// count is auto, rather than as many as layout would make).
      /// @see https://drafts.csswg.org/css-multicol-1/#cc
      KRYS_NODISCARD IntrinsicWidths ContentIntrinsicWidths(const ElementBox &box) noexcept
      {
        // What's in it with a percentage height may take its width from it.
        auto height = DefiniteContentHeight(box);
        auto laidOutHeight = std::exchange(_definiteContentHeights[&box], height);
        auto restoreHeight =
          MakeScopeExit([&] { _definiteContentHeights.insert_or_assign(&box, laidOutHeight); });
        auto widths = InFlowContentIntrinsicWidths(box);
        const auto *legend = RenderedLegendOf(box);
        auto [sizeContained, inlineSizeContained] = SizeContainment(box);
        if (!legend || sizeContained || inlineSizeContained
            || (BlockLayoutIsOrthogonal(box) && !_orthogonalEdges.contains(&box)))
        {
          return widths;
        }
        // A rendered legend is as wide as a fieldset at least, beside the room its scrollbars take.
        auto legendWidths = BorderBoxIntrinsicWidths(*legend);
        auto margin = ResolveBlockLayoutBoxEdges(*legend, 0_lu).Margin;
        auto scrollbars = ScrollbarSpace(box);
        auto outside = margin.Left + margin.Right - scrollbars.Left - scrollbars.Right;
        return {std::max(widths.Minimum, legendWidths.Minimum + outside),
                std::max(widths.Maximum, legendWidths.Maximum + outside)};
      }

      /// @brief The same, for its content but a fieldset's rendered legend.
      KRYS_NODISCARD IntrinsicWidths InFlowContentIntrinsicWidths(const ElementBox &box) noexcept
      {
        // With size or inline-size containment, its content doesn't count: only its explicit intrinsic width,
        // or none, which multiple columns still widen. (A grid sizes its tracks for it, and controls keep the
        // widths they have whatever they hold.)
        // @see https://drafts.csswg.org/css-contain-2/#containment-size
        auto [sizeContained, inlineSizeContained] = SizeContainment(box);
        auto contained = (sizeContained || inlineSizeContained) && !box.IsReplacedBox() && !box.IsTableBox()
                         && !box.IsGridFormattingContext();
        auto explicitWidth = contained ? ExplicitIntrinsicInnerSize(box, true) : null;
        if (explicitWidth)
        {
          return {*explicitWidth, *explicitWidth};
        }
        const auto &style = box.Style();
        if (const auto *listBox = box.IsReplacedBox() ? nullptr : ListBoxOf(_tree.GeneratingElement(box)))
        {
          // Overlay scrollbars take no room from its rows, but make it wider.
          auto scrollbars = ScrollbarSpace(box);
          auto maximum = ListBoxRowsWidth(*listBox, style, contained)
                         + LayoutUnit(ScrollbarTheme::Theme().ScrollbarThickness(
                           css::ToPlatform<css::computed::ScrollbarWidth> {}(style.ScrollbarWidth())))
                         - scrollbars.Left - scrollbars.Right;
          // The room its scrollbar takes, which is added to these, is part of a percentage's or
          // calculation's.
          auto minimum = style.LogicalWidth().IsCalculated() || style.LogicalWidth().IsPercent()
                           ? MinimumFromControlWidth(style, maximum) - scrollbars.Left - scrollbars.Right
                           : maximum;
          return {minimum, maximum};
        }
        if (SliderOf(_tree.GeneratingElement(box)))
        {
          auto length = SliderTrackLength(style);
          return {MinimumFromControlWidth(style, length), length};
        }
        if (const auto *input = FileInputOf(_tree.GeneratingElement(box)))
        {
          const auto *button = BoxOfPart(box, FileInputButton(*input));
          auto maximum = FileInputContentWidth(*input, style,
                                               button ? FlexItemOuterIntrinsicWidths(*button).Maximum : 0_lu);
          return {MinimumFromControlWidth(style, maximum), maximum};
        }
        if (const auto *control = box.IsReplacedBox() ? nullptr : TextControlOf(_tree.GeneratingElement(box));
            control && style.FieldSizing() != css::computed::FieldSizing::Content)
        {
          return TextControlIntrinsicWidths(box, *control);
        }
        if (const auto *select = box.IsImplicitFlexBox() ? MenuListOf(_tree.GeneratingElement(box)) : nullptr;
            select && style.FieldSizing() != css::computed::FieldSizing::Content)
        {
          auto padding = ResolveBlockLayoutBoxEdges(Downcast<ElementBox>(*box.FirstChild()), 0_lu).Padding;
          auto maximum = MenuListOptionsWidth(*select, style, sizeContained) + padding.Left + padding.Right;
          return {MinimumFromControlWidth(style, maximum), maximum};
        }
        auto *outerMulticol =
          std::exchange(_measuredMulticol, IsBlockLayoutMulticol(box) ? &box : _measuredMulticol);
        auto widths = contained ? IntrinsicWidths {} : FlowContentIntrinsicWidths(box);
        _measuredMulticol = outerMulticol;
        if (!box.IsBlockContainer() || box.IsFlexBox() || box.IsGridFormattingContext() || box.IsReplacedBox()
            || box.IsTableBox() || box.IsMathBox() || !css::computed::SpecifiesColumns(style)
            || (BlockLayoutIsOrthogonal(box) && !_orthogonalEdges.contains(&box)))
        {
          return widths;
        }
        const auto &gap = style.ColumnGap();
        auto columnGap = gap.IsNormal()
                           ? LayoutUnit(style.GetFontDescription().ComputedSize)
                           : css::ToUsedKeywordsAsZero<LayoutUnit>(gap, 0_lu, style.UsedZoomForLength());
        auto countValue = style.ColumnCount().TryValue();
        auto count = countValue ? static_cast<int32>(countValue->Value) : 1;
        auto gaps = columnGap * (count - 1);
        auto columnWidth = 0_lu;
        if (auto length = style.ColumnWidth().TryLength())
        {
          columnWidth = css::ToUsed<LayoutUnit>(*length, style.UsedZoomForLength());
          widths.Minimum = std::min(widths.Minimum, columnWidth);
        }
        else
        {
          widths.Minimum = widths.Minimum * count + gaps;
        }
        widths.Maximum = std::max(widths.Maximum, columnWidth) * count + gaps;
        if (!contained && IsBlockLayoutMulticol(box))
        {
          // Its spanners are as wide as all of its columns.
          List<const ElementBox *> spanners;
          CollectColumnSpanners(box, box, spanners);
          for (const auto *spanner : spanners)
          {
            auto spannerWidths = BorderBoxIntrinsicWidths(*spanner);
            const auto &margin = ResolveBlockLayoutBoxEdges(*spanner, 0_lu).Margin;
            widths.Minimum = std::max(widths.Minimum, spannerWidths.Minimum + margin.Left + margin.Right);
            widths.Maximum = std::max(widths.Maximum, spannerWidths.Maximum + margin.Left + margin.Right);
          }
        }
        return widths;
      }

      /// @brief @p box's minimum and maximum content widths, along its flow's inline axis, laid out in one
      /// column.
      KRYS_NODISCARD IntrinsicWidths FlowContentIntrinsicWidths(const ElementBox &box) noexcept
      {
        // A box in an orthogonal flow's is its content height, less its borders and padding in its flow.
        if (BlockLayoutIsOrthogonal(box) && !_orthogonalEdges.contains(&box))
        {
          auto borderBox = BorderBoxIntrinsicWidths(box).Maximum;
          auto edges = ResolveBlockLayoutBoxEdges(box, 0_lu);
          auto horizontal = BlockLayoutPhysicalEdges(
            {edges.Border.Top + edges.Padding.Top, edges.Border.Right + edges.Padding.Right,
             edges.Border.Bottom + edges.Padding.Bottom, edges.Border.Left + edges.Padding.Left},
            box.Style().GetWritingMode());
          auto flowSides = BlockLayoutLogicalEdges(
            {horizontal.Top(), horizontal.Right(), horizontal.Bottom(), horizontal.Left()},
            BlockLayoutFlowWritingMode(box));
          auto content = std::max(0_lu, borderBox - flowSides.Left - flowSides.Right);
          return {content, content};
        }
        auto widths = IntrinsicWidths {};
        if (box.IsMathBox() && MathTypeOf(box) != MathLayoutType::Token)
        {
          return MathIntrinsicWidths(box);
        }
        if (box.IsFlexBox())
        {
          return FlexIntrinsicWidths(box);
        }
        if (box.IsGridFormattingContext())
        {
          auto unusedFloats = CreateBlockLayoutFloats(BlockFormattingContextRootOf(box));
          GridMeasurer measurer(*this, *unusedFloats);
          const auto &gridStyle = box.Style();
          // Percentages count where it's the grid itself that's sized by its content.
          auto containingWidth =
            _sizedByContent.first == &box ? Maybe<LayoutUnit>(_sizedByContent.second) : null;
          auto gridEdges = ResolveBlockLayoutBoxEdges(box, containingWidth.value_or(0_lu));
          gridEdges.Scrollbar = ScrollbarSpace(box);
          auto gridWidthFromStyle = [&](const auto &length)
          {
            return BlockLayoutNonNegative(
              BlockLayoutSizeLessScrollbars(length, containingWidth, gridEdges.HorizontalBorderAndPadding(),
                                            gridEdges.Scrollbar.Left + gridEdges.Scrollbar.Right, gridStyle));
          };
          // Rows repeat to fit a definite height, or else its min and max heights.
          auto gridHeightFromStyle = [&](const auto &length)
          {
            return BlockLayoutNonNegative(BlockLayoutSizeLessScrollbars(
              length, ContainingBlockHeight(box), gridEdges.VerticalBorderAndPadding(),
              gridEdges.Scrollbar.Top + gridEdges.Scrollbar.Bottom, gridStyle));
          };
          // An automatic min width comes from the min height through the ratio.
          auto gridMinWidth = gridWidthFromStyle(gridStyle.LogicalMinWidth());
          if (auto ratio = BlockLayoutAspectRatioOf(box, gridEdges);
              ratio && gridStyle.LogicalMinWidth().IsAuto())
          {
            if (auto gridMinHeight = gridHeightFromStyle(gridStyle.LogicalMinHeight()))
            {
              auto transferred = TransferredAspectRatioLimits(*ratio, gridMinHeight, null,
                                                              gridEdges.VerticalBorderAndPadding(), true)
                                   .Minimum;
              if (transferred > 0)
              {
                gridMinWidth = std::max(0_lu, transferred - gridEdges.HorizontalBorderAndPadding());
              }
            }
          }
          auto gridWidths = GridTrackSizer::IntrinsicWidths(
            box, measurer, SubgridParentOf(box), gridMinWidth,
            gridWidthFromStyle(gridStyle.LogicalMaxWidth()), DefiniteContentHeight(box),
            gridHeightFromStyle(gridStyle.LogicalMinHeight()),
            gridHeightFromStyle(gridStyle.LogicalMaxHeight()));
          return {gridWidths.Minimum, gridWidths.Maximum};
        }
        if (box.IsReplacedBox())
        {
          auto edges = ResolveBlockLayoutBoxEdges(box, 0_lu);
          auto width =
            ImageCollapsesToEmpty(box)
              ? 0_lu
              : ReplacedBoxSizer(box, ReplacedSizeBasisOf(box, null, ContainingBlockHeight(box), edges),
                                 edges, _tree.MissingImage(box))
                  .ContentWidth(GivenContentHeight(box));
          return {width, width};
        }
        if (box.Style().Display() == css::computed::Display::Table || box.IsInlineTableBox())
        {
          auto grid = BuildTableGrid(_tree, box);
          auto borderAndPadding = UsedTableBoxEdges(box, grid, 0_lu, ResolveTableCollapsedBorders(box, grid))
                                    .HorizontalBorderAndPadding();
          auto table = TableIntrinsicWidths(box, grid).Widths;
          return {std::max(0_lu, table.Minimum - borderAndPadding),
                  std::max(0_lu, table.Maximum - borderAndPadding)};
        }
        return BlockContentIntrinsicWidths(box);
      }

      /// @brief The same, for a block container's inline content or blocks.
      KRYS_NODISCARD IntrinsicWidths BlockContentIntrinsicWidths(const ElementBox &box) noexcept
      {
        auto widths = IntrinsicWidths {};
        if (HasInlineContent(box))
        {
          // Percentages of the inline boxes' margins and padding don't count.
          auto height = _definiteContentHeights[&box];
          if (auto [measured, isFirst] = _measuredHeights.try_emplace(&box, height);
              !isFirst && measured->second != height)
          {
            measured->second = height;
            _layoutState->GetInlineContentCache(box).ResetMinimumMaximumContentSizes();
          }
          SetInlineBoxGeometries(box, 0_lu);
          // It's measured without its edges, which what it's in may need its geometry to have.
          auto &geometry = _layoutState->EnsureGeometryForBox(box);
          auto restoreGeometry = MakeScopeExit([&geometry, previous = geometry] { geometry = previous; });
          SetBlockLayoutGeometryEdges(geometry, {});
          // The atomic inline-level boxes and floats are as wide as their minimum widths for the minimum,
          // and their maximum widths for the maximum, where the floats have room for all of them side by
          // side. Each measurement places the floats afresh, from the box, as the boxes it's in aren't placed
          // yet.
          auto measure = [&](LayoutUnit IntrinsicWidths::*width, auto measurement)
          {
            SetAtomicInlineBoxIntrinsicWidths(box, width);
            geometry.SetContentBoxWidth(width == &IntrinsicWidths::Maximum ? LayoutUnit(MaxInlineLayoutUnit())
                                                                           : 0_lu);
            auto placedFloats = CreateBlockLayoutFloats(box);
            auto parentBlockLayoutState = BlockLayoutState {*placedFloats, {}};
            auto inlineFormattingContext =
              InlineFormattingContext {box, *_layoutState, parentBlockLayoutState};
            return (inlineFormattingContext.*measurement)(nullptr);
          };
          auto minimum = measure(&IntrinsicWidths::Minimum, &InlineFormattingContext::MinimumContentSize);
          auto maximum = measure(&IntrinsicWidths::Maximum, &InlineFormattingContext::MaximumContentSize);
          return {std::min(minimum, maximum), maximum};
        }
        // Floats in a row sit side by side, so their widths add up, on each side, until a box that clears
        // them or a block box below them.
        auto leftFloatsWidth = 0_lu;
        auto rightFloatsWidth = 0_lu;
        for (auto *child = box.FirstChild(); child; child = child->NextSibling())
        {
          const auto &childBox = Downcast<ElementBox>(*child);
          if (childBox.IsOutOfFlowPositioned() || childBox.IsRenderedLegend()
              || (_measuredMulticol && SpannedMulticol(childBox) == _measuredMulticol))
          {
            continue;
          }
          auto isFloat = childBox.IsFloatingPositioned();
          // Text flows around the floats beside it, so an anonymous block's inline content avoids them as a
          // block formatting context root does.
          auto avoidsFloats =
            !isFloat && (AvoidsFloats(childBox) || (childBox.IsAnonymous() && HasInlineContent(childBox)));
          if (isFloat || avoidsFloats)
          {
            auto clear = ClearedFloats(childBox);
            if (clear == css::computed::Clear::InlineStart || clear == css::computed::Clear::Both)
            {
              widths.Maximum = std::max(widths.Maximum, leftFloatsWidth + rightFloatsWidth);
              leftFloatsWidth = 0_lu;
            }
            if (clear == css::computed::Clear::InlineEnd || clear == css::computed::Clear::Both)
            {
              widths.Maximum = std::max(widths.Maximum, leftFloatsWidth + rightFloatsWidth);
              rightFloatsWidth = 0_lu;
            }
          }

          auto childWidths = BorderBoxIntrinsicWidths(childBox);
          auto edges = ResolveBlockLayoutBoxEdges(childBox, 0_lu);
          widths.Minimum =
            std::max(widths.Minimum, childWidths.Minimum + edges.Margin.Left + edges.Margin.Right);
          auto maximum = childWidths.Maximum + edges.Margin.Left + edges.Margin.Right;
          if (isFloat)
          {
            (FloatsToLineLeft(childBox) ? leftFloatsWidth : rightFloatsWidth) += maximum;
            continue;
          }
          if (avoidsFloats)
          {
            // It sits beside the floats, whose widths take the place of the positive margins they reach past.
            auto left = edges.Margin.Left > 0_lu ? std::max(leftFloatsWidth, edges.Margin.Left)
                                                 : leftFloatsWidth + edges.Margin.Left;
            auto right = edges.Margin.Right > 0_lu ? std::max(rightFloatsWidth, edges.Margin.Right)
                                                   : rightFloatsWidth + edges.Margin.Right;
            maximum = std::max(childWidths.Maximum + left + right, leftFloatsWidth + rightFloatsWidth);
          }
          else
          {
            widths.Maximum = std::max(widths.Maximum, leftFloatsWidth + rightFloatsWidth);
          }
          leftFloatsWidth = 0_lu;
          rightFloatsWidth = 0_lu;
          widths.Maximum = std::max(widths.Maximum, maximum);
        }
        widths.Maximum = std::max(widths.Maximum, leftFloatsWidth + rightFloatsWidth);
        return {std::max(0_lu, widths.Minimum), std::max(0_lu, widths.Maximum)};
      }

      /// @brief @p box's minimum and maximum content widths as the keywords for its content's size take them:
      /// its content's; or with a ratio, what its height gives it through that, if it's definite, or else its
      /// content's within what the limits on its height give it.
      /// @see https://drafts.csswg.org/css-sizing-4/#aspect-ratio-size-transfers
      KRYS_NODISCARD IntrinsicWidths PreferredContentWidths(const ElementBox &box) noexcept
      {
        auto edges = ResolveBlockLayoutBoxEdges(box, 0_lu);
        edges.Scrollbar = ScrollbarSpace(box);
        auto aspectRatio = BlockLayoutAspectRatioOf(box, edges);
        const auto &style = box.Style();
        if (!aspectRatio || (BlockLayoutIsOrthogonal(box) && !_orthogonalEdges.contains(&box))
            || style.Display() == css::computed::Display::Table || box.IsInlineTableBox())
        {
          return ContentIntrinsicWidths(box);
        }
        auto borderAndPadding = edges.HorizontalBorderAndPadding();
        auto verticalBorderAndPadding = edges.VerticalBorderAndPadding();
        auto containingBlockHeight = ContainingBlockHeight(box);
        auto minHeight = ContentHeightFromStyle(box, style.LogicalMinHeight(), containingBlockHeight, edges);
        auto maxHeight = ContentHeightFromStyle(box, style.LogicalMaxHeight(), containingBlockHeight, edges);
        if (auto known = _knownHeights.find(&box);
            known != _knownHeights.end() && known->second.IgnoresLimits)
        {
          minHeight = maxHeight = null;
        }
        if (auto height = HeightBeforeContent(box, containingBlockHeight, edges))
        {
          auto width = std::max(0_lu, aspectRatio->WidthFor(BlockLayoutClamp(*height, minHeight, maxHeight)
                                                            + verticalBorderAndPadding)
                                        - borderAndPadding);
          return {width, width};
        }
        auto widths = ContentIntrinsicWidths(box);
        auto transferred =
          TransferredAspectRatioLimits(*aspectRatio, minHeight, maxHeight, verticalBorderAndPadding, true);
        auto low = std::max(0_lu, transferred.Minimum - borderAndPadding);
        auto high = transferred.Maximum == LayoutUnit::Max()
                      ? LayoutUnit::Max()
                      : std::max(low, transferred.Maximum - borderAndPadding);
        return {std::clamp(widths.Minimum, low, high), std::clamp(widths.Maximum, low, high)};
      }

      /// @brief The content height of @p box, with the edges @p edges, before what limits it applies: the one
      /// it's given while it's measured, or its style's if that's definite.
      KRYS_NODISCARD Maybe<LayoutUnit> HeightBeforeContent(const ElementBox &box,
                                                           Maybe<LayoutUnit> containingBlockHeight,
                                                           const BlockLayoutBoxEdges &edges) const noexcept
      {
        auto given = GivenContentHeight(box);
        return given ? given
                     : ContentHeightFromStyle(box, box.Style().LogicalHeight(), containingBlockHeight, edges);
      }

      /// @brief @p box's minimum and maximum widths, with its borders and padding: its specified width if it
      /// isn't a percentage, or else its content's.
      KRYS_NODISCARD IntrinsicWidths BorderBoxIntrinsicWidths(const ElementBox &box) noexcept
      {
        // A box in an orthogonal flow is as wide, in its flow, as it's high once laid out in its containing
        // block's height, if that's definite.
        // @see https://drafts.csswg.org/css-writing-modes-4/#orthogonal-auto
        if (BlockLayoutIsOrthogonal(box) && !_orthogonalEdges.contains(&box))
        {
          auto innerHeight = GivenContentHeight(box);
          if (innerHeight)
          {
            auto scrollbars = BlockLayoutEdgesOnFlowSides(box, ScrollbarSpace(box));
            *innerHeight += scrollbars.Top + scrollbars.Bottom;
          }
          auto unusedFloats = CreateBlockLayoutFloats(BlockFormattingContextRootOf(box));
          auto width = LayoutOrthogonalBlockBox(box, null, ContainingBlockHeight(box), 0_lu, 0_lu,
                                                *unusedFloats, null, innerHeight)
                         .Fragment.BorderBoxRect.Width();
          return {width, width};
        }
        const auto &style = box.Style();
        if (style.Display() == css::computed::Display::Table || box.IsInlineTableBox())
        {
          return TableBorderBoxIntrinsicWidths(box);
        }
        // Its scrollbars add to its content's widths, and take room from a width it's given.
        auto edges = ResolveBlockLayoutBoxEdges(box, 0_lu);
        edges.Scrollbar = ScrollbarSpace(box);
        auto borderAndPadding = edges.HorizontalBorderAndPadding();
        auto scrollbars = edges.Scrollbar.Left + edges.Scrollbar.Right;
        auto contentWidthFromStyle = [&](const auto &length, Maybe<LayoutUnit> basis)
        {
          return BlockLayoutSizeLessScrollbars(length, basis, borderAndPadding, scrollbars, style);
        };
        auto widths = IntrinsicWidths {};
        if (auto width = contentWidthFromStyle(style.LogicalWidth(), null))
        {
          widths = {*width, *width};
        }
        else
        {
          widths = PreferredContentWidths(box);
          if (style.LogicalWidth().IsMinContent())
          {
            widths.Maximum = widths.Minimum;
          }
          else if (style.LogicalWidth().IsMaxContent())
          {
            widths.Minimum = widths.Maximum;
          }
          // An automatic minimum width keeps one that a height gives through a ratio as wide as the content's
          // minimum.
          if (style.LogicalMinWidth().IsAuto()
              && BlockLayoutInlineOverflow(style) == css::computed::Overflow::Visible && box.FirstChild()
              && BlockLayoutAspectRatioOf(box, edges)
              && HeightBeforeContent(box, ContainingBlockHeight(box), edges))
          {
            auto minimum = ContentIntrinsicWidths(box).Minimum;
            widths = {std::max(widths.Minimum, minimum), std::max(widths.Maximum, minimum)};
          }
        }
        // A replaced box may be as narrow as nothing with a percentage width or maximum width.
        // @see https://drafts.csswg.org/css-sizing-3/#min-content-zero
        if (box.IsReplacedBox()
            && (style.LogicalWidth().IsPercentOrCalculated()
                || style.LogicalMaxWidth().IsPercentOrCalculated()))
        {
          widths.Minimum = 0_lu;
        }
        widths = LimitIntrinsicWidths(box, widths, style.LogicalMinWidth(), style.LogicalMaxWidth(),
                                      contentWidthFromStyle);
        return {widths.Minimum + borderAndPadding, widths.Maximum + borderAndPadding};
      }
    };
  }

  namespace
  {
    /// @brief Whether the viewport has a scrollbar along an axis: never, always, or if the document
    /// overflows it.
    enum class ViewportScrollbarMode : uint8
    {
      Off,
      On,
      Auto,
    };

    consteval ViewportScrollbarMode MaxEnumValue(ViewportScrollbarMode) noexcept
    {
      return ViewportScrollbarMode::Auto;
    }

    /// @brief The viewport's scrollbar mode for @p overflow, the overflow propagated to it along an axis.
    KRYS_NODISCARD ViewportScrollbarMode ViewportScrollbarModeFor(css::computed::Overflow overflow) noexcept
    {
      switch (overflow)
      {
        case css::computed::Overflow::Hidden:
        case css::computed::Overflow::Clip:   return ViewportScrollbarMode::Off;
        case css::computed::Overflow::Scroll: return ViewportScrollbarMode::On;
        default:                              return ViewportScrollbarMode::Auto;
      }
    }

    /// @brief The box whose overflow is the viewport's: the body's if it's propagated, or else the root
    /// element's; null without a root element.
    /// @see https://drafts.csswg.org/css-overflow-3/#overflow-propagation
    KRYS_NODISCARD const Box *ViewportOverflowBox(const BoxTree &tree) noexcept
    {
      const auto *root = tree.Root().FirstChild();
      if (!root || !root->IsDocumentBox())
      {
        return nullptr;
      }
      for (const auto *child = Downcast<ElementBox>(*root).FirstChild(); child; child = child->NextSibling())
      {
        if (child->PropagatesOverflowToViewport())
        {
          return child;
        }
      }
      return root;
    }
  }

  BoxFragment LayoutBoxTree(const BoxTree &tree, LayoutSize viewportSize) noexcept
  {
    // The viewport's scrollbars, as the render tree's frame view picks them: from the overflow propagated to
    // it, and for auto, from whether the document overflows what's left of it. The first layout makes room
    // for a vertical scrollbar, as most pages are taller than they are wide; then the scrollbars change,
    // with a layout each time, at most three times. Classic scrollbars take room from the initial
    // containing block, from the root element's `scrollbar-width`; overlay ones take none.
    const auto *overflowBox = ViewportOverflowBox(tree);
    auto horizontalMode =
      overflowBox ? ViewportScrollbarModeFor(overflowBox->Style().OverflowX()) : ViewportScrollbarMode::Auto;
    auto verticalMode =
      overflowBox ? ViewportScrollbarModeFor(overflowBox->Style().OverflowY()) : ViewportScrollbarMode::Auto;
    const auto *root = tree.Root().FirstChild();
    auto thickness = root && root->IsDocumentBox() ? BlockLayoutScrollbarThickness(root->Style())
                                                   : LayoutUnit(ScrollbarTheme::Theme().ScrollbarThickness());
    auto takesRoom = !ScrollbarTheme::Theme().UsesOverlayScrollbars();
    auto onLeft =
      root && root->IsDocumentBox() && css::computed::ShouldPlaceVerticalScrollbarOnLeft(root->Style());
    auto vertical = verticalMode != ViewportScrollbarMode::Off;
    auto horizontal = horizontalMode == ViewportScrollbarMode::On;
    // One layout for every pass: boxes keep the layout state they're laid out in, and scroll containers the
    // scrollbars they had, as the render tree's do.
    auto layout = CreateUnique<BlockLayout>(tree, tree.Root());
    BoxFragment fragment;
    for (auto pass = 0;; ++pass)
    {
      auto room =
        LayoutSize(vertical && takesRoom ? thickness : 0_lu, horizontal && takesRoom ? thickness : 0_lu);
      fragment = layout->Layout(tree.Root(), viewportSize - room, viewportSize - room);
      auto document = SnappedRectI(fragment.ScrollableOverflow).Size();
      auto visible = SnappedRectI(LayoutRect(LayoutPoint {}, viewportSize - room)).Size();
      auto full = SnappedRectI(LayoutRect(LayoutPoint {}, viewportSize)).Size();
      auto newHorizontal = horizontalMode == ViewportScrollbarMode::Auto
                             ? document.Width() > visible.Width()
                             : horizontalMode == ViewportScrollbarMode::On;
      auto newVertical = verticalMode == ViewportScrollbarMode::Auto
                           ? document.Height() > visible.Height()
                           : verticalMode == ViewportScrollbarMode::On;
      if (takesRoom)
      {
        // A document that fits without them has none; once one goes, the other doesn't come.
        if (!pass && document.Width() <= full.Width() && document.Height() <= full.Height())
        {
          newHorizontal = horizontalMode == ViewportScrollbarMode::On;
          newVertical = verticalMode == ViewportScrollbarMode::On;
        }
        if (!newHorizontal && horizontal && verticalMode != ViewportScrollbarMode::On && !vertical)
        {
          newVertical = false;
        }
        if (!newVertical && vertical && horizontalMode != ViewportScrollbarMode::On && !horizontal)
        {
          newHorizontal = false;
        }
      }
      auto changed = newHorizontal != horizontal || newVertical != vertical;
      horizontal = newHorizontal;
      vertical = newVertical;
      if (!changed || !takesRoom || pass == 3)
      {
        fragment.HasVerticalScrollbar = vertical;
        fragment.HasHorizontalScrollbar = horizontal;
        fragment.ScrollbarSpace = {0_lu, onLeft ? 0_lu : room.Width(), room.Height(),
                                   onLeft ? room.Width() : 0_lu};
        break;
      }
    }
    LayOutSVGContents(fragment, tree);
    return fragment;
  }

  BoxFragment LayoutForeignContent(const BoxTree &tree, const InitialContainingBlock &root, LayoutSize size,
                                   LayoutSize viewportSize) noexcept
  {
    return CreateUnique<BlockLayout>(tree, root)->Layout(root, size, viewportSize);
  }

  BoxFragment LayoutSVGTextLines(const BoxTree &tree, const InitialContainingBlock &root,
                                 LayoutUnit inlineSize, TextChunkStarts chunkStarts) noexcept
  {
    auto layout = CreateUnique<BlockLayout>(tree, root, LayoutState::Type::Secondary);
    if (!chunkStarts.empty())
    {
      layout->SetTextChunkStarts(Downcast<ElementBox>(*root.FirstChild()), krys::move(chunkStarts));
    }
    auto size = LayoutSize(inlineSize, inlineSize);
    auto fragment = layout->Layout(root, size, size);
    return krys::move(fragment.Children.front());
  }

  void ApplyStickyPositions(BoxFragment &root, const Func<LayoutSize(const Box &)> &scrollOffset,
                            const Maybe<LayoutRect> &viewport) noexcept
  {
    List<StickyAncestor> ancestors;
    ApplyStickyOffsets(root, root.BorderBoxRect, ancestors, viewport.value_or(root.BorderBoxRect),
                       scrollOffset);
  }

  LayoutSize BoxRelativePositionOffset(const Box &box, LayoutUnit containingBlockWidth,
                                       Maybe<LayoutUnit> containingBlockHeight) noexcept
  {
    return RelativePositionOffset(box, containingBlockWidth, containingBlockHeight);
  }
}
