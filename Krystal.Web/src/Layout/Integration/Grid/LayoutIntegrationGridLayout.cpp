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

#include "Krystal.Web/Layout/Integration/Grid/LayoutIntegrationGridLayout.hpp"
#include "Krystal.Web/Css/Align/Used/SelfAlignment.hpp"
#include "Krystal.Web/Css/Align/Used/SelfPosition.hpp"
#include "Krystal.Web/Css/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Contain/Used/Contain.hpp"
#include "Krystal.Web/Css/Overflow/Computed/OverflowQueries.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Grid/GridFormattingContext.hpp"
#include "Krystal.Web/Layout/Integration/LayoutIntegrationBoxGeometryUpdater.hpp"
#include "Krystal.Web/Layout/Integration/LayoutIntegrationBoxTreeUpdater.hpp"
#include "Krystal.Web/Layout/LayoutTree/FormattingContextBoxIterator.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutBoxGeometry.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutElementBox.hpp"
#include "Krystal.Web/Rendering/Grid/Grid.hpp"
#include "Krystal.Web/Rendering/Iterators/OrderIterator.hpp"
#include "Krystal.Web/Rendering/Iterators/RenderChildIterator.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"

namespace krys::web::layout_integration
{
  namespace
  {
    KRYS_NODISCARD bool IsSupportedTrackList(const css::computed::GridTemplateList &gridTemplateList) noexcept
    {
      if (gridTemplateList.Tracks.empty())
      {
        return false;
      }

      for (const auto &trackListEntry : gridTemplateList.Tracks)
      {
        auto isSupported = SwitchOn(
          trackListEntry,
          [](const css::computed::GridTrackSize &trackSize)
          {
            // Since a GridTrackSize type of Breadth sets the MinTrackBreadth and
            // MaxTrackBreadth to the same value we only need to check one.
            return trackSize.IsBreadth() && trackSize.MinTrackBreadth().IsLength()
                   && trackSize.MinTrackBreadth().Length().IsFixed();
          },
          [](const List<CSSOMString> &names) { return names.empty(); },
          [](const css::computed::GridTrackEntryRepeat &) { return false; },
          [](const css::computed::GridTrackEntryAutoRepeat &) { return false; },
          [](const css::computed::GridTrackEntrySubgrid &) { return false; });
        if (!isSupported)
        {
          return false;
        }
      }
      return true;
    }

    KRYS_NODISCARD bool IsSupportedLine(const css::computed::GridPosition &position,
                                        size_t linesCount) noexcept
    {
      return position.IsExplicit() && position.NamedGridLine().empty() && position.ExplicitPosition() > 0
             && position.ExplicitPosition() <= static_cast<int>(linesCount);
    }

    // Only items that are placed at explicit unnamed lines of the explicit grid and span a single track are
    // supported.
    KRYS_NODISCARD bool IsSupportedPlacement(const css::computed::GridPosition &start,
                                             const css::computed::GridPosition &end,
                                             size_t linesCount) noexcept
    {
      if (!IsSupportedLine(start, linesCount) || !IsSupportedLine(end, linesCount))
      {
        return false;
      }
      return std::abs(end.ExplicitPosition() - start.ExplicitPosition()) == 1;
    }

    // Items have a fixed size in both axes, so these all place the item at the start of its grid area.
    KRYS_NODISCARD bool IsSupportedSelfAlignment(const css::used::SelfAlignment &alignment) noexcept
    {
      switch (alignment.Position())
      {
        case css::used::SelfPosition::Start:
        case css::used::SelfPosition::Normal:
        case css::used::SelfPosition::Stretch: return true;
        default:                               return false;
      }
    }

    KRYS_NODISCARD layout::GridLayoutConstraints
      ConstraintsForGridContent(const layout::ElementBox &gridContainer) noexcept
    {
      auto &gridContainerRenderer = Downcast<RenderGrid>(*gridContainer.RendererForIntegration());

      auto availableInlineSpace = [&]
      {
        if (auto overridingWidth = gridContainerRenderer.OverridingBorderBoxLogicalWidth())
        {
          return gridContainerRenderer.ContentBoxLogicalWidth(*overridingWidth);
        }
        return gridContainerRenderer.ContentBoxLogicalWidth();
      }();
      auto availableBlockSpace = gridContainerRenderer.AvailableLogicalHeightForContentBox();

      return {availableInlineSpace, availableBlockSpace};
    }
  }

  GridLayout::GridLayout(RenderGrid &renderGrid) noexcept
      : _gridBox(ShareCheckedPtr(BoxTreeUpdater {renderGrid}.Build().get())),
        _layoutState(CreateWeakPtr(&renderGrid.View().GetLayoutState()))
  {
  }

  GridLayout::~GridLayout() noexcept
  {
    auto &renderer = GridBoxRenderer();
    _gridBox = nullptr;

    BoxTreeUpdater {renderer}.TearDown();
  }

  bool GridLayout::CanUseFor(const RenderGrid &renderGrid) noexcept
  {
    const auto &renderGridStyle = renderGrid.Style();

    if (!renderGridStyle.Width().IsFixed() || !renderGridStyle.Height().IsFixed())
    {
      return false;
    }

    if (renderGridStyle.Display() != css::computed::Display::Grid)
    {
      // An inline grid needs a baseline.
      return false;
    }

    if (!renderGridStyle.GetWritingMode().IsHorizontal())
    {
      return false;
    }

    if (!renderGridStyle.MarginTrim().IsNone())
    {
      return false;
    }

    if (!css::computed::IsOverflowVisible(renderGridStyle))
    {
      return false;
    }

    if (!renderGrid.FirstInFlowChild())
    {
      return false;
    }

    // Only grid-auto-flow: row and row dense are supported.
    if (renderGridStyle.GridAutoFlow().IsColumn())
    {
      return false;
    }

    // Only fixed-length gaps are supported.
    for (const auto *gap : {&renderGridStyle.RowGap(), &renderGridStyle.ColumnGap()})
    {
      if (!gap->IsNormal() && !gap->TryFixed())
      {
        return false;
      }
    }

    if (renderGrid.IsOutOfFlowPositioned())
    {
      return false;
    }

    if (!renderGridStyle.GridTemplateAreas().IsNone())
    {
      return false;
    }

    const auto &gridTemplateColumns = renderGridStyle.GridTemplateColumns();
    const auto &gridTemplateRows = renderGridStyle.GridTemplateRows();
    if (!IsSupportedTrackList(gridTemplateColumns) || !IsSupportedTrackList(gridTemplateRows))
    {
      return false;
    }

    if (css::used::Contain(renderGridStyle).contains(css::computed::ContainValue::Size))
    {
      return false;
    }

    auto linesFromGridTemplateColumnsCount = gridTemplateColumns.Sizes.size() + 1;
    auto linesFromGridTemplateRowsCount = gridTemplateRows.Sizes.size() + 1;
    for (const auto &gridItem : ChildrenOfType<RenderBox>(renderGrid))
    {
      if (!gridItem.IsRenderBlockFlow())
      {
        return false;
      }

      const auto &gridItemStyle = gridItem.Style();

      if (!gridItemStyle.Width().IsFixed() || !gridItemStyle.Height().IsFixed())
      {
        return false;
      }

      if (auto fixedMinWidth = gridItemStyle.MinWidth().TryFixed();
          fixedMinWidth && fixedMinWidth->UnresolvedValue())
      {
        return false;
      }

      if (!gridItemStyle.MaxWidth().IsNone())
      {
        return false;
      }

      if (auto fixedMinHeight = gridItemStyle.MinHeight().TryFixed();
          fixedMinHeight && fixedMinHeight->UnresolvedValue())
      {
        return false;
      }

      if (!gridItemStyle.MaxHeight().IsNone())
      {
        return false;
      }

      if (css::computed::HasBorder(gridItemStyle))
      {
        return false;
      }

      if (gridItemStyle.GetPaddingBox()->AnyOf([](const auto &paddingEdge)
                                               { return !paddingEdge.IsPossiblyZero(); }))
      {
        return false;
      }

      if (gridItemStyle.GetMarginBox()->AnyOf([](const auto &marginEdge)
                                              { return !marginEdge.IsPossiblyZero(); }))
      {
        return false;
      }

      // Normal and legacy (justify-items' initial value) behave as normal for grid items.
      auto normal = css::used::SelfAlignment {css::used::SelfPosition::Normal};
      auto usedJustifySelf = css::ToUsed<css::used::SelfAlignment>(
        gridItemStyle.JustifySelf(), renderGridStyle.JustifyItems(), normal,
        css::used::SelfAlignmentContext {LogicalBoxAxis::Inline, renderGridStyle.GetWritingMode(),
                                         gridItemStyle.GetWritingMode()});
      if (!IsSupportedSelfAlignment(usedJustifySelf))
      {
        return false;
      }

      auto usedAlignSelf = css::ToUsed<css::used::SelfAlignment>(
        gridItemStyle.AlignSelf(), renderGridStyle.AlignItems(), normal,
        css::used::SelfAlignmentContext {LogicalBoxAxis::Block, renderGridStyle.GetWritingMode(),
                                         gridItemStyle.GetWritingMode()});
      if (!IsSupportedSelfAlignment(usedAlignSelf))
      {
        return false;
      }

      if (!IsSupportedPlacement(gridItemStyle.GridItemColumnStart(), gridItemStyle.GridItemColumnEnd(),
                                linesFromGridTemplateColumnsCount))
      {
        return false;
      }

      if (!IsSupportedPlacement(gridItemStyle.GridItemRowStart(), gridItemStyle.GridItemRowEnd(),
                                linesFromGridTemplateRowsCount))
      {
        return false;
      }

      if (gridItemStyle.GetWritingMode().IsVertical())
      {
        return false;
      }

      if (gridItem.IsOutOfFlowPositioned())
      {
        return false;
      }

      if (gridItemStyle.AspectRatio().HasRatio())
      {
        return false;
      }

      if (!css::computed::IsOverflowVisible(gridItemStyle))
      {
        return false;
      }

      if (css::used::Contain(gridItemStyle).contains(css::computed::ContainValue::Size))
      {
        return false;
      }
    }
    return true;
  }

  void GridLayout::UpdateFormattingContextGeometries() noexcept
  {
    auto boxGeometryUpdater = BoxGeometryUpdater {GetLayoutState(), GridBox()};
    boxGeometryUpdater.SetFormattingContextRootGeometry(
      GridBoxRenderer().ContainingBlock()->ContentBoxLogicalWidth());
    boxGeometryUpdater.SetFormattingContextContentGeometry(
      GetLayoutState().GeometryForBox(GridBox()).ContentBoxWidth(), {});
  }

  void GridLayout::UpdateGridItemRenderers() noexcept
  {
    for (auto &layoutBox : layout::FormattingContextBoxes(GridBox()))
    {
      auto &renderer = Downcast<RenderBox>(*layoutBox.RendererForIntegration());
      const auto &gridItemGeometry = GetLayoutState().GeometryForBox(layoutBox);
      auto borderBoxRect = layout::BoxGeometry::BorderBoxRect(gridItemGeometry);

      renderer.SetLocation(borderBoxRect.TopLeft());
      renderer.SetWidth(borderBoxRect.Width());
      renderer.SetHeight(borderBoxRect.Height());

      renderer.SetMarginBefore(gridItemGeometry.MarginBefore());
      renderer.SetMarginAfter(gridItemGeometry.MarginAfter());
      renderer.SetMarginStart(gridItemGeometry.MarginStart());
      renderer.SetMarginEnd(gridItemGeometry.MarginEnd());
    }
  }

  void GridLayout::UpdateFormattingContextRootRenderer() noexcept
  {
    auto &currentGrid = GridBoxRenderer().CurrentGrid();
    currentGrid.SetNeedsItemsPlacement(false);
    OrderIteratorPopulator orderIteratorPopulator(currentGrid.GetOrderIterator());

    for (auto &layoutBox : layout::FormattingContextBoxes(GridBox()))
    {
      orderIteratorPopulator.CollectChild(Downcast<RenderBox>(*layoutBox.RendererForIntegration()));
    }
  }

  void GridLayout::Layout() noexcept
  {
    layout::GridFormattingContext {GridBox(), GetLayoutState()}.Layout(ConstraintsForGridContent(GridBox()));
    UpdateGridItemRenderers();
    UpdateFormattingContextRootRenderer();
  }

  const RenderGrid &GridLayout::GridBoxRenderer() const noexcept
  {
    return Downcast<RenderGrid>(*_gridBox->RendererForIntegration());
  }

  RenderGrid &GridLayout::GridBoxRenderer() noexcept
  {
    return Downcast<RenderGrid>(*_gridBox->RendererForIntegration());
  }
}
