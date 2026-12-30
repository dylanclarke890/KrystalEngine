/*
 * Copyright (C) 2011, 2022 Apple Inc. All rights reserved.
 * Copyright (C) 2013-2017 Igalia S.L.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/BoxLayout/Grid/GridArea.hpp"
#include "Krystal.Web/CSS/Grid/GridPositionsResolver.hpp"
#include "Krystal.Web/CSS/Grid/GridTrackSizingDirection.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"

namespace krys::web::css::used
{
  class SelfAlignment;
  enum class SelfPosition : uint8;
}

namespace krys::web::layout
{
  class ElementBox;

  /// @brief Whether @p box is a subgrid in @p direction: a grid with `subgrid` tracks there, in a grid
  /// container, that doesn't establish an independent formatting context. The axis is its own.
  /// @see https://drafts.csswg.org/css-grid-2/#subgrid-listing
  KRYS_NODISCARD bool IsGridSubgrid(const ElementBox &box, css::GridTrackSizingDirection direction) noexcept;

  /// @brief Whether @p box lays its items out by masonry in @p direction: a `grid-lanes` container's rows,
  /// or its columns if it flows by columns; or a subgrid's in its parent's masonry axis.
  /// @see https://drafts.csswg.org/css-grid-3/#grid-lanes-model
  KRYS_NODISCARD bool IsGridMasonry(const ElementBox &box, css::GridTrackSizingDirection direction) noexcept;

  /// @brief @p item's used `justify-self` for the @p alignmentContext columns, or its `align-self` for
  /// rows: a non-replaced item's normal alignment stretches it, a replaced one's puts it at the start, as the
  /// render tree has it.
  /// @see https://drafts.csswg.org/css-align-3/#justify-grid
  KRYS_NODISCARD css::used::SelfAlignment
    GridItemSelfAlignment(const ElementBox &container, const ElementBox &item,
                          css::GridTrackSizingDirection alignmentContext) noexcept;

  /// @brief A grid item as laid out in a grid area: its border box's size and its baselines from its top.
  struct GridLaidOutItem
  {
    LayoutUnit Width;
    LayoutUnit Height;
    Maybe<LayoutUnit> FirstBaseline;
    Maybe<LayoutUnit> LastBaseline;

    /// @brief Those of an item in an orthogonal flow, whose lines run down its columns, from its line-left.
    Maybe<LayoutUnit> FirstBaselineAcross;
    Maybe<LayoutUnit> LastBaselineAcross;
  };

  /// @brief Where a grid item aligned by its baseline has that along an axis of the grid.
  struct GridItemBaseline
  {
    /// @brief Whether it's measured from the item's end there, and its group aligned at the area's end.
    bool IsFromEnd {false};

    /// @brief How far it is from that edge of its margin box.
    LayoutUnit Ascent;
  };

  /// @brief The first or last baseline (@p preference) of @p item, laid out as @p laidOut, that its
  /// alignment in the @p alignmentContext tracks of @p container goes by: its own, where its lines run along
  /// the tracks, or one synthesized from its border box. Its margins along the tracks' axis are
  /// @p marginStart and @p marginEnd.
  /// @see https://drafts.csswg.org/css-align-3/#synthesize-baseline
  /// @see https://drafts.csswg.org/css-align-3/#baseline-sharing-group
  KRYS_NODISCARD GridItemBaseline GridItemBaselineIn(const ElementBox &container, const ElementBox &item,
                                                     css::GridTrackSizingDirection alignmentContext,
                                                     css::used::SelfPosition preference,
                                                     const GridLaidOutItem &laidOut, LayoutUnit marginStart,
                                                     LayoutUnit marginEnd) noexcept;

  /// @brief Whether @p item's start side along the axis of @p container's tracks in @p direction is the
  /// container's, in the item's own writing mode.
  KRYS_NODISCARD bool GridItemStartsWithGrid(const ElementBox &container, const ElementBox &item,
                                             css::GridTrackSizingDirection direction) noexcept;

  /// @brief A grid item's minimum and maximum content widths, of its border box.
  struct GridItemWidths
  {
    LayoutUnit Minimum;
    LayoutUnit Maximum;
  };

  /// @brief A grid container's content box sizes from its style, where they're definite.
  struct GridContentSizes
  {
    Maybe<LayoutUnit> Width;
    Maybe<LayoutUnit> MinWidth;
    Maybe<LayoutUnit> MaxWidth;
    Maybe<LayoutUnit> Height;
    Maybe<LayoutUnit> MinHeight;
    Maybe<LayoutUnit> MaxHeight;
  };

  /// @brief Which of a grid item's margins its container's `margin-trim` trims, by physical side.
  /// @see https://drafts.csswg.org/css-box-4/#margin-trim-grid
  struct GridItemTrimmedMargins
  {
    bool Top {false};
    bool Right {false};
    bool Bottom {false};
    bool Left {false};
  };

  /// @brief What a subgrid takes from its parent grid, which keeps it current as it sizes its tracks.
  /// @see https://drafts.csswg.org/css-grid-2/#subgrids
  struct GridSubgridParent
  {
    /// @brief The parent grid's placement, whose lines the subgrid's line names inherit.
    css::GridPlacementContainer Placement;
    /// @brief The subgrid's grid area in the parent, between translated lines.
    GridArea Area;
    /// @brief The sizes of the parent's tracks so far in each axis, none before they're sized.
    List<LayoutUnit> ColumnSizes;
    List<LayoutUnit> RowSizes;
    /// @brief The parent's gaps.
    LayoutUnit ColumnGap;
    LayoutUnit RowGap;
    /// @brief How far the items in it, and in subgrids in it, that share a baseline across the parent's
    /// tracks move for it from the edge they're aligned at, along the subgrid's own columns and rows.
    HashMap<const ElementBox *, LayoutUnit> ColumnBaselineShims;
    HashMap<const ElementBox *, LayoutUnit> RowBaselineShims;

    friend bool operator==(const GridSubgridParent &, const GridSubgridParent &) noexcept = default;
  };

  /// @brief A grid container's size containment, and the explicit intrinsic sizes it gives its content along
  /// its inline and block axes.
  /// @see https://drafts.csswg.org/css-contain-2/#size-containment
  struct GridSizeContainment
  {
    bool Size {false};
    bool InlineSize {false};
    Maybe<LayoutUnit> Width;
    Maybe<LayoutUnit> Height;
  };

  /// @brief What grid track sizing asks of the layout that lays a grid container's items out: their sizes,
  /// as the render tree measures them for its grids.
  class GridItemMeasurer
  {
  public:
    virtual ~GridItemMeasurer() noexcept = default;

    /// @brief @p item's minimum and maximum content widths, with its width, min width and max width
    /// applied, as the render tree's preferred widths; in a row area @p rowAreaHeight high if that's known,
    /// which it may take them from.
    KRYS_NODISCARD virtual GridItemWidths PreferredWidths(const ElementBox &item,
                                                          Maybe<LayoutUnit> rowAreaHeight) noexcept = 0;

    /// @brief Whether @p item's widths may depend on how high its row area is.
    KRYS_NODISCARD virtual bool WidthsMayDependOnHeight(const ElementBox &item) noexcept = 0;

    /// @brief For @p item in an orthogonal flow, its minimum and maximum content widths along its own inline
    /// axis, the grid's block axis, as `PreferredWidths` gives them along the grid's; null for any other
    /// item.
    /// @see https://drafts.csswg.org/css-writing-modes-4/#orthogonal-flows
    KRYS_NODISCARD virtual Maybe<GridItemWidths>
      OrthogonalPreferredWidths(const ElementBox &item) noexcept = 0;

    /// @brief For @p item in an orthogonal flow, its border box's width laid out in a row area
    /// @p rowAreaHeight high if that's known, or else where its height isn't; null for any other item.
    KRYS_NODISCARD virtual Maybe<LayoutUnit> OrthogonalWidth(const ElementBox &item,
                                                             Maybe<LayoutUnit> rowAreaHeight) noexcept = 0;

    /// @brief Tells the layout which of @p item's margins `margin-trim` trims, once it's placed, before
    /// anything is measured.
    virtual void TrimMargins(const ElementBox &item, GridItemTrimmedMargins trimmed) noexcept = 0;

    /// @brief @p item laid out in a grid area @p areaWidth wide, and @p areaHeight high if that's known; or
    /// else with percentage heights in it unresolved.
    KRYS_NODISCARD virtual GridLaidOutItem LaidOut(const ElementBox &item, LayoutUnit areaWidth,
                                                   Maybe<LayoutUnit> areaHeight) noexcept = 0;

    /// @brief How high @p item's border box is in a grid area @p areaWidth wide, if its style alone says so.
    KRYS_NODISCARD virtual Maybe<LayoutUnit> SettledHeight(const ElementBox &item,
                                                           LayoutUnit areaWidth) noexcept = 0;

    /// @brief @p item's margins in @p direction that aren't auto, with percentages of @p areaWidth.
    KRYS_NODISCARD virtual LayoutUnit Margins(const ElementBox &item, css::GridTrackSizingDirection direction,
                                              LayoutUnit areaWidth) noexcept = 0;

    /// @brief @p item's margin at the start of @p direction, the grid's inline start for columns, with
    /// percentages of @p areaWidth, or 0 if it's auto.
    KRYS_NODISCARD virtual LayoutUnit StartMargin(const ElementBox &item,
                                                  css::GridTrackSizingDirection direction,
                                                  LayoutUnit areaWidth) noexcept = 0;

    /// @brief @p item's margin, border and padding on each side in @p direction, left and right or top and
    /// bottom, with percentages of @p areaWidth.
    KRYS_NODISCARD virtual Pair<LayoutUnit, LayoutUnit>
      MarginBorderAndPadding(const ElementBox &item, css::GridTrackSizingDirection direction,
                             LayoutUnit areaWidth) noexcept = 0;

    /// @brief @p grid's content box sizes from its style, with percentages of its width of @p areaWidth if
    /// that's known, and of its height unresolved.
    KRYS_NODISCARD virtual GridContentSizes ContentSizes(const ElementBox &grid,
                                                         Maybe<LayoutUnit> areaWidth) noexcept = 0;

    /// @brief What @p subgrid, an item of the grid being sized, takes from it: kept for as long as the
    /// layout, for when it lays the subgrid out.
    KRYS_NODISCARD virtual GridSubgridParent &SubgridParent(const ElementBox &subgrid) noexcept = 0;

    /// @brief @p item's borders and padding in @p direction, with percentages of @p areaWidth.
    KRYS_NODISCARD virtual LayoutUnit BorderAndPadding(const ElementBox &item,
                                                       css::GridTrackSizingDirection direction,
                                                       LayoutUnit areaWidth) noexcept = 0;

    /// @brief @p grid's size containment.
    KRYS_NODISCARD virtual GridSizeContainment SizeContainment(const ElementBox &grid) noexcept = 0;

    /// @brief @p item's min width, as a border box, with percentages of @p areaWidth; or its min height after
    /// it's laid out in a grid area @p areaWidth wide, with percentages unresolved.
    KRYS_NODISCARD virtual LayoutUnit MinSize(const ElementBox &item, css::GridTrackSizingDirection direction,
                                              LayoutUnit areaWidth) noexcept = 0;
  };

  /// @brief A grid item and the grid area it's placed in, between translated lines.
  struct GridPlacedItem
  {
    const ElementBox *Box;
    GridArea Area;
    /// @brief If it's aligned by its baseline in its column with others, the largest ascent among them as
    /// track sizing measured them, or descent for `last baseline`.
    Maybe<LayoutUnit> AlignBaselineGroupAscent;
    /// @brief The same in its row, for `justify-self`.
    Maybe<LayoutUnit> JustifyBaselineGroupAscent;
    /// @brief In a subgrid, how far it moves for the baseline it shares across its parent's tracks instead.
    Maybe<LayoutUnit> AlignBaselineShim;
    Maybe<LayoutUnit> JustifyBaselineShim;
    /// @brief In a masonry container, how far along the masonry axis from the start of its track it goes,
    /// below the items before it there.
    LayoutUnit MasonryOffset;
  };

  /// @brief An absolutely positioned child's grid area, from the start of the content box in each axis: none
  /// where its line is auto or outside the grid, where the padding box's edge is instead.
  /// @see https://drafts.csswg.org/css-grid-2/#abspos-items
  struct GridOutOfFlowItem
  {
    const ElementBox *Box;
    Maybe<LayoutUnit> ColumnStart;
    Maybe<LayoutUnit> ColumnEnd;
    Maybe<LayoutUnit> RowStart;
    Maybe<LayoutUnit> RowEnd;
  };

  /// @brief A grid container's tracks as laid out along one axis.
  struct GridAxisLayout
  {
    /// @brief Each track's size.
    List<LayoutUnit> Sizes;
    /// @brief Whether each track's size is a length, whatever is in it.
    List<bool> AreFixed;
    /// @brief Each line's position from the start of the content box: each track's start, and the end of
    /// the last, with the gaps and content alignment's offsets between them.
    List<LayoutUnit> Positions;
    /// @brief The gap between tracks.
    LayoutUnit Gap;
    /// @brief The space content distribution puts between tracks, besides the gap.
    LayoutUnit DistributionOffset;
    /// @brief The empty `auto-fit` tracks, in order, which collapse with the gaps around them.
    List<uint32> CollapsedTracks;
    /// @brief How many tracks come before the explicit grid.
    uint32 ExplicitStart {0};
    /// @brief How many tracks `repeat(auto-fill)` or `repeat(auto-fit)` made.
    uint32 AutoRepeatCount {0};

    /// @brief Where @p span starts and ends: its first track's start and its last track's end.
    KRYS_NODISCARD Pair<LayoutUnit, LayoutUnit> AreaPosition(const GridSpan &span) const noexcept;

    /// @brief How long @p span is with the gaps and content distribution's space in it.
    KRYS_NODISCARD LayoutUnit AreaBreadth(const GridSpan &span) const noexcept;
  };

  /// @brief A grid container's tracks and items as laid out.
  struct GridTrackLayout
  {
    GridAxisLayout Columns;
    GridAxisLayout Rows;
    /// @brief Its content height: its rows' sizes and gaps, or its own height if that's definite.
    LayoutUnit ContentHeight;
    /// @brief Its in-flow items, in `order`-modified document order, and where they're placed.
    List<GridPlacedItem> Items;
    /// @brief Its absolutely positioned children's grid areas, for when it's their containing block.
    List<GridOutOfFlowItem> OutOfFlowItems;
    /// @brief Its masonry axis, in a masonry container, along which each item has its own extent, at its
    /// masonry offset from its track's start.
    Maybe<css::GridTrackSizingDirection> MasonryAxis;
  };

  /// @brief Places a grid container's items in its grid and sizes its tracks, as the render tree does.
  /// @see https://drafts.csswg.org/css-grid-2/#layout-algorithm
  class GridTrackSizer
  {
  public:
    /// @brief The grid's intrinsic widths: its columns' and gaps' when sized with no definite width, as
    /// many `auto-fill` or `auto-fit` columns as fit its content min width @p minWidth and max width
    /// @p maxWidth, and rows as fit its content height @p height if it's definite, or else @p minHeight and
    /// @p maxHeight. A subgrid gets @p subgridParent from its parent grid.
    KRYS_NODISCARD static GridItemWidths
      IntrinsicWidths(const ElementBox &container, GridItemMeasurer &measurer,
                      const GridSubgridParent *subgridParent, Maybe<LayoutUnit> minWidth,
                      Maybe<LayoutUnit> maxWidth, Maybe<LayoutUnit> height, Maybe<LayoutUnit> minHeight,
                      Maybe<LayoutUnit> maxHeight) noexcept;

    /// @brief Lays the grid's tracks out in a content box @p contentWidth wide and, if definite,
    /// @p contentHeight high, or else between @p minHeight and @p maxHeight. A subgrid gets @p subgridParent
    /// from its parent grid, whose tracks it takes in the axes it's a subgrid in.
    KRYS_NODISCARD static GridTrackLayout Layout(const ElementBox &container, GridItemMeasurer &measurer,
                                                 const GridSubgridParent *subgridParent,
                                                 LayoutUnit contentWidth, Maybe<LayoutUnit> contentHeight,
                                                 Maybe<LayoutUnit> minHeight,
                                                 Maybe<LayoutUnit> maxHeight) noexcept;
  };
}
