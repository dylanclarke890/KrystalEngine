#pragma once

#include "Krystal.Web/BoxLayout/BoxLayout-Inlines.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextAreaElement.hpp"

#include <algorithm>

namespace krys::web::layout
{
  /// @brief The sizes grid track sizing asks of a grid container's items, and the items of the subgrids
  /// in it, from their layout here.
  class BoxLayout::GridMeasurer final : public GridItemMeasurer
  {
  private:
    BoxLayout &_layout;
    PlacedFloats &_floats;
    /// The widths of the items in orthogonal flows, with the row area heights they were laid out in.
    HashMap<const ElementBox *, List<Pair<Maybe<LayoutUnit>, LayoutUnit>>> _orthogonalWidths;

  public:
    GridMeasurer(BoxLayout &layout, PlacedFloats &floats) noexcept : _layout(layout), _floats(floats)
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
      return BoxLayout::WidthsMayDependOnHeight(item);
    }

    KRYS_NODISCARD Maybe<GridItemWidths> OrthogonalPreferredWidths(const ElementBox &item) noexcept override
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
      auto laidOut = _layout.LayOutGridItem(item.Parent(), item, areaWidth, areaHeight, _floats, true);
      auto size = laidOut.Fragment.BorderBoxRect.Size();
      return {size.Width(),
              size.Height(),
              laidOut.FirstBaseline,
              laidOut.LastBaseline,
              laidOut.FirstBaselineAcross,
              laidOut.LastBaselineAcross};
    }

    KRYS_NODISCARD Maybe<LayoutUnit> SettledHeight(const ElementBox &item,
                                                   LayoutUnit areaWidth) noexcept override
    {
      const auto &style = item.Style();
      if (!BoxLayout::HasSettledHeight(item) || item.IsReplacedBox() || item.IsTableBox() || item.IsFieldset()
          || item.IsScrollContainer() || item.IsMathBox() || style.AspectRatio().HasRatio()
          || BlockLayoutIsOrthogonal(item))
      {
        return null;
      }
      const auto borderAndPadding = ResolveBlockLayoutBoxEdges(item, areaWidth).VerticalBorderAndPadding();
      const auto content = [&](const auto &size)
      {
        return BlockLayoutContentSize(size, null, borderAndPadding, style);
      };
      return BlockLayoutClamp(*content(style.LogicalHeight()), content(style.LogicalMinHeight()),
                              content(style.LogicalMaxHeight()))
             + borderAndPadding;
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
        auto laidOut = _layout.LayOutGridItem(item.Parent(), item, areaWidth, null, _floats, true);
        edges.Scrollbar = BlockLayoutEdgesOnFlowSides(item, _layout.ScrollbarSpace(item));
        return FlowContentHeight(item, laidOut, edges) + edges.VerticalBorderAndPadding();
      }
      // A percentage and `stretch` have nothing to resolve against.
      auto borderAndPadding = edges.VerticalBorderAndPadding();
      auto content = BlockLayoutContentSize(BlockLayoutFlowMinHeight(item), null, borderAndPadding, style);
      return content ? *content + borderAndPadding : 0_lu;
    }
  };
}
