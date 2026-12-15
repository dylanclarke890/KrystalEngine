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

#include "Krystal.Web/Layout/FormattingContexts/Grid/GridFormattingContext.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Web/CSS/Align/Used/SelfAlignment.hpp"
#include "Krystal.Web/CSS/Align/Used/SelfPosition.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Layout/LayoutState.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutBoxGeometry.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutChildIterator.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutElementBox.hpp"
#include <algorithm>

namespace krys::web::layout
{
  GridFormattingContext::GridFormattingContext(const ElementBox &gridBox, LayoutState &layoutState) noexcept
      : _gridBox(gridBox), _globalLayoutState(layoutState), _integrationUtils(layoutState)
  {
  }

  UnplacedGridItems GridFormattingContext::ConstructUnplacedGridItems() const noexcept
  {
    struct GridItem
    {
      const ElementBox *LayoutBox;
      int Order;
    };

    List<GridItem> gridItems;
    for (const auto &gridItem : ChildrenOfType<ElementBox>(_gridBox))
    {
      if (gridItem.IsOutOfFlowPositioned())
      {
        continue;
      }

      gridItems.push_back({&gridItem, gridItem.Style().Order().Value});
    }

    std::ranges::stable_sort(gridItems, {}, &GridItem::Order);

    UnplacedGridItems unplacedGridItems;
    for (const auto &gridItem : gridItems)
    {
      const auto &gridItemStyle = gridItem.LayoutBox->Style();

      const auto &gridItemColumnStart = gridItemStyle.GridItemColumnStart();
      const auto &gridItemColumnEnd = gridItemStyle.GridItemColumnEnd();
      const auto &gridItemRowStart = gridItemStyle.GridItemRowStart();
      const auto &gridItemRowEnd = gridItemStyle.GridItemRowEnd();

      auto unplacedGridItem = UnplacedGridItem {*gridItem.LayoutBox, gridItemColumnStart, gridItemColumnEnd,
                                                gridItemRowStart, gridItemRowEnd};

      // Check if this item is fully explicitly positioned
      auto fullyExplicitlyPositionedItem = gridItemColumnStart.IsExplicit() && gridItemColumnEnd.IsExplicit()
                                           && gridItemRowStart.IsExplicit() && gridItemRowEnd.IsExplicit();

      // FIXME: support definite row/column positioning
      // We should place items with definite row or column positions
      // but currently we only support fully explicitly positioned items.
      // See: https://www.w3.org/TR/css-grid-1/#auto-placement-algo
      if (fullyExplicitlyPositionedItem)
      {
        unplacedGridItems.NonAutoPositionedItems.push_back(krys::move(unplacedGridItem));
      }
      else if (unplacedGridItem.HasDefiniteRowPosition())
      {
        unplacedGridItems.DefiniteRowPositionedItems.push_back(krys::move(unplacedGridItem));
      }
      else
      {
        unplacedGridItems.AutoPositionedItems.push_back(krys::move(unplacedGridItem));
      }
    }
    return unplacedGridItems;
  }

  void GridFormattingContext::Layout(GridLayoutConstraints layoutConstraints) noexcept
  {
    auto unplacedGridItems = ConstructUnplacedGridItems();
    auto [usedTrackSizes, gridItemRects] = GridLayout {*this}.Layout(layoutConstraints, unplacedGridItems);

    // Grid layout positions each item within its containing block which is the grid area.
    // Here we translate it to the coordinate space of the grid.
    auto mapGridItemLocationsToGrid = [&]
    {
      // Compute gap values for columns and rows.
      // For now, we handle fixed gaps only (not percentages or calc).
      const auto &gridStyle = Root().Style();

      auto columnGap =
        grid_layout_utils::ComputeGapValue(gridStyle.ColumnGap(), gridStyle.UsedZoomForLength());
      auto rowGap = grid_layout_utils::ComputeGapValue(gridStyle.RowGap(), gridStyle.UsedZoomForLength());

      for (auto &gridItemRect : gridItemRects)
      {
        const auto &lineNumbersForGridArea = gridItemRect.LineNumbersForGridArea;
        auto columnPosition = grid_layout_utils::ComputeGridLinePosition(
          lineNumbersForGridArea.ColumnStartLine, usedTrackSizes.ColumnSizes, columnGap);
        auto rowPosition = grid_layout_utils::ComputeGridLinePosition(lineNumbersForGridArea.RowStartLine,
                                                                      usedTrackSizes.RowSizes, rowGap);

        gridItemRect.BorderBoxRect.MoveBy({columnPosition, rowPosition});
      }
    };
    mapGridItemLocationsToGrid();
    SetGridItemGeometries(gridItemRects);
  }

  PlacedGridItems GridFormattingContext::ConstructPlacedGridItems(const GridAreas &gridAreas) const noexcept
  {
    PlacedGridItems placedGridItems;
    placedGridItems.reserve(gridAreas.size());
    for (const auto &[unplacedGridItem, gridAreaLines] : gridAreas)
    {
      const auto &gridItemStyle = unplacedGridItem.LayoutBox().Style();

      // Normal and legacy (justify-items' initial value) behave as normal for grid items.
      auto normal = css::used::SelfAlignment {css::used::SelfPosition::Normal};
      auto usedJustifySelf = [&]
      {
        return css::ToUsed<css::used::SelfAlignment>(
          gridItemStyle.JustifySelf(), Root().Style().JustifyItems(), normal,
          css::used::SelfAlignmentContext {LogicalBoxAxis::Inline, Root().Style().GetWritingMode(),
                                           gridItemStyle.GetWritingMode()});
      };

      auto usedAlignSelf = [&]
      {
        return css::ToUsed<css::used::SelfAlignment>(
          gridItemStyle.AlignSelf(), Root().Style().AlignItems(), normal,
          css::used::SelfAlignmentContext {LogicalBoxAxis::Block, Root().Style().GetWritingMode(),
                                           gridItemStyle.GetWritingMode()});
      };

      auto inlineAxisSizes = PlacedGridItem::ComputedSizes {
        gridItemStyle.Width(), gridItemStyle.MinWidth(), gridItemStyle.MaxWidth(), gridItemStyle.MarginLeft(),
        gridItemStyle.MarginRight()};

      auto blockAxisSizes = PlacedGridItem::ComputedSizes {
        gridItemStyle.Height(), gridItemStyle.MinHeight(), gridItemStyle.MaxHeight(),
        gridItemStyle.MarginTop(), gridItemStyle.MarginBottom()};

      placedGridItems.emplace_back(unplacedGridItem, gridAreaLines, inlineAxisSizes, blockAxisSizes,
                                   usedJustifySelf(), usedAlignSelf(), gridItemStyle.UsedZoomForLength());
    }
    return placedGridItems;
  }

  const BoxGeometry &GridFormattingContext::GeometryForGridItem(const ElementBox &layoutBox) const noexcept
  {
    krys_debug_assert(layoutBox.IsGridItem());
    return GetLayoutState().GeometryForBox(layoutBox);
  }

  BoxGeometry &GridFormattingContext::GeometryForGridItem(const ElementBox &layoutBox) noexcept
  {
    krys_debug_assert(layoutBox.IsGridItem());
    return _globalLayoutState.EnsureGeometryForBox(layoutBox);
  }

  void GridFormattingContext::SetGridItemGeometries(const GridItemRects &gridItemRects) noexcept
  {
    for (const auto &gridItemRect : gridItemRects)
    {
      auto &boxGeometry = GeometryForGridItem(*gridItemRect.LayoutBox);
      const auto &gridItemBorderBox = gridItemRect.BorderBoxRect;

      const auto &margins = gridItemRect.Margins;
      boxGeometry.SetHorizontalMargin({margins.Left(), margins.Right()});
      boxGeometry.SetVerticalMargin({margins.Top(), margins.Bottom()});

      boxGeometry.SetTopLeft(gridItemBorderBox.Location());
      auto contentBoxInlineSize = gridItemBorderBox.Width() - boxGeometry.HorizontalBorderAndPadding();
      auto contentBoxBlockSize = gridItemBorderBox.Height() - boxGeometry.VerticalBorderAndPadding();

      boxGeometry.SetContentBoxSize({contentBoxInlineSize, contentBoxBlockSize});
    }
  }
}
