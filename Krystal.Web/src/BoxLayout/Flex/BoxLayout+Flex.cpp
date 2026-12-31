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

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/Block/CachedLayout.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout-Inlines.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Flex/FlexAlignment.hpp"
#include "Krystal.Web/BoxLayout/Positioned/RelativePosition.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/HTML/Elements/HTMLButtonElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOutputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextAreaElement.hpp"

#include <algorithm>
#include <ranges>
#include <utility>

namespace krys::web::layout
{
  auto BoxLayout::MarkIndefiniteFlexedHeight(const FlexItemLayout &item,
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

  void BoxLayout::FreezeFlexItems(Span<FlexItemLayout *const> items, LayoutUnit &freeSpace, double &totalGrow,
                                  double &totalShrink, double &totalWeightedShrink) noexcept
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

  bool BoxLayout::MayShrink(const FlexLineLayout &line, LayoutUnit mainSize, LayoutUnit gap) noexcept
  {
    auto size = gap * static_cast<int32>(line.Items.size() - 1);
    for (const auto &item : line.Items)
    {
      size += item.HypotheticalSize + item.MainBorderAndPadding + item.MainMargins();
    }
    return size > mainSize;
  }

  void BoxLayout::ResolveFlexibleLengths(FlexLineLayout &line, LayoutUnit mainSize, LayoutUnit gap) noexcept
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
    SmallList<FlexItemLayout *, 8> inflexible;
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
      SmallList<FlexItemLayout *, 8> minViolations;
      SmallList<FlexItemLayout *, 8> maxViolations;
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
          extra =
            freeSpace.ToDouble() * style.FlexShrink().Value * item.BaseSize.ToDouble() / totalWeightedShrink;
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
      FreezeFlexItems(totalViolation < 0 ? maxViolations : minViolations, freeSpace, totalGrow, totalShrink,
                      totalWeightedShrink);
    }
  }

  IntrinsicWidths BoxLayout::FlexItemOuterIntrinsicWidths(const ElementBox &item) noexcept
  {
    auto widths = BorderBoxIntrinsicWidths(item);
    auto margin = ResolveBlockLayoutBoxEdges(item, 0_lu).Margin;
    return {widths.Minimum + margin.Left + margin.Right, widths.Maximum + margin.Left + margin.Right};
  }

  css::used::SelfAlignment BoxLayout::FlexItemAlignment(const css::ComputedStyle &style,
                                                        const css::ComputedStyle &itemStyle) noexcept
  {
    auto isColumn = css::computed::IsColumnDirection(style.FlexDirection());
    return css::ToUsed<css::used::SelfAlignment>(
      itemStyle.AlignSelf(), style.AlignItems(), css::used::SelfAlignment {css::used::SelfPosition::Stretch},
      css::used::SelfAlignmentContext {isColumn ? LogicalBoxAxis::Inline : LogicalBoxAxis::Block,
                                       style.GetWritingMode(), itemStyle.GetWritingMode(),
                                       style.FlexWrap() == css::computed::FlexWrap::Reverse});
  }

  BlockLayoutBoxEdges BoxLayout::FlexItemEdges(const ElementBox &item, LayoutUnit width) const noexcept
  {
    auto edges = ItemBoxEdges(item, width);
    edges.Border = BlockLayoutEdgesOnFlowSides(item, edges.Border);
    edges.Padding = BlockLayoutEdgesOnFlowSides(item, edges.Padding);
    edges.Scrollbar = BlockLayoutEdgesOnFlowSides(item, ScrollbarSpace(item));
    return edges;
  }

  Maybe<LayoutUnit> BoxLayout::StretchedFlexItemHeight(const ElementBox &container, const ElementBox &item,
                                                       const BlockLayoutBoxEdges &edges,
                                                       Maybe<LayoutUnit> containerHeight) noexcept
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

  IntrinsicWidths BoxLayout::FlexIntrinsicWidths(const ElementBox &container) noexcept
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
      auto itemWidths =
        WithKnownHeights(item, {null, stretchedHeight}, [&] { return FlexItemOuterIntrinsicWidths(item); });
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

  LaidOutBlockBox BoxLayout::LayOutFlexedItem(const FlexItemLayout &item, LayoutUnit width,
                                              Maybe<LayoutUnit> containerHeight,
                                              Maybe<LayoutUnit> innerHeight, PlacedFloats &floats) noexcept
  {
    auto marksIndefinite = MarkIndefiniteFlexedHeight(item, containerHeight);
    return item.InColumn ? LayoutBlockBox(*item.Box,
                                          {.ContainingBlockWidth = width,
                                           .ContainingBlockHeight = containerHeight,
                                           .ContentWidth = item.CrossSize,
                                           .ContentHeight = item.FlexedSize},
                                          floats)
                         : LayoutBlockBox(*item.Box,
                                          {.ContainingBlockWidth = width,
                                           .ContainingBlockHeight = containerHeight,
                                           .ContentWidth = item.FlexedSize,
                                           .ContentHeight = innerHeight},
                                          floats);
  }

  BoxLayout::FlexContentLayout BoxLayout::LayoutFlexItems(const ElementBox &container, LayoutUnit width,
                                                          Maybe<LayoutUnit> definiteHeight,
                                                          Maybe<LayoutUnit> minHeight,
                                                          Maybe<LayoutUnit> maxHeight,
                                                          LayoutPoint contentOrigin, PlacedFloats &floats,
                                                          BoxFragment &fragment) noexcept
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
    SmallList<const ElementBox *, 16> children;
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
        auto borderAndPadding =
          item.Edges.HorizontalBorderAndPadding() - item.Edges.Scrollbar.Left - item.Edges.Scrollbar.Right;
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
          crossWidth =
            flexedHeight
              ? LayoutUnit(flexedHeight->ToDouble() * *ReplacedNaturalRatio(child, style.GetWritingMode()))
              : std::max(0_lu, available - borderAndPadding);
        }
        else
        {
          auto intrinsic = BorderBoxIntrinsicWidths(child);
          crossWidth = std::min(std::max(intrinsic.Minimum, available), intrinsic.Maximum) - borderAndPadding;
        }
      }
      crossWidth = BlockLayoutClamp(*crossWidth, innerWidthFromStyle(item, BlockLayoutFlowMinWidth(child)),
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
    items.reserve(children.size());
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
        _knownHeights[child],
        BlockLayoutKnownHeights {null, StretchedFlexItemHeight(container, *child, item.Edges, rowHeight)});
      auto restoreHeights = MakeScopeExit([&] { _knownHeights.insert_or_assign(child, knownHeights); });
      auto innerHeightFromStyle = [&](const auto &size) -> Maybe<LayoutUnit>
      {
        auto content = ContentHeightFromStyle(*child, size, percentageHeight, item.Edges);
        if (!content && BlockLayoutIsOrthogonal(*child))
        {
          // An orthogonal item's is its own width, an intrinsic sizing keyword's too.
          auto available = definiteHeight.value_or(AvailableOrthogonalSize(*child)) - item.Edges.Margin.Top
                           - item.Edges.Margin.Bottom - verticalWithScrollbars;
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
          LayoutBlockBox(*child, {.ContainingBlockWidth = width, .ContentWidth = item.CrossSize}, floats);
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
        contentSize =
          isTable && BlockLayoutIsOrthogonal(*child)
            ? InOwnAxes(*child, [&] { return ContentIntrinsicWidths(*child); }).Maximum
          : isTable || BlockLayoutIsOrthogonal(*child)
            ? laidOut.Fragment.BorderBoxRect.Height() - item.MainBorderAndPadding
            : laidOut.ContentHeight + laidOut.Fragment.RareData().LegendSpace.Top() + verticalScrollbars;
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
      auto ratioOfBorderBox = replaced ? replaced->IsRatioOfBorderBox()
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
        const auto &crossSizeStyle = isColumn ? BlockLayoutFlowWidth(*child) : BlockLayoutFlowHeight(*child);
        auto cross = crossFromStyle(crossSizeStyle);
        explicitCross = cross;
        const auto &margin = item.Edges.Margin;
        auto hasAutoCrossMargins = isColumn
                                     ? BlockLayoutMargin(*child, LogicalBoxSide::LogicalLeft).IsAuto()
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
        if (auto maximum =
              crossFromStyle(isColumn ? BlockLayoutFlowMaxWidth(*child) : BlockLayoutFlowMaxHeight(*child)))
        {
          size = std::min(size, throughRatio(*maximum));
        }
        if (auto minimum =
              crossFromStyle(isColumn ? BlockLayoutFlowMinWidth(*child) : BlockLayoutFlowMinHeight(*child)))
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
        return withAutoHeight([&] { return PreferredContentWidths(*child).Maximum; }) + horizontalScrollbars;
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
        const auto specifiedMain = innerFromStyle(mainSizeStyle);
        if (!isColumn && !ratio && !replaced && !BlockLayoutIsOrthogonal(*child)
            && itemStyle.Display() != css::computed::Display::Table && specifiedMain
            && item.BaseSize >= *specifiedMain)
        {
          item.UnmeasuredMinSize = item.MaxSize ? std::min(*specifiedMain, *item.MaxSize) : *specifiedMain;
          item.HypotheticalSize = item.ConstrainedSize(item.BaseSize);
          items.push_back(krys::move(item));
          continue;
        }
        auto content =
          isReplacedRatio && explicitCross ? throughRatio(*explicitCross)
          : isColumn && BlockLayoutIsOrthogonal(*child)
            ? InOwnAxes(*child, [&] { return ContentIntrinsicWidths(*child); }).Minimum + verticalScrollbars
          : isColumn     ? (replaced       ? replaced->ContentHeight()
                            : isStyleRatio ? std::max(contentMainSize(), *contentSize)
                                           : *contentSize)
          : isStyleRatio ? BorderBoxIntrinsicWidths(*child).Minimum - item.MainBorderAndPadding
                         : rowContentMinimum() + horizontalScrollbars;
        if (ratio)
        {
          content = crossLimited(content);
        }
        if (item.MaxSize)
        {
          content = std::min(content, *item.MaxSize);
        }
        if (const auto &specified = specifiedMain)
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
    SmallList<FlexLineLayout, 1> lines;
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
    if (!items.empty() && (!wraps || !lineBreakLength))
    {
      auto &line = lines.emplace_back();
      line.Items = krys::move(items);
      items.clear();
      if (trimsMainStart)
      {
        mainStartMarginOf(line.Items.front()) = 0_lu;
      }
    }
    for (auto &item : items)
    {
      auto outer = item.HypotheticalSize + item.MainBorderAndPadding + item.MainMargins();
      auto startsLine = lines.empty();
      if (!startsLine)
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
        mainSize = definiteHeight ? *definiteHeight : BlockLayoutClamp(hypothetical, minHeight, maxHeight);
      }
      if (MayShrink(line, mainSize, itemGap))
      {
        for (auto &item : line.Items)
        {
          if (!item.UnmeasuredMinSize)
          {
            continue;
          }
          const auto &child = *item.Box;
          const auto minimum =
            WithKnownHeights(child, {null, StretchedFlexItemHeight(container, child, item.Edges, rowHeight)},
                             [&] { return ContentIntrinsicWidths(child).Minimum; });
          item.MinSize = std::min(minimum + item.Edges.Scrollbar.Left + item.Edges.Scrollbar.Right,
                                  *item.UnmeasuredMinSize);
        }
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
      mainStartOverflow = std::max(mainStartOverflow, FlexContentStartOverflow(justify, freeSpace, reversed));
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
    auto height = definiteHeight ? *definiteHeight : BlockLayoutClamp(contentHeight, minHeight, maxHeight);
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
          lineOffset += FlexContentSpacing(alignContent.Distribution(), available, lineCount, true) + lineGap;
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
        const auto &minStyle = isColumn ? BlockLayoutFlowMinWidth(child) : BlockLayoutFlowMinHeight(child);
        const auto &maxStyle = isColumn ? BlockLayoutFlowMaxWidth(child) : BlockLayoutFlowMaxHeight(child);
        auto hasAutoMargins =
          BlockLayoutMargin(child, isColumn ? LogicalBoxSide::LogicalLeft : LogicalBoxSide::BlockStart)
            .IsAuto()
          || BlockLayoutMargin(child, isColumn ? LogicalBoxSide::LogicalRight : LogicalBoxSide::BlockEnd)
               .IsAuto();
        auto isStretched = item.Alignment.Position() == css::used::SelfPosition::Stretch && sizeStyle.IsAuto()
                           && !hasAutoMargins;
        auto filled = isColumn ? Maybe<LayoutUnit>(width) : definiteHeight;
        auto fills = (sizeStyle.IsFillAvailable() || minStyle.IsFillAvailable() || maxStyle.IsFillAvailable())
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
        auto current = (isColumn ? item.Fragment.BorderBoxRect.Width() : item.Fragment.BorderBoxRect.Height())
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
            roomAfter = std::min(roomAfter, line.CrossSize - item.CrossMarginBoxSize() - item.CrossOffset);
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

    // Where rows are only as high as their highest item, one can be laid out again by itself.
    const auto writingMode = style.GetWritingMode();
    const auto keepsPlaces =
      !definiteHeight && !PaginatingColumns(container) && !wrapReverse && !(isColumn && (wraps || reversed))
      && fragment.Children.empty() && marginTrim.IsNone() && writingMode.IsHorizontal()
      && !writingMode.IsBlockFlipped()
      && std::ranges::all_of(lines,
                             [](const FlexLineLayout &line)
                             {
                               return std::ranges::none_of(line.Items, [](const FlexItemLayout &item)
                                                           { return item.Ascent.has_value(); });
                             });
    uint32 cachedRow = 0;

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
        auto &geometry = _layoutState->EnsureGeometryForBox(*item.Box);
        geometry.SetTopLeft(location);
        // Trimmed, and with its auto margins' space.
        geometry.SetHorizontalMargin({margin.Left, margin.Right});
        geometry.SetVerticalMargin({margin.Top, margin.Bottom});
        item.Top = location.Y();
        if (keepsPlaces)
        {
          item.Box->EnsureCachedLayout().PlaceInRow = CachedLayout::RowPlace {
            cachedRow, isColumn
                         ? LayoutRect(cross, main - margin.Top, item.CrossSize, mainSize + item.MainMargins())
                         : LayoutRect(main, lineOffset, item.FlexedSize, line.CrossSize)};
          cachedRow += isColumn;
        }
        else if (auto *cached = item.Box->ExistingCachedLayout())
        {
          cached->PlaceInRow = null;
        }
        // Relative positioning moves the item where it's painted.
        location.Move(RelativePositionOffset(*item.Box, width, definiteHeight));
        rect = LayoutRect(location, rect.Size());
      }
      cachedRow += !isColumn;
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
        rowItem.HasContentHeight =
          isColumn && !definiteHeight && !item.DefiniteBasis && !BlockLayoutFlowHeight(*item.Box).IsAuto();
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
                auto lineEnd = PlaceColumnItemsInColumns(*columns, container, placedTop - flowTop, lineItems,
                                                         BreakAppeal::Allowed);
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
    _alignmentStartOverflows.insert_or_assign(&container, LayoutSize(mainStartOverflow, crossStartOverflow));
    return result;
  }
}
