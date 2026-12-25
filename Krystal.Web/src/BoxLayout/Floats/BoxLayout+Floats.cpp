#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout-Inlines.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Floats/FloatQueries.hpp"
#include "Krystal.Web/BoxLayout/Floats/FloatShape.hpp"
#include "Krystal.Web/BoxLayout/Positioned/RelativePosition.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStyleType.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"

#include <algorithm>

namespace krys::web::layout
{
  bool BoxLayout::NarrowsBesideFloats(const ElementBox &box, LayoutUnit width) noexcept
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

  Maybe<LayoutUnit> BoxLayout::NextFloatBottom(const ElementBox &parent, LayoutUnit top,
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

  Maybe<BoxLayout::PlaceBeforeFloats> BoxLayout::PlaceBeforeFloatsInLaterColumns(
    const ColumnFlow &columnFlow, const ElementBox &parent, const ElementBox &child, LayoutUnit width,
    LayoutUnit contentLeft, LayoutUnit columnFlowTop, const LayoutRect &borderBox, LayoutUnit top,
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
    auto whole =
      AvoidFloats(parent, child, borderBoxWidth, width, contentLeft, top, borderBox.Height(), placedFloats);
    if (whole.Top == top && whole.BorderBoxWidth.value_or(1_lu) > 0)
    {
      return null;
    }
    auto here = AvoidFloats(parent, child, borderBoxWidth, width, contentLeft, top, heightHere, placedFloats);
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

  Pair<LayoutUnit, LayoutUnit>
    BoxLayout::LineBesideFloats(const ElementBox &parent, LayoutUnit contentLeft, LayoutUnit contentRight,
                                LayoutUnit top, LayoutUnit bottom, const PlacedFloats &placedFloats,
                                FloatingContext::FloatEdges floatEdges) const noexcept
  {
    auto constraints = FloatingContext(parent, *_layoutState, placedFloats)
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

  BoxLayout::FloatAvoidance BoxLayout::AvoidFloats(const ElementBox &parent, const ElementBox &child,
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
      auto left =
        lineLeft == contentLeft ? contentLeft + margin.Left : std::max(contentLeft + margin.Left, lineLeft);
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
        LineBesideFloats(parent, contentLeft, contentRight, candidateTop, candidateTop + height, placedFloats,
                         FloatingContext::FloatEdges::MarginBox);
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
          widthBesideFloats += lineLeft > contentLeft + margin.Left ? margin.Left : lineLeft - contentLeft;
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

  LayoutRect BoxLayout::EmptyLineContentRect(const ElementBox &parent, const ElementBox &child,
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

  void BoxLayout::SetFloatShape(const ElementBox &box, const LaidOutBlockBox &laidOut,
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
    const_cast<ElementBox &>(box).SetShape(MakeFloatShape(
      box.Style(),
      {flowWritingMode.IsVertical() ? size.TransposedSize() : size, physical(laidOut.Margin, flowWritingMode),
       physical(edges.Border, ownWritingMode), physical(edges.Padding, ownWritingMode)},
      flowWritingMode, containingBlockWidth));
  }

  void BoxLayout::PlaceFloat(const ElementBox &floatBox, const ElementBox &parent, LayoutUnit width,
                             Maybe<LayoutUnit> containingBlockHeight, LayoutUnit contentLeft,
                             LayoutUnit staticTop, PlacedFloats &placedFloats, BoxFragment &fragment) noexcept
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
      columns->Flow.TakeFloat(PlaceFloatInColumns(*columns, floatBox, parent, width, containingBlockHeight,
                                                  floatingContext, {contentLeft, width}, placedFloats,
                                                  laidOut));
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

  ColumnFlow::FloatExtent BoxLayout::PlaceFloatInColumns(
    BlockLayoutColumns &columns, const ElementBox &floatBox, const ElementBox &container,
    LayoutUnit containingBlockWidth, Maybe<LayoutUnit> containingBlockHeight,
    const FloatingContext &floatingContext, const HorizontalConstraints &constraints,
    PlacedFloats &placedFloats, LaidOutBlockBox &laidOut) noexcept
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
      return LayoutBlockBox(floatBox, containingBlockWidth, containingBlockHeight, 0_lu, top, *unusedFloats);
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

  LayoutPoint BoxLayout::OffsetInBlockFormattingContext(const ElementBox &box,
                                                        const PlacedFloats &placedFloats) const noexcept
  {
    auto offset = LayoutPoint {};
    for (const auto *ancestor = &box; ancestor != &placedFloats.BlockFormattingContextRoot();
         ancestor = &ancestor->Parent())
    {
      offset.MoveBy(BoxGeometry::BorderBoxTopLeft(_layoutState->GeometryForBox(*ancestor)));
    }
    return offset;
  }

  void BoxLayout::RemoveFloatsAfter(PlacedFloats &placedFloats, size_t count) noexcept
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
}
