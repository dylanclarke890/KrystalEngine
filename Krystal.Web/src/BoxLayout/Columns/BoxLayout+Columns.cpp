#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/HTML/Elements/HTMLButtonElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOutputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextAreaElement.hpp"

#include <algorithm>

namespace krys::web::layout
{
  bool BoxLayout::IsBrokenByOuterColumns(const ElementBox &container, LayoutUnit height) noexcept
  {
    auto *outer = _columns->Outer;
    return outer
           && OuterFlowOffset(*outer, container, height)
                > outer->Flow.EndOfColumnAt(OuterFlowOffset(*outer, container, 0_lu));
  }

  bool BoxLayout::ClonesDecorations(const ElementBox &box) noexcept
  {
    return box.Style().BoxDecorationBreak() == css::computed::BoxDecorationBreak::Clone;
  }

  bool BoxLayout::AvoidsBreaksInside(const ElementBox &box) noexcept
  {
    // It doesn't apply to absolutely positioned boxes.
    // @see https://drafts.csswg.org/css-break-3/#break-within
    auto breakInside = box.Style().BreakInside();
    return !box.IsOutOfFlowPositioned()
           && (breakInside == css::computed::BreakInside::Avoid
               || breakInside == css::computed::BreakInside::AvoidColumn);
  }

  void BoxLayout::PlaceBlockInColumns(const ElementBox &box, LayoutUnit top, const LaidOutBlockBox &laidOut,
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

  void BoxLayout::PlaceBaselinesInColumns(const ElementBox &box, ColumnPlacements::Baselines baselines,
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

  const ElementBox *BoxLayout::BlockPropagatingBreak(const ElementBox &box, bool isLast) const noexcept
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

  ColumnBreak BoxLayout::BreakBefore(const ElementBox &box) const noexcept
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

  ColumnBreak BoxLayout::BreakAfter(const ElementBox &box) const noexcept
  {
    if (IsBlockLayoutTable(box) || box.IsTableHeader() || box.IsTableBody() || box.IsTableFooter())
    {
      const auto *part = EndTablePart(box, true);
      return std::max(ColumnBreakOf(box.Style().BreakAfter()), part ? BreakAfter(*part) : ColumnBreak::Auto);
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
    return std::max(ColumnBreakOf(box.Style().BreakAfter()), last ? BreakAfter(*last) : ColumnBreak::Auto);
  }

  const ElementBox *BoxLayout::EndTablePart(const ElementBox &box, bool isLast) noexcept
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

  ColumnBreak BoxLayout::BreakBeforeFirstRow(const ElementBox &container) const noexcept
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

  void BoxLayout::SetBreakBeforeRows(BlockLayoutColumns &columns, const ElementBox &container,
                                     ColumnBreak breakBefore) noexcept
  {
    if ((container.IsFlexBox() || container.IsGridFormattingContext())
        && !_breaksBeforeRows.contains(&container) && BreakBeforeFirstRow(container) != breakBefore)
    {
      _breaksBeforeRows.insert_or_assign(&container, breakBefore);
      columns.NeedsAnotherPass = true;
    }
  }
}
