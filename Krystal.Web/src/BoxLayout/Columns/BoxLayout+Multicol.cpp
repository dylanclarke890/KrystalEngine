#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout-Inlines.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Positioned/RelativePosition.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/MulticolQueries.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"

#include <algorithm>
#include <ranges>
#include <utility>

namespace krys::web::layout
{
  void BoxLayout::PassColumnSpanner(const ElementBox &spanner, const ElementBox &container,
                                    LayoutUnit contentTop, const PlacedFloats &floats,
                                    BlockLayoutColumns &columns, BlockFlow &flow) noexcept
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
    auto set = static_cast<size_t>(std::ranges::find(columns.Spanners, &spanner) - columns.Spanners.begin());
    columns.Placements.ContentBottoms.resize(columns.Spanners.size());
    columns.Placements.ContentBottoms[set] = contentEnd;
    top = columns.Flow.BeginSet(set, columnFlowTop + top) - columnFlowTop;
    flow.MoveTo(top - contentTop);
    flow.HasContentBefore = true;
    flow.BreakAfter = ColumnBreak::Auto;
  }

  bool BoxLayout::IsBlockLayoutMulticol(const ElementBox &box) const noexcept
  {
    return box.IsBlockContainer() && !box.IsFlexBox() && !box.IsGridFormattingContext() && !box.IsMathBox()
           && box.FirstChild() && !Is<PseudoElement>(_tree.GeneratingElement(box))
           && css::computed::SpecifiesColumns(box.Style());
  }

  const ElementBox *BoxLayout::SpannedMulticol(const ElementBox &box) const noexcept
  {
    if (box.Style().ColumnSpan() != css::computed::ColumnSpan::All || box.IsFloatingOrOutOfFlowPositioned()
        || !box.IsBlockLevelBox() || box.IsInlineLevelBox() || box.IsRenderedLegend())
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

  bool BoxLayout::EndsWithAnySpanner(const ElementBox &box) const noexcept
  {
    if (!IsBlockLayoutMulticol(box))
    {
      return false;
    }
    List<const ElementBox *> spanners;
    CollectColumnSpanners(box, box, spanners);
    return !spanners.empty() && EndsWithSpanner(box, *spanners.back());
  }

  void BoxLayout::CollectColumnSpanners(const ElementBox &multicol, const ElementBox &box,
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

  LayoutUnit BoxLayout::OuterFlowOffset(BlockLayoutColumns &outer, const ElementBox &box,
                                        LayoutUnit top) noexcept
  {
    auto *inner = std::exchange(_columns, &outer);
    auto offset = FlowTopOf(box) + top;
    _columns = inner;
    return offset;
  }

  Maybe<BoxLayout::ColumnSetsLayout> BoxLayout::LayoutColumnSets(const ElementBox &box, LayoutUnit usedWidth,
                                                                 Maybe<LayoutUnit> percentageBasis,
                                                                 LayoutUnit contentLeft,
                                                                 LayoutUnit contentTop, LayoutUnit flowHeight,
                                                                 BoxFragment &fragment) noexcept
  {
    auto &columns = *_columns;
    columns.Flow.EndFlow(flowHeight);
    fragment.EnsureRareData().ColumnWidth = columns.ColumnWidth;
    fragment.EnsureRareData().ColumnGap = columns.ColumnGap;
    fragment.EnsureRareData().ColumnSets.clear();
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
        auto trimAround = std::exchange(_textBoxTrim, SpannerTextBoxTrim(box, *spanner, !hasContentBefore));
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
              return LayoutBlockBox(*spanner,
                                    {.ContainingBlockWidth = usedWidth,
                                     .ContainingBlockHeight = percentageBasis,
                                     .Left = contentLeft,
                                     .Top = top},
                                    spannerFloats);
            },
            undo);
          _columns->DetachedTops.erase(spanner);
          _columns = inner;
          spannerTop = laidOut.Fragment.BorderBoxRect.Y();
        }
        else
        {
          laidOut = LayoutBlockBox(*spanner,
                                   {.ContainingBlockWidth = usedWidth,
                                    .ContainingBlockHeight = percentageBasis,
                                    .Left = contentLeft,
                                    .Top = spannerTop},
                                   spannerFloats);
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
        laidOut.Fragment.EnsureRareData().IsColumnSpanner = true;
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
        fragment.EnsureRareData().ColumnSets.push_back(
          {contentTop + row.Top, row.ColumnHeight, set.ColumnsPerRow, set.ColumnsPerRow});
      }
      auto columnsInLastRow = set.ColumnCount() - set.ColumnsBeforeLastRow();
      fragment.EnsureRareData().ColumnSets.push_back({contentTop + set.Top, lastRowHeight, columnsInLastRow,
                                                      columnsInLastRow,
                                                      index + 1 == columns.Spanners.size()});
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

  BlockLayoutColumns *BoxLayout::PaginatingColumns(const ElementBox &box) const noexcept
  {
    return PaginatingColumns(box, IsBlockLayoutMulticol(box));
  }

  BlockLayoutColumns *BoxLayout::PaginatingColumnsAround(const ElementBox &box) const noexcept
  {
    return PaginatingColumns(box, false);
  }

  BlockLayoutColumns *BoxLayout::PaginatingColumns(const ElementBox &box, bool isMulticol) const noexcept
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
          || current->IsInlineLevelBox() || (current == &box ? isMulticol : IsBlockLayoutMulticol(*current))
          || IsMonolithic(*current, _tree.GeneratingElement(*current))
          || (current->Style().ColumnSpan() == css::computed::ColumnSpan::All
              && SpannedMulticol(*current) == _columns->Container))
      {
        return nullptr;
      }
    }
    return _columns;
  }

  LayoutUnit BoxLayout::FlowTopOf(const ElementBox &box) const noexcept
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
}
