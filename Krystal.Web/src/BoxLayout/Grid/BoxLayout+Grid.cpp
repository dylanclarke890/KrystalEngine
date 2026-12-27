#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/Block/KeptLayout.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout-Inlines.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Flex/FlexAlignment.hpp"
#include "Krystal.Web/BoxLayout/Grid/GridMeasurer.hpp"
#include "Krystal.Web/BoxLayout/Positioned/RelativePosition.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/HTML/Elements/HTMLButtonElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOutputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextAreaElement.hpp"
#include "Krystal.Web/Painting/Boxes/FragmentBounds.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"

#include <algorithm>
#include <array>
#include <ranges>
#include <utility>

namespace krys::web::layout
{
  css::used::SelfAlignment BoxLayout::GridItemAlignment(const ElementBox &container, const ElementBox &item,
                                                        bool inlineAxis) noexcept
  {
    return GridItemSelfAlignment(container, item,
                                 inlineAxis ? css::GridTrackSizingDirection::Columns
                                            : css::GridTrackSizingDirection::Rows);
  }

  BlockLayoutBoxEdges BoxLayout::GridItemEdges(const ElementBox &item, LayoutUnit areaWidth) const noexcept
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

  Maybe<LayoutUnit> BoxLayout::StretchedGridItemHeight(const ElementBox &container, const ElementBox &item,
                                                       const BlockLayoutBoxEdges &edges,
                                                       Maybe<LayoutUnit> areaHeight,
                                                       Maybe<LayoutUnit> contentHeight) noexcept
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

  LaidOutBlockBox BoxLayout::LayOutGridItem(const ElementBox &container, const ElementBox &item,
                                            LayoutUnit areaWidth, Maybe<LayoutUnit> areaHeight,
                                            PlacedFloats &floats, bool measures) noexcept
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
      auto available =
        std::max(-horizontalScrollbars, areaWidth - margin.Left - margin.Right - horizontalBorderAndPadding);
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
        LayoutBlockBox(item, areaWidth, areaHeight, 0_lu, 0_lu, floats, null, insetWidth, null, null, true);
      stretchedHeight = StretchedGridItemHeight(container, item, edges, areaHeight,
                                                FlowContentHeight(item, unstretched, edges));
    }
    auto insetHeight = stretchedHeight ? Maybe<LayoutUnit>(*stretchedHeight + verticalScrollbars) : null;
    return LayoutBlockBox(item, areaWidth, areaHeight, 0_lu, 0_lu, floats, null, insetWidth, insetHeight,
                          null, measures);
  }

  LayoutUnit BoxLayout::FlowContentHeight(const ElementBox &item, const LaidOutBlockBox &laidOut,
                                          const BlockLayoutBoxEdges &edges) noexcept
  {
    auto isWhole = item.Style().Display() == css::computed::Display::Table || item.IsReplacedBox()
                   || BlockLayoutIsOrthogonal(item) || item.Style().AspectRatio().HasRatio();
    return isWhole ? laidOut.Fragment.BorderBoxRect.Height() - edges.VerticalBorderAndPadding()
                   : laidOut.ContentHeight;
  }

  const GridSubgridParent *BoxLayout::SubgridParentOf(const ElementBox &container) const noexcept
  {
    auto parent = _gridSubgridParents.find(&container);
    return parent == _gridSubgridParents.end() ? nullptr : &parent->second;
  }

  void BoxLayout::SortByOrder(const ElementBox &container, BoxFragment &fragment) noexcept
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

  LayoutUnit BoxLayout::GridOverflowAlignmentOffset(css::used::OverflowAlignment overflow,
                                                    LayoutUnit containerSize, LayoutUnit itemSize) noexcept
  {
    auto offset = containerSize - itemSize;
    return overflow == css::used::OverflowAlignment::Safe ? std::max(0_lu, offset) : offset;
  }

  bool BoxLayout::IsAlignedByBaseline(const ElementBox &container, const ElementBox &item) noexcept
  {
    return std::ranges::any_of(std::array {true, false},
                               [&](bool inlineAxis)
                               {
                                 const auto position =
                                   GridItemAlignment(container, item, inlineAxis).Position();
                                 return position == css::used::SelfPosition::Baseline
                                        || position == css::used::SelfPosition::LastBaseline;
                               });
  }

  BoxLayout::GridItemPosition BoxLayout::PlaceGridItem(const ElementBox &container, const ElementBox &item,
                                                       LaidOutBlockBox &laidOut, BlockLayoutEdges margin,
                                                       const LayoutRect &area, LayoutPoint contentOrigin,
                                                       LayoutUnit contentWidth,
                                                       const GridItemBaselineSharing &justify,
                                                       const GridItemBaselineSharing &align) noexcept
  {
    // Auto margins take what the area leaves in their axis, shared if both are auto.
    const auto leftToRight = container.Style().GetWritingMode().IsBidiLTR();
    const auto size = laidOut.Fragment.BorderBoxRect.Size();
    auto &marginStart = leftToRight ? margin.Left : margin.Right;
    auto &marginEnd = leftToRight ? margin.Right : margin.Left;
    auto startIsAuto = (leftToRight ? BlockLayoutMargin(item, LogicalBoxSide::LogicalLeft)
                                    : BlockLayoutMargin(item, LogicalBoxSide::LogicalRight))
                         .IsAuto();
    auto endIsAuto = (leftToRight ? BlockLayoutMargin(item, LogicalBoxSide::LogicalRight)
                                  : BlockLayoutMargin(item, LogicalBoxSide::LogicalLeft))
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
    resolveAutoMargins(area.Width() - size.Width() - marginStart - marginEnd, startIsAuto, endIsAuto,
                       marginStart, marginEnd);
    auto topIsAuto = item.Style().MarginBefore().IsAuto();
    auto bottomIsAuto = item.Style().MarginAfter().IsAuto();
    resolveAutoMargins(area.Height() - size.Height() - margin.Top - margin.Bottom, topIsAuto, bottomIsAuto,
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
    auto axisOffset = [&](css::GridTrackSizingDirection direction, bool hasAutoMargins, LayoutUnit areaStart,
                          LayoutUnit areaEnd, LayoutUnit itemSize, LayoutUnit marginBefore,
                          LayoutUnit marginAfter, Maybe<LayoutUnit> groupAscent, Maybe<LayoutUnit> sharedShim)
    {
      auto start = areaStart + marginBefore;
      if (hasAutoMargins)
      {
        return start;
      }
      auto alignment =
        GridItemAlignment(container, item, direction == css::GridTrackSizingDirection::Columns);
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
            auto goesToStart = GridItemStartsWithGrid(container, item, direction)
                               == (position == css::used::SelfPosition::Baseline);
            return goesToStart ? start : start + std::max(0_lu, offset);
          }
          auto baseline =
            GridItemBaselineIn(container, item, direction, position, laidOutItem, marginBefore, marginAfter);
          auto shim = sharedShim ? *sharedShim : *groupAscent - baseline.Ascent;
          return baseline.IsFromEnd ? start + offset - shim : start + shim;
        }
        default: return start;
      }
    };
    auto rowAxisOffset =
      axisOffset(css::GridTrackSizingDirection::Columns, startIsAuto || endIsAuto, area.X(), area.MaxX(),
                 size.Width(), marginStart, marginEnd, justify.GroupAscent, justify.Shim);
    auto columnAxisOffset =
      axisOffset(css::GridTrackSizingDirection::Rows, topIsAuto || bottomIsAuto, area.Y(), area.MaxY(),
                 size.Height(), margin.Top, margin.Bottom, align.GroupAscent, align.Shim);
    // Columns run from the right in a right-to-left container.
    auto location = LayoutPoint(leftToRight ? contentOrigin.X() + rowAxisOffset
                                            : contentOrigin.X() + contentWidth - rowAxisOffset - size.Width(),
                                contentOrigin.Y() + columnAxisOffset);
    auto &geometry = _layoutState->EnsureGeometryForBox(item);
    geometry.SetTopLeft(location);
    // Trimmed, and with its auto margins' space.
    geometry.SetHorizontalMargin({margin.Left, margin.Right});
    geometry.SetVerticalMargin({margin.Top, margin.Bottom});
    const auto position = GridItemPosition {location, margin.Bottom, topIsAuto || bottomIsAuto};
    // Relative positioning moves the item where it's painted.
    location.Move(RelativePositionOffset(item, area.Width(), area.Height()));
    laidOut.Fragment.BorderBoxRect = LayoutRect(location, size);
    return position;
  }

  BoxLayout::GridItemAsks BoxLayout::AskedOfGridColumns(const ElementBox &item, LayoutUnit areaWidth,
                                                        LayoutSize viewportSize) noexcept
  {
    EnterAlone(item, areaWidth, viewportSize);
    const auto sides = [&](LayoutUnit width)
    {
      const auto edges = GridItemEdges(item, width);
      return std::array {edges.Margin.Left,  edges.Margin.Right, edges.Border.Left,
                         edges.Border.Right, edges.Padding.Left, edges.Padding.Right};
    };
    return {BorderBoxIntrinsicWidths(item), sides(0_lu), sides(areaWidth)};
  }

  Maybe<BoxLayout::GridRowLayout> BoxLayout::LayOutGridRowAlone(const ElementBox &item,
                                                                const KeptLayout::GridPlace &place,
                                                                BoxFragment &grid, BoxFragment &itemFragment,
                                                                LayoutSize viewportSize) noexcept
  {
    const auto &container = item.Parent();
    const auto contentWidth = grid.ContentBoxRect.Width();
    EnterAlone(item, contentWidth, viewportSize);
    auto floats = CreateBlockLayoutFloats(BlockFormattingContextRootOf(container));

    struct RowItem
    {
      const ElementBox *Box;
      BoxFragment *Fragment;
      LayoutRect Area;
    };

    List<RowItem> items {{&item, &itemFragment, place.Area}};
    for (auto &child : grid.Children)
    {
      if (&child == &itemFragment)
      {
        continue;
      }
      const auto &box = Downcast<ElementBox>(*child.GeneratingBox);
      const auto *kept = box.ExistingKeptLayout();
      if (!kept || !kept->PlaceInGrid)
      {
        return null;
      }
      if (kept->PlaceInGrid->Row == place.Row)
      {
        if (!child.HoldsOnlyFlow || child.SVG || painting::IsLayerFragment(child))
        {
          return null;
        }
        items.push_back({&box, &child, kept->PlaceInGrid->Area});
      }
    }
    auto result = GridRowLayout {};
    for (const auto &[box, fragment, area] : items)
    {
      if (!KeepsItsLayout(*box) || WidthsMayDependOnHeight(*box) || IsAlignedByBaseline(container, *box))
      {
        return null;
      }
      const auto laidOut = LayOutGridItem(container, *box, area.Width(), null, *floats, true);
      const auto margin = GridItemEdges(*box, area.Width()).Margin;
      result.Height =
        std::max(result.Height, laidOut.Fragment.BorderBoxRect.Height() + margin.Top + margin.Bottom);
    }
    for (const auto &[box, fragment, lastArea] : items)
    {
      auto area = lastArea;
      area.SetHeight(result.Height);
      auto laidOut = LayOutGridItem(container, *box, area.Width(), area.Height(), *floats);
      (void)PlaceGridItem(container, *box, laidOut, GridItemEdges(*box, area.Width()).Margin, area,
                          grid.ContentBoxRect.Location(), contentWidth, {}, {});
      RecordMargins(laidOut.Fragment);
      ConvertBlockLayoutFragmentToPhysical(laidOut.Fragment, container.Style().GetWritingMode());
      painting::RecordPaintedBounds(laidOut.Fragment);
      const auto &placed = laidOut.Fragment;
      if (box == &item && (!placed.HoldsOnlyFlow || placed.SVG || painting::IsLayerFragment(placed)))
      {
        // Nothing has been taken from the others yet.
        return null;
      }
      box->EnsureKeptLayout().PlaceInGrid = KeptLayout::GridPlace {place.Row, area};
      result.Items.push_back({fragment, krys::move(laidOut.Fragment)});
      if (result.Height == lastArea.Height())
      {
        // The others are as they were.
        break;
      }
    }
    return result;
  }

  BoxLayout::FlexContentLayout BoxLayout::LayoutGridItems(const ElementBox &container, LayoutUnit width,
                                                          Maybe<LayoutUnit> definiteHeight,
                                                          Maybe<LayoutUnit> minHeight,
                                                          Maybe<LayoutUnit> maxHeight,
                                                          LayoutPoint contentOrigin, PlacedFloats &floats,
                                                          BoxFragment &fragment) noexcept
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
    auto grid = AdoptRef(*new GridFragment);
    auto recordAxis =
      [&](GridAxisFragment &axis, const GridAxisLayout &laidOut, css::GridTrackSizingDirection direction)
    {
      axis = {laidOut.Sizes, laidOut.ExplicitStart, laidOut.AutoRepeatCount,
              IsGridSubgrid(container, direction)};
    };
    recordAxis(grid->Columns, tracks.Columns, css::GridTrackSizingDirection::Columns);
    recordAxis(grid->Rows, tracks.Rows, css::GridTrackSizingDirection::Rows);
    fragment.Grid = krys::move(grid);
    _alignmentStartOverflows.insert_or_assign(&container,
                                              LayoutSize(std::max(0_lu, -tracks.Columns.Positions.front()),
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
    // Where rows are only as high as their highest item, one can be laid out again by itself.
    const auto writingMode = style.GetWritingMode();
    const auto keepsPlaces =
      !definiteHeight && !tracks.MasonryAxis && !PaginatingColumns(container) && tracks.OutOfFlowItems.empty()
      && style.GridTemplateRows().IsNone() && style.GridAutoRows() == css::computed::InitialGridAutoRows()
      && !IsGridSubgrid(container, css::GridTrackSizingDirection::Columns) && writingMode.IsHorizontal()
      && !writingMode.IsBlockFlipped() && style.MarginTrim().IsNone()
      && FlexGap(style.RowGap(), 0_lu, style) == FlexGap(style.RowGap(), 1'000_lu, style)
      && std::ranges::all_of(tracks.Items,
                             [&](const GridPlacedItem &item)
                             {
                               return item.Area.Rows.EndLine() == item.Area.Rows.StartLine() + 1
                                      && !IsAlignedByBaseline(container, *item.Box);
                             });
    auto masonryRows = tracks.MasonryAxis == css::GridTrackSizingDirection::Rows;
    auto masonryColumns = tracks.MasonryAxis == css::GridTrackSizingDirection::Columns;
    for (const auto &[item, area, alignGroupAscent, justifyGroupAscent, alignShim, justifyShim,
                      masonryOffset] : tracks.Items)
    {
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

      const auto placed = PlaceGridItem(
        container, *item, laidOut, margin, LayoutRect(columnStart, rowStart, areaWidth, areaHeight),
        contentOrigin, width, {justifyGroupAscent, justifyShim}, {alignGroupAscent, alignShim});
      if (keepsPlaces)
      {
        item->EnsureKeptLayout().PlaceInGrid = KeptLayout::GridPlace {
          area.Rows.StartLine(), LayoutRect(columnStart, rowStart, areaWidth, areaHeight)};
      }
      else if (auto *kept = item->ExistingKeptLayout())
      {
        kept->PlaceInGrid = null;
      }
      const auto &location = placed.Location;
      result.ItemsBottom = std::max(result.ItemsBottom, location.Y() + size.Height() + placed.MarginBottom);
      auto columnAxisAlignment = GridItemAlignment(container, *item, false).Position();
      baselineItems.push_back({area,
                               (columnAxisAlignment == css::used::SelfPosition::Baseline
                                || columnAxisAlignment == css::used::SelfPosition::LastBaseline)
                                 && !placed.HasAutoMarginsDown,
                               columnAxisAlignment, location.Y(), size.Height(), laidOut.FirstBaseline,
                               laidOut.LastBaseline});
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
      // The areas of absolutely positioned boxes go where the columns have their first rows, as high as
      // they were.
      for (const auto &outOfFlow : tracks.OutOfFlowItems)
      {
        auto &area = _gridOutOfFlowAreas.find(outOfFlow.Box)->second.Item;
        for (size_t index = 0; index < rows.size() && !columns->Flow.IsRestarting(); ++index)
        {
          auto top = unbrokenRows[index].Top - contentOrigin.Y();
          if (outOfFlow.RowStart == top)
          {
            area.RowStart = rows[index].Top - contentOrigin.Y();
            if (outOfFlow.RowEnd)
            {
              area.RowEnd = *outOfFlow.RowEnd + rows[index].Top - unbrokenRows[index].Top;
            }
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
      auto baselineOf = [&](const GridBaselineItem *item, const Maybe<LayoutUnit> &own) -> Maybe<LayoutUnit>
      {
        if (!item)
        {
          return null;
        }
        return LayoutUnit(item->Top.ToInt()) + own.value_or(SynthesizedItemBaseline(container, item->Height));
      };
      const auto *firstItem = baselineItemOf(true);
      const auto *lastItem = baselineItemOf(false);
      result.FirstBaseline = baselineOf(firstItem, firstItem ? firstItem->FirstBaseline : null);
      result.LastBaseline = baselineOf(lastItem, lastItem ? lastItem->LastBaseline : null);
    }
    return result;
  }
}
