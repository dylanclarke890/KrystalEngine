/*
 * Copyright (C) 2011, 2022 Apple Inc. All rights reserved.
 * Copyright (C) 2013-2017 Igalia S.L.
 * Copyright (C) 2024-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/BoxLayout/Grid/GridTrackSizer.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Web/BoxLayout/Block/FlowCoordinates.hpp"
#include "Krystal.Web/CSS/Align/Used/ContentAlignment.hpp"
#include "Krystal.Web/CSS/Align/Used/SelfAlignment.hpp"

#include "Krystal.Web/BoxLayout/Grid/GridTrack.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Contain/Used/Contain.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridTemplateList.hpp"
#include "Krystal.Web/CSS/Grid/GridPositionsResolver.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"
#include <algorithm>
#include <map>

namespace krys::web::layout
{
  using css::GridTrackSizingDirection;
  using namespace css::literals;

  namespace
  {
    /// @brief Where the track sizing algorithm is, as the render tree's grid moves through it: an item's
    /// grid area in the axis not being sized is estimated on the first pass over the columns.
    enum class GridSizerState : uint8
    {
      ColumnSizingFirstIteration,
      RowSizingFirstIteration,
      ColumnSizingSecondIteration,
      RowSizingSecondIteration,
    };

    /// @brief The steps of resolving intrinsic track sizes, each resolving a kind of base size or growth
    /// limit.
    /// @see https://drafts.csswg.org/css-grid-2/#algo-content
    enum class GridSizerPhase : uint8
    {
      ResolveIntrinsicMinimums,
      ResolveContentBasedMinimums,
      ResolveMaxContentMinimums,
      ResolveIntrinsicMaximums,
      ResolveMaxContentMaximums,
      MaximizeTracks,
    };

    /// @brief Where content alignment puts the first track, and the space it puts between tracks.
    struct GridSizerContentOffsets
    {
      LayoutUnit PositionOffset;
      LayoutUnit DistributionOffset;
    };

    /// @brief The contributions of items that a masonry container sizes its grid axis's tracks for.
    struct GridSizerMasonrySizes
    {
      LayoutUnit MinContent;
      LayoutUnit MaxContent;
      LayoutUnit Minimum;
    };

    /// @brief How a masonry container sizes its items along its masonry axis: as laid out, or at their
    /// minimum or maximum content widths for its intrinsic widths, along columns.
    enum class GridSizerMasonryPhase : uint8
    {
      Layout,
      MinContent,
      MaxContent,
    };

    /// @brief An item spanning tracks, ordered by how many; or in a masonry container, the largest
    /// contributions of the items that may be placed across them.
    struct GridSizerSpanningItem
    {
      const ElementBox *Box;
      GridSpan Span;
      Maybe<GridSizerMasonrySizes> MasonrySizes {};

      KRYS_NODISCARD bool operator<(const GridSizerSpanningItem &other) const noexcept
      {
        return Span.IntegerSpan() < other.Span.IntegerSpan();
      }
    };

    class GridSizerAlgorithm;

    /// @brief A subgrid between an item and the ancestor grid sizing it, and the item's area there, or that
    /// of the subgrid in it the item is in.
    struct GridSizerSubgridLink
    {
      const GridSizerAlgorithm *Sizer;
      GridArea Area;
    };

    /// @brief An item of a subgrid, or of a subgrid in that, as its ancestor grid sizes its tracks.
    struct GridSizerNestedItem
    {
      /// @brief The ancestor grid's item, a subgrid, it's in.
      const ElementBox *Subgrid {nullptr};
      /// @brief Its grid area between the ancestor's lines: in an axis not every subgrid between them is a
      /// subgrid in, the area of the outermost that isn't.
      GridArea Area;
      /// @brief Whether every subgrid between them is a subgrid in each axis, so its tracks are the
      /// ancestor's.
      bool InColumns {false};
      bool InRows {false};
      /// @brief The subgrids between, innermost first, which take of its area as extra margins.
      List<GridSizerSubgridLink> Subgrids;

      KRYS_NODISCARD bool In(GridTrackSizingDirection direction) const noexcept
      {
        return direction == GridTrackSizingDirection::Columns ? InColumns : InRows;
      }
    };

    /// @brief The axis of its own that @p item, in @p container, is a subgrid in along the @p direction one
    /// of
    /// @p container, if any.
    KRYS_NODISCARD Maybe<GridTrackSizingDirection>
      GridSubgridAxis(const ElementBox &container, const ElementBox &item,
                      GridTrackSizingDirection direction) noexcept
    {
      if (!item.HasSubgridTracks())
      {
        return null;
      }
      auto axis =
        css::GridDirectionAlong(item.Style().GetWritingMode(), container.Style().GetWritingMode(), direction);
      return IsGridSubgrid(item, axis) ? Maybe<GridTrackSizingDirection>(axis) : null;
    }

    KRYS_NODISCARD GridTrackSizingDirection GridSizerOrthogonal(GridTrackSizingDirection direction) noexcept
    {
      return direction == GridTrackSizingDirection::Columns ? GridTrackSizingDirection::Rows
                                                            : GridTrackSizingDirection::Columns;
    }

    KRYS_NODISCARD LayoutUnit GridSizerTrackLength(const auto &length, Maybe<LayoutUnit> availableSpace,
                                                   const css::ComputedStyle &style) noexcept
    {
      return css::ToUsedKeywordsAsZero<LayoutUnit>(length, availableSpace.value_or(0_lu),
                                                   style.UsedZoomForLength());
    }

    /// @brief Whether a percentage breadth counts as auto, with no definite space to resolve it against.
    KRYS_NODISCARD bool GridSizerBreadthIsAuto(const auto &length, Maybe<LayoutUnit> availableSpace) noexcept
    {
      return length.IsPercentOrCalculated() && !availableSpace;
    }

    /// @brief A grid's cells and the items occupying them, as placement fills them in.
    class GridSizerGrid
    {
    private:
      List<List<List<const ElementBox *>>> _cells;
      uint32 _columnCount {0};
      HashMap<const ElementBox *, GridArea> _areas;

    public:
      uint32 ExplicitRowStart {0};
      uint32 ExplicitColumnStart {0};
      /// @brief In a subgrid's subgridded axes, how many tracks its areas are clamped to, or else 0.
      uint32 MaxRows {0};
      uint32 MaxColumns {0};

      /// @brief @p area clamped to the subgridded axes' tracks.
      void Clamp(GridArea &area) const noexcept
      {
        if (MaxRows && !area.Rows.IsIndefinite())
        {
          area.Rows.Clamp(static_cast<int>(MaxRows));
        }
        if (MaxColumns && !area.Columns.IsIndefinite())
        {
          area.Columns.Clamp(static_cast<int>(MaxColumns));
        }
      }

      KRYS_NODISCARD uint32 NumTracks(GridTrackSizingDirection direction) const noexcept
      {
        return direction == GridTrackSizingDirection::Rows ? static_cast<uint32>(_cells.size())
                                                           : _columnCount;
      }

      KRYS_NODISCARD uint32 ExplicitGridStart(GridTrackSizingDirection direction) const noexcept
      {
        return direction == GridTrackSizingDirection::Rows ? ExplicitRowStart : ExplicitColumnStart;
      }

      KRYS_NODISCARD bool HasGridItems() const noexcept
      {
        return !_areas.empty();
      }

      void EnsureGridSize(uint32 rows, uint32 columns) noexcept
      {
        _columnCount = std::max(_columnCount, columns);
        if (rows > _cells.size())
        {
          _cells.resize(rows);
        }
        for (auto &row : _cells)
        {
          row.resize(_columnCount);
        }
      }

      KRYS_NODISCARD const List<const ElementBox *> &Cell(uint32 row, uint32 column) const noexcept
      {
        return _cells[row][column];
      }

      GridArea Insert(const ElementBox &item, GridArea area) noexcept
      {
        Clamp(area);
        EnsureGridSize(area.Rows.EndLine(), area.Columns.EndLine());
        for (auto row : area.Rows)
        {
          for (auto column : area.Columns)
          {
            _cells[row][column].push_back(&item);
          }
        }
        _areas.insert_or_assign(&item, area);
        return area;
      }

      KRYS_NODISCARD GridArea Area(const ElementBox &item) const noexcept
      {
        return _areas.at(&item);
      }

      void SetArea(const ElementBox &item, const GridArea &area) noexcept
      {
        _areas.insert_or_assign(&item, area);
      }
    };

    /// @brief Walks a grid's cells along one track, for the items in it or an empty area to place one in.
    class GridSizerIterator
    {
    private:
      const GridSizerGrid &_grid;
      GridTrackSizingDirection _direction;
      uint32 _rowIndex;
      uint32 _columnIndex;
      size_t _itemIndex {0};

    public:
      GridSizerIterator(const GridSizerGrid &grid, GridTrackSizingDirection direction, uint32 fixedTrackIndex,
                        uint32 varyingTrackIndex = 0) noexcept
          : _grid(grid), _direction(direction),
            _rowIndex(direction == GridTrackSizingDirection::Columns ? varyingTrackIndex : fixedTrackIndex),
            _columnIndex(direction == GridTrackSizingDirection::Columns ? fixedTrackIndex : varyingTrackIndex)
      {
      }

      KRYS_NODISCARD const ElementBox *NextGridItem() noexcept
      {
        auto &varyingTrackIndex = _direction == GridTrackSizingDirection::Columns ? _rowIndex : _columnIndex;
        auto endOfVaryingTrackIndex = _grid.NumTracks(GridSizerOrthogonal(_direction));
        for (; varyingTrackIndex < endOfVaryingTrackIndex; ++varyingTrackIndex)
        {
          const auto &items = _grid.Cell(_rowIndex, _columnIndex);
          if (_itemIndex < items.size())
          {
            return items[_itemIndex++];
          }
          _itemIndex = 0;
        }
        return nullptr;
      }

      KRYS_NODISCARD bool IsEmptyAreaEnough(uint32 rowSpan, uint32 columnSpan) const noexcept
      {
        // Cells outside the grid are empty; it grows later if needed.
        auto maxRows = std::min(_rowIndex + rowSpan, _grid.NumTracks(GridTrackSizingDirection::Rows));
        auto maxColumns =
          std::min(_columnIndex + columnSpan, _grid.NumTracks(GridTrackSizingDirection::Columns));
        for (auto row = _rowIndex; row < maxRows; ++row)
        {
          for (auto column = _columnIndex; column < maxColumns; ++column)
          {
            if (!_grid.Cell(row, column).empty())
            {
              return false;
            }
          }
        }
        return true;
      }

      KRYS_NODISCARD Maybe<GridArea> NextEmptyGridArea(uint32 fixedTrackSpan,
                                                       uint32 varyingTrackSpan) noexcept
      {
        if (!_grid.HasGridItems())
        {
          return null;
        }
        auto rowSpan = _direction == GridTrackSizingDirection::Columns ? varyingTrackSpan : fixedTrackSpan;
        auto columnSpan = _direction == GridTrackSizingDirection::Columns ? fixedTrackSpan : varyingTrackSpan;
        auto &varyingTrackIndex = _direction == GridTrackSizingDirection::Columns ? _rowIndex : _columnIndex;
        auto endOfVaryingTrackIndex = _grid.NumTracks(GridSizerOrthogonal(_direction));
        for (; varyingTrackIndex < endOfVaryingTrackIndex; ++varyingTrackIndex)
        {
          if (IsEmptyAreaEnough(rowSpan, columnSpan))
          {
            auto result =
              GridArea {GridSpan::TranslatedDefiniteGridSpan(_rowIndex, _rowIndex + rowSpan),
                        GridSpan::TranslatedDefiniteGridSpan(_columnIndex, _columnIndex + columnSpan)};
            // Move on, so as not to return the same area again.
            ++varyingTrackIndex;
            return result;
          }
        }
        return null;
      }
    };

    /// @brief A grid container's items placed and its tracks sized, as the render tree's grid and its
    /// track sizing algorithm do.
    /// @see https://drafts.csswg.org/css-grid-2/#algo-track-sizing
    class GridSizerAlgorithm
    {
      KRYS_NON_COPY_MOVABLE(GridSizerAlgorithm);

    private:
      const ElementBox &_container;
      const css::ComputedStyle &_style;
      GridItemMeasurer &_measurer;
      GridSizerGrid _grid;
      List<const ElementBox *> _items;

      GridTrackSizingDirection _direction {GridTrackSizingDirection::Columns};
      bool _isDefinite {false};
      GridSizerState _state {GridSizerState::ColumnSizingFirstIteration};
      List<GridTrack> _columns;
      List<GridTrack> _rows;
      Maybe<LayoutUnit> _availableSpaceColumns;
      Maybe<LayoutUnit> _availableSpaceRows;
      Maybe<LayoutUnit> _freeSpaceColumns;
      Maybe<LayoutUnit> _freeSpaceRows;
      List<uint32> _contentSizedTracks;
      List<uint32> _flexibleSizedTracks;
      List<uint32> _autoSizedTracksForStretch;
      LayoutUnit _minContentSize;
      LayoutUnit _maxContentSize;
      bool _hasPercentSizedRowsIndefiniteHeight {false};
      bool _hasFlexibleMaxTrackBreadth {false};
      bool _hasDefiniteHeight {false};
      Maybe<LayoutUnit> _minHeight;
      Maybe<LayoutUnit> _maxHeight;
      Maybe<LayoutUnit> _minWidth;
      Maybe<LayoutUnit> _maxWidth;
      // Baseline alignment: each
      // item's last layout, which its ascent comes from, and per direction, each item aligned by its baseline
      // whether it takes part, and each baseline-sharing group's largest ascent and size.
      bool _alignsBaselines {false};
      /// Whether any item may be aligned by its baseline, once MeasureBaselines has looked.
      bool _mayPreferBaselines {true};
      mutable HashMap<const ElementBox *, GridLaidOutItem> _lastLayouts;
      /// The column areas' widths that items were laid out in while sizing the tracks that are being sized.
      mutable HashMap<const ElementBox *, LayoutUnit> _areaWidthsLaidOutIn;

      /// @brief The widths, in this pass, of the items whose widths don't depend on how high their row areas
      /// are.
      mutable HashMap<const ElementBox *, GridItemWidths> _widthsInAnyHeight;
      HashMap<const ElementBox *, bool> _baselineItemsColumns;
      HashMap<const ElementBox *, bool> _baselineItemsRows;
      HashMap<uint64, Pair<LayoutUnit, uint32>> _baselineGroupsColumns;
      HashMap<uint64, Pair<LayoutUnit, uint32>> _baselineGroupsRows;
      uint32 _autoRepeatRows {0};
      uint32 _autoRepeatColumns {0};
      List<uint32> _emptyRows;
      List<uint32> _emptyColumns;
      GridSizerContentOffsets _offsetBetweenColumns;
      GridSizerContentOffsets _offsetBetweenRows;
      // Subgrids: what this one takes from its parent and the axes it's a subgrid in, its placement, which
      // its own subgrids inherit from, and its items that are subgrids, each placed by its own sizer, with
      // the items in them, which size its tracks in the axes they're subgrids in.
      const GridSubgridParent *_subgridParent {nullptr};
      bool _subgridColumns {false};
      bool _subgridRows {false};
      css::GridPlacementContainer _placement;

      struct Subgrid
      {
        GridSubgridParent *Parent;
        UniquePtr<GridSizerAlgorithm> Sizer;
        bool Columns;
        bool Rows;
      };

      HashMap<const ElementBox *, Subgrid> _subgrids;
      HashMap<const ElementBox *, GridSizerNestedItem> _nestedItems;
      // The content width the columns were last sized in for the items of a parent grid's subgrid.
      Maybe<LayoutUnit> _columnsSizedForParentWidth;
      // Masonry: its axis, if it lays its items out by masonry, how far it reaches along it, and each item's
      // offset along it.
      Maybe<GridTrackSizingDirection> _masonryAxis;
      LayoutUnit _masonryContentSize;
      HashMap<const ElementBox *, LayoutUnit> _masonryOffsets;
      // Its size containment, which sizes its tracks as if it had no items, as the render tree does.
      GridSizeContainment _containment;

    public:
      GridSizerAlgorithm(const ElementBox &container, GridItemMeasurer &measurer,
                         const GridSubgridParent *subgridParent) noexcept
          : _container(container), _style(container.Style()), _measurer(measurer),
            _subgridParent(subgridParent),
            _subgridColumns(subgridParent && IsGridSubgrid(container, GridTrackSizingDirection::Columns)),
            _subgridRows(subgridParent && IsGridSubgrid(container, GridTrackSizingDirection::Rows)),
            _containment(measurer.SizeContainment(container))
      {
        if (IsGridMasonry(container, GridTrackSizingDirection::Rows))
        {
          _masonryAxis = GridTrackSizingDirection::Rows;
        }
        else if (IsGridMasonry(container, GridTrackSizingDirection::Columns))
        {
          _masonryAxis = GridTrackSizingDirection::Columns;
        }
      }

      /// @brief Lays out the items aligned by their baselines in their estimated column areas, for those. A
      /// masonry container aligns them in its grid axis only.
      /// @see https://drafts.csswg.org/css-grid-3/#masonry-align-items
      void MeasureBaselines() noexcept
      {
        _alignsBaselines = true;
        _mayPreferBaselines = false;
        auto isAligned = [this](const ElementBox &item, GridTrackSizingDirection direction)
        {
          return _masonryAxis != direction && IsBaselineAligned(item, direction);
        };
        // And those in subgrids, in the axes whose tracks they're in.
        for (const auto &[item, nested] : _nestedItems)
        {
          if (!HasBaselinePreference(*item))
          {
            continue;
          }
          _mayPreferBaselines = true;
          auto alignedInColumns = nested.InColumns && isAligned(*item, GridTrackSizingDirection::Columns);
          auto alignedInRows = nested.InRows && isAligned(*item, GridTrackSizingDirection::Rows);
          if (alignedInColumns)
          {
            _baselineItemsColumns.insert_or_assign(item, true);
          }
          if (alignedInRows)
          {
            _baselineItemsRows.insert_or_assign(item, true);
          }
          if (alignedInColumns || alignedInRows)
          {
            auto columns = DirectionFor(*item, GridTrackSizingDirection::Columns);
            auto width = nested.In(columns) ? EstimatedGridAreaBreadth(*item, columns) : null;
            (void)LayOut(*item, width
                                  ? *width - NestedExtraMargin(nested, columns).first
                                  : _measurer.PreferredWidths(*item, null).Maximum
                                      + _measurer.Margins(*item, GridTrackSizingDirection::Columns, 0_lu));
          }
        }
        for (const auto *item : _items)
        {
          if (!HasBaselinePreference(*item))
          {
            continue;
          }
          _mayPreferBaselines = true;
          auto alignedInColumns = isAligned(*item, GridTrackSizingDirection::Columns);
          auto alignedInRows = isAligned(*item, GridTrackSizingDirection::Rows);
          if (alignedInColumns)
          {
            _baselineItemsColumns.insert_or_assign(item, true);
          }
          if (alignedInRows)
          {
            _baselineItemsRows.insert_or_assign(item, true);
          }
          if (alignedInColumns || alignedInRows)
          {
            (void)LayOut(*item,
                         EstimatedGridAreaBreadth(*item, GridTrackSizingDirection::Columns).value_or(0_lu));
          }
        }
      }

      /// @brief Lays out the items that share baselines again in their areas in @p tracks, whose sizes
      /// percentages and stretching depend on, for the baselines they end up with.
      void MeasureBaselinesInAreas(const GridTrackLayout &tracks) noexcept
      {
        auto isShared = [](const auto &groups)
        {
          return std::ranges::any_of(groups, [](const auto &group) { return group.second.second > 1; });
        };
        // In a masonry container they were laid out as they were placed.
        if (!_alignsBaselines || _masonryAxis
            || (!isShared(_baselineGroupsRows) && !isShared(_baselineGroupsColumns)))
        {
          return;
        }
        for (const auto *item : _items)
        {
          if (_baselineItemsRows.contains(item) || _baselineItemsColumns.contains(item))
          {
            const auto &area = _grid.Area(*item);
            _lastLayouts.insert_or_assign(item,
                                          _measurer.LaidOut(*item, tracks.Columns.AreaBreadth(area.Columns),
                                                            tracks.Rows.AreaBreadth(area.Rows)));
          }
        }
        GroupBaselines(GridTrackSizingDirection::Columns);
        GroupBaselines(GridTrackSizingDirection::Rows);
      }

      /// @brief The intrinsic widths: the columns sized with no definite width.
      KRYS_NODISCARD GridItemWidths IntrinsicWidths(Maybe<LayoutUnit> minWidth, Maybe<LayoutUnit> maxWidth,
                                                    Maybe<LayoutUnit> height, Maybe<LayoutUnit> minHeight,
                                                    Maybe<LayoutUnit> maxHeight) noexcept
      {
        _minWidth = minWidth;
        _maxWidth = maxWidth;
        _minHeight = minHeight;
        _maxHeight = maxHeight;
        _availableSpaceRows = height;
        PlaceItems(null, height);
        MeasureBaselines();
        Run(GridTrackSizingDirection::Columns, false, null);
        if (_masonryAxis == GridTrackSizingDirection::Columns)
        {
          // The rows, then the items placed along the columns at their minimum and maximum content widths.
          Run(GridTrackSizingDirection::Rows, false, null);
          PlaceMasonryItems(GridSizerMasonryPhase::MinContent);
          auto minimum = _masonryContentSize;
          PlaceMasonryItems(GridSizerMasonryPhase::MaxContent);
          return {minimum, _masonryContentSize};
        }
        auto columnsWidths = [&]() -> GridItemWidths
        {
          auto gutters =
            ExplicitIntrinsicSize(GridTrackSizingDirection::Columns)
              ? 0_lu
              : GuttersSize(GridTrackSizingDirection::Columns, 0, static_cast<uint32>(_columns.size()), null);
          return {_minContentSize + gutters, _maxContentSize + gutters};
        };
        auto widths = columnsWidths();
        // Items may take their widths from their row areas' heights, so the rows are sized too, and then the
        // columns again, as in layout.
        if (!_masonryAxis && AnyWidthsMayDependOnHeight())
        {
          _hasDefiniteHeight = height.has_value();
          Run(GridTrackSizingDirection::Rows, _hasDefiniteHeight, height);
          _offsetBetweenRows =
            height ? ContentPositionAndDistributionOffset(GridTrackSizingDirection::Rows, *_freeSpaceRows,
                                                          NonCollapsedTracks(GridTrackSizingDirection::Rows))
                   : GridSizerContentOffsets {};
          if (AnyWidthsChangeWithRows())
          {
            Run(GridTrackSizingDirection::Columns, false, null);
            widths = columnsWidths();
          }
        }
        return widths;
      }

      KRYS_NODISCARD GridTrackLayout Layout(LayoutUnit contentWidth, Maybe<LayoutUnit> contentHeight,
                                            Maybe<LayoutUnit> minHeight, Maybe<LayoutUnit> maxHeight) noexcept
      {
        _hasDefiniteHeight = contentHeight.has_value();
        _minHeight = minHeight;
        _maxHeight = maxHeight;
        PlaceItems(contentWidth, contentHeight);
        _availableSpaceColumns = contentWidth;
        _availableSpaceRows = contentHeight;
        MeasureBaselines();

        // 1. The columns, in the definite width.
        Run(GridTrackSizingDirection::Columns, true, contentWidth);
        _offsetBetweenColumns =
          ContentPositionAndDistributionOffset(GridTrackSizingDirection::Columns, *_freeSpaceColumns,
                                               NonCollapsedTracks(GridTrackSizingDirection::Columns));

        // 2. The rows, with the column sizes, and the subgrids placed in their widths.
        PlaceSubgridsInTheirWidths();
        if (contentHeight)
        {
          Run(GridTrackSizingDirection::Rows, true, contentHeight);
        }
        else
        {
          Run(GridTrackSizingDirection::Rows, false, null);
        }
        // Masonry places its items along its masonry axis once its grid axis's tracks are sized.
        if (_masonryAxis)
        {
          PlaceMasonryItems(GridSizerMasonryPhase::Layout);
          // The items share baselines with those in the tracks they're placed in.
          GroupBaselines(GridSizerOrthogonal(*_masonryAxis));
          if (_masonryAxis == GridTrackSizingDirection::Columns)
          {
            _freeSpaceColumns = contentWidth - _masonryContentSize;
            _offsetBetweenColumns =
              ContentPositionAndDistributionOffset(GridTrackSizingDirection::Columns, *_freeSpaceColumns,
                                                   NonCollapsedTracks(GridTrackSizingDirection::Columns));
          }
        }
        auto trackBasedHeight = ExplicitIntrinsicSize(GridTrackSizingDirection::Rows)
                                  .value_or(TrackBasedSize(GridTrackSizingDirection::Rows, true));
        // With size containment and an indefinite height, its rows are sized again in the height that
        // gives it.
        if (!contentHeight && _containment.Size && !_masonryAxis)
        {
          Run(GridTrackSizingDirection::Rows, true, trackBasedHeight);
        }
        auto limited = [&](LayoutUnit height)
        {
          return std::max(minHeight.value_or(0_lu), std::min(height, maxHeight.value_or(height)));
        };
        auto height = contentHeight ? *contentHeight : limited(trackBasedHeight);
        // Once its indefinite height is resolved, there's free space for content alignment; and along masonry
        // rows, what its items leave.
        if (!contentHeight || _masonryAxis == GridTrackSizingDirection::Rows)
        {
          _freeSpaceRows = height - trackBasedHeight;
        }
        _offsetBetweenRows =
          ContentPositionAndDistributionOffset(GridTrackSizingDirection::Rows, *_freeSpaceRows,
                                               NonCollapsedTracks(GridTrackSizingDirection::Rows));

        // 3. With percentage or flexible rows in an indefinite height, both again, the rows in the height
        // they gave it; and where an item's widths aren't what they were before the rows were sized.
        // @see https://drafts.csswg.org/css-grid-2/#algo-grid-sizing
        auto rowsDependOnHeight = _hasPercentSizedRowsIndefiniteHeight || _hasFlexibleMaxTrackBreadth;
        if (!_masonryAxis && (rowsDependOnHeight || AnyWidthsChangeWithRows()))
        {
          Run(GridTrackSizingDirection::Columns, true, contentWidth);
          _offsetBetweenColumns =
            ContentPositionAndDistributionOffset(GridTrackSizingDirection::Columns, *_freeSpaceColumns,
                                                 NonCollapsedTracks(GridTrackSizingDirection::Columns));
          if (contentHeight || rowsDependOnHeight)
          {
            Run(GridTrackSizingDirection::Rows, true, height);
          }
          else
          {
            Run(GridTrackSizingDirection::Rows, false, null);
            trackBasedHeight = TrackBasedSize(GridTrackSizingDirection::Rows, true);
            height = limited(trackBasedHeight);
            _freeSpaceRows = height - trackBasedHeight;
          }
          _offsetBetweenRows =
            ContentPositionAndDistributionOffset(GridTrackSizingDirection::Rows, *_freeSpaceRows,
                                                 NonCollapsedTracks(GridTrackSizingDirection::Rows));
        }

        auto result = GridTrackLayout {};
        result.Columns = AxisLayout(GridTrackSizingDirection::Columns, contentWidth);
        result.Rows = AxisLayout(GridTrackSizingDirection::Rows, height);
        result.ContentHeight = height;
        result.MasonryAxis = _masonryAxis;
        if (_container.IsContainingBlockForOutOfFlowPosition())
        {
          CollectOutOfFlowItems(_container, result);
        }
        MeasureBaselinesInAreas(result);
        for (const auto *item : _items)
        {
          auto masonryOffset = _masonryOffsets.find(item);
          result.Items.push_back({item, _grid.Area(*item),
                                  BaselineGroupAscent(*item, GridTrackSizingDirection::Rows),
                                  BaselineGroupAscent(*item, GridTrackSizingDirection::Columns),
                                  SharedBaselineShim(*item, GridTrackSizingDirection::Rows),
                                  SharedBaselineShim(*item, GridTrackSizingDirection::Columns),
                                  masonryOffset == _masonryOffsets.end() ? 0_lu : masonryOffset->second});
        }
        return result;
      }

    private:
#pragma region Placement

      KRYS_NODISCARD bool IsSubgridIn(GridTrackSizingDirection direction) const noexcept
      {
        return direction == GridTrackSizingDirection::Columns ? _subgridColumns : _subgridRows;
      }

      /// @brief The axis of this subgrid's parent along its own @p direction.
      KRYS_NODISCARD GridTrackSizingDirection
        DirectionInParent(GridTrackSizingDirection direction) const noexcept
      {
        return css::GridDirectionAlong(_subgridParent->Placement.Style->GetWritingMode(),
                                       _style.GetWritingMode(), direction);
      }

      /// @brief The axis of this grid along the @p direction one of @p grid, which it's in.
      KRYS_NODISCARD GridTrackSizingDirection DirectionFrom(const GridSizerAlgorithm &grid,
                                                            GridTrackSizingDirection direction) const noexcept
      {
        return css::GridDirectionAlong(_style.GetWritingMode(), grid._style.GetWritingMode(), direction);
      }

      /// @brief The axis of the grid that @p item is in along this one's @p direction, or the other way
      /// round: an item of a subgrid in an orthogonal flow is measured in that subgrid's axes.
      KRYS_NODISCARD GridTrackSizingDirection DirectionFor(const ElementBox &item,
                                                           GridTrackSizingDirection direction) const noexcept
      {
        return css::GridDirectionAlong(item.Parent().Style().GetWritingMode(), _style.GetWritingMode(),
                                       direction);
      }

      /// @brief Whether @p item is in a subgrid in an orthogonal flow to this grid.
      KRYS_NODISCARD bool IsInOrthogonalSubgrid(const ElementBox &item) const noexcept
      {
        return item.Parent().Style().GetWritingMode().IsHorizontal()
               != _style.GetWritingMode().IsHorizontal();
      }

      /// @brief Whether a subgrid's tracks in @p direction run the other way from its parent's.

      KRYS_NODISCARD bool IsReversedIn(GridTrackSizingDirection direction) const noexcept
      {
        return _subgridParent
               && css::GridTracksRunBackwards(_style.GetWritingMode(), direction)
                    != css::GridTracksRunBackwards(_subgridParent->Placement.Style->GetWritingMode(),
                                                   DirectionInParent(direction));
      }

      KRYS_NODISCARD css::GridPlacementContainer PlacementContainer() const noexcept
      {
        auto placement = css::GridPlacementContainer {&_style, _autoRepeatRows, _autoRepeatColumns};
        placement.MasonryRows = _masonryAxis == GridTrackSizingDirection::Rows;
        placement.MasonryColumns = _masonryAxis == GridTrackSizingDirection::Columns;
        if (_subgridColumns || _subgridRows)
        {
          const auto &area = _subgridParent->Area;
          placement.Parent = &_subgridParent->Placement;
          placement.SubgridRows = _subgridRows;
          placement.SubgridColumns = _subgridColumns;
          const auto &rows = area.Span(DirectionInParent(GridTrackSizingDirection::Rows));
          const auto &columns = area.Span(DirectionInParent(GridTrackSizingDirection::Columns));
          placement.RowStartInParent = rows.StartLine();
          placement.RowEndInParent = rows.EndLine();
          placement.ColumnStartInParent = columns.StartLine();
          placement.ColumnEndInParent = columns.EndLine();
        }
        return placement;
      }

      /// @brief @p item's grid area: a nested item's between this grid's lines.
      KRYS_NODISCARD GridArea AreaOf(const ElementBox &item) const noexcept
      {
        if (auto nested = _nestedItems.find(&item); nested != _nestedItems.end())
        {
          return nested->second.Area;
        }
        return _grid.Area(item);
      }

      KRYS_NODISCARD GridTrackSizingDirection AutoPlacementMajorAxisDirection() const noexcept
      {
        return _style.GridAutoFlow().IsColumn() ? GridTrackSizingDirection::Columns
                                                : GridTrackSizingDirection::Rows;
      }

      KRYS_NODISCARD uint32 SpanSizeForAutoPlacedItem(const ElementBox &item,
                                                      GridTrackSizingDirection direction) const noexcept
      {
        return css::GridPositionsResolver::SpanSizeForAutoPlacedItem(
          item.Style(), GridSubgridAxis(_container, item, direction), direction);
      }

      /// @brief An area for @p item past the end of the grid in the axis other than @p specifiedDirection,
      /// at @p specifiedPositions in it.
      KRYS_NODISCARD GridArea EmptyAreaOutsideGrid(const ElementBox &item,
                                                   GridTrackSizingDirection specifiedDirection,
                                                   const GridSpan &specifiedPositions) const noexcept
      {
        auto crossDirection = GridSizerOrthogonal(specifiedDirection);
        auto endOfCrossDirection = _grid.NumTracks(crossDirection);
        auto crossDirectionPositions = GridSpan::TranslatedDefiniteGridSpan(
          endOfCrossDirection, endOfCrossDirection + SpanSizeForAutoPlacedItem(item, crossDirection));
        return specifiedDirection == GridTrackSizingDirection::Columns
                 ? GridArea {crossDirectionPositions, specifiedPositions}
                 : GridArea {specifiedPositions, crossDirectionPositions};
      }

      /// @brief Places the items: those with definite positions, then those locked to a track in the
      /// auto-placement's major axis, then the rest.
      /// @see https://drafts.csswg.org/css-grid-2/#auto-placement-algo
      void PlaceItems(Maybe<LayoutUnit> availableWidth, Maybe<LayoutUnit> availableHeight) noexcept
      {
        if (!_items.empty() || _grid.NumTracks(GridTrackSizingDirection::Rows))
        {
          return;
        }
        _autoRepeatColumns = ClampAutoRepeatTracks(
          GridTrackSizingDirection::Columns,
          AutoRepeatTracksCount(GridTrackSizingDirection::Columns, availableWidth, _minWidth, _maxWidth));
        _autoRepeatRows = ClampAutoRepeatTracks(
          GridTrackSizingDirection::Rows,
          AutoRepeatTracksCount(GridTrackSizingDirection::Rows, availableHeight, _minHeight, _maxHeight));
        for (const auto *child = _container.FirstChild(); child; child = child->NextSibling())
        {
          if (child->IsGridItem())
          {
            _items.push_back(&Downcast<ElementBox>(*child));
          }
        }
        std::ranges::stable_sort(_items, {},
                                 [](const ElementBox *item) { return item->Style().Order().Value; });

        // The explicit grid, grown for items placed outside it, except in a subgrid's subgridded axes.
        _placement = PlacementContainer();
        const auto &container = _placement;
        uint32 explicitRowStart = 0;
        uint32 explicitColumnStart = 0;
        auto maximumRowIndex =
          css::GridPositionsResolver::ExplicitGridCount(container, GridTrackSizingDirection::Rows);
        auto maximumColumnIndex =
          css::GridPositionsResolver::ExplicitGridCount(container, GridTrackSizingDirection::Columns);
        for (const auto *item : _items)
        {
          auto rowPositions = css::GridPositionsResolver::ResolveGridPositionsFromStyle(
            container, item->Style(), GridSubgridAxis(_container, *item, GridTrackSizingDirection::Rows),
            GridTrackSizingDirection::Rows);
          if (!_subgridRows && !rowPositions.IsIndefinite())
          {
            explicitRowStart = static_cast<uint32>(
              std::max(static_cast<int>(explicitRowStart), -rowPositions.UntranslatedStartLine()));
            maximumRowIndex = static_cast<uint32>(
              std::max(static_cast<int>(maximumRowIndex), rowPositions.UntranslatedEndLine()));
          }
          else if (!_subgridRows)
          {
            maximumRowIndex =
              std::max(maximumRowIndex, SpanSizeForAutoPlacedItem(*item, GridTrackSizingDirection::Rows));
          }
          auto columnPositions = css::GridPositionsResolver::ResolveGridPositionsFromStyle(
            container, item->Style(), GridSubgridAxis(_container, *item, GridTrackSizingDirection::Columns),
            GridTrackSizingDirection::Columns);
          if (!_subgridColumns && !columnPositions.IsIndefinite())
          {
            explicitColumnStart = static_cast<uint32>(
              std::max(static_cast<int>(explicitColumnStart), -columnPositions.UntranslatedStartLine()));
            maximumColumnIndex = static_cast<uint32>(
              std::max(static_cast<int>(maximumColumnIndex), columnPositions.UntranslatedEndLine()));
          }
          else if (!_subgridColumns)
          {
            maximumColumnIndex = std::max(
              maximumColumnIndex, SpanSizeForAutoPlacedItem(*item, GridTrackSizingDirection::Columns));
          }
          _grid.SetArea(*item, {rowPositions, columnPositions});
        }
        _grid.ExplicitRowStart = explicitRowStart;
        _grid.ExplicitColumnStart = explicitColumnStart;
        _grid.EnsureGridSize(maximumRowIndex + explicitRowStart, maximumColumnIndex + explicitColumnStart);
        _grid.MaxRows = _subgridRows ? maximumRowIndex : 0;
        _grid.MaxColumns = _subgridColumns ? maximumColumnIndex : 0;

        // Items with definite positions in both axes go in; the rest wait.
        List<const ElementBox *> autoMajorAxisAutoItems;
        List<const ElementBox *> specifiedMajorAxisAutoItems;
        auto majorAxisIsColumns = AutoPlacementMajorAxisDirection() == GridTrackSizingDirection::Columns;
        for (const auto *item : _items)
        {
          auto area = _grid.Area(*item);
          _grid.Clamp(area);
          if (!area.Rows.IsIndefinite())
          {
            area.Rows.Translate(explicitRowStart);
          }
          if (!area.Columns.IsIndefinite())
          {
            area.Columns.Translate(explicitColumnStart);
          }
          if (area.Rows.IsIndefinite() || area.Columns.IsIndefinite())
          {
            _grid.SetArea(*item, area);
            if ((majorAxisIsColumns && area.Columns.IsIndefinite())
                || (!majorAxisIsColumns && area.Rows.IsIndefinite()))
            {
              autoMajorAxisAutoItems.push_back(item);
            }
            else
            {
              specifiedMajorAxisAutoItems.push_back(item);
            }
            continue;
          }
          (void)_grid.Insert(*item, area);
        }
        PlaceSpecifiedMajorAxisItems(specifiedMajorAxisAutoItems);
        PlaceAutoMajorAxisItems(autoMajorAxisAutoItems);
        _emptyColumns = EmptyTracksForAutoRepeat(GridTrackSizingDirection::Columns);
        _emptyRows = EmptyTracksForAutoRepeat(GridTrackSizingDirection::Rows);
        TrimMargins();
        PlaceSubgrids();
      }

      /// @brief This subgrid's column area's width in its parent once the parent's columns are sized, or else
      /// 0, which percentages of its margins and padding resolve against.
      KRYS_NODISCARD LayoutUnit ParentAreaWidth() const noexcept
      {
        if (!_subgridParent || _subgridParent->ColumnSizes.empty())
        {
          return 0_lu;
        }
        const auto &span = _subgridParent->Area.Columns;
        auto width = _subgridParent->ColumnGap * static_cast<int>(span.IntegerSpan() - 1);
        for (auto track : span)
        {
          width += _subgridParent->ColumnSizes[track];
        }
        return width;
      }

      /// @brief This subgrid's margin, border and padding at the start and end of its own tracks in
      /// @p direction.
      KRYS_NODISCARD Pair<LayoutUnit, LayoutUnit> OwnEdges(GridTrackSizingDirection direction) const noexcept
      {
        // They're measured in its parent's axes, from the left or top of its flow.
        auto parentDirection = DirectionInParent(direction);
        auto [first, second] =
          _measurer.MarginBorderAndPadding(_container, parentDirection, ParentAreaWidth());
        auto parentStartsSecond = parentDirection == GridTrackSizingDirection::Columns
                                  && !_subgridParent->Placement.Style->IsLeftToRightDirection();
        if (parentStartsSecond != IsReversedIn(direction))
        {
          return {second, first};
        }
        return {first, second};
      }

      /// @brief Half how much wider this subgrid's gaps in @p direction are than its parent's.
      KRYS_NODISCARD LayoutUnit HalfGapDifference(GridTrackSizingDirection direction) const noexcept
      {
        auto parentGap = DirectionInParent(direction) == GridTrackSizingDirection::Columns
                           ? _subgridParent->ColumnGap
                           : _subgridParent->RowGap;
        return (GridGap(direction, AvailableSpace(direction)) - parentGap) / 2;
      }

      /// @brief What this subgrid takes of an item's area @p span of its tracks, as extra margins: its
      /// margin, border and padding at its edges, and half its gaps' difference from its parent's elsewhere,
      /// as the render tree has it; and the latter alone.
      /// @see https://drafts.csswg.org/css-grid-2/#subgrid-item-contribution
      KRYS_NODISCARD Pair<LayoutUnit, LayoutUnit>
        ExtraMargin(const GridSpan &span, GridTrackSizingDirection direction) const noexcept
      {
        auto [start, end] = ExtraMarginSides(span, direction);
        auto halfGap = HalfGapDifference(direction);
        auto atStart = !span.StartLine();
        auto atEnd = span.EndLine() == _grid.NumTracks(direction);
        return {start + end, (atStart ? 0_lu : halfGap) + (atEnd ? 0_lu : halfGap)};
      }

      /// @brief The former at the start and end of @p span.
      KRYS_NODISCARD Pair<LayoutUnit, LayoutUnit>
        ExtraMarginSides(const GridSpan &span, GridTrackSizingDirection direction) const noexcept
      {
        auto edges = OwnEdges(direction);
        auto halfGap = HalfGapDifference(direction);
        return {!span.StartLine() ? edges.first : halfGap,
                span.EndLine() == _grid.NumTracks(direction) ? edges.second : halfGap};
      }

      /// @brief Whether the tracks of @p grid, in this one, along this one's @p direction run the other way.
      KRYS_NODISCARD bool RunsAgainst(const ElementBox &grid,
                                      GridTrackSizingDirection direction) const noexcept
      {
        auto writingMode = grid.Style().GetWritingMode();
        return css::GridTracksRunBackwards(_style.GetWritingMode(), direction)
               != css::GridTracksRunBackwards(
                 writingMode, css::GridDirectionAlong(writingMode, _style.GetWritingMode(), direction));
      }

      /// @brief What the subgrids between @p nested and this grid take of its area at its end in @p
      /// direction, if @p atEnd, or its start.
      KRYS_NODISCARD LayoutUnit NestedExtraMarginAt(const GridSizerNestedItem &nested,
                                                    GridTrackSizingDirection direction,
                                                    bool atEnd) const noexcept
      {
        auto total = 0_lu;
        for (const auto &link : nested.Subgrids)
        {
          auto ownDirection = link.Sizer->DirectionFrom(*this, direction);
          auto [start, end] = link.Sizer->ExtraMarginSides(link.Area.Span(ownDirection), ownDirection);
          total += RunsAgainst(link.Sizer->_container, direction) == atEnd ? start : end;
        }
        return total;
      }

      /// @brief What the subgrids between @p nested and this grid take of its area in @p direction, as extra
      /// margins: their margins, borders and padding where it's at their edges, and half the difference of
      /// their gaps from their parents' elsewhere; and those half differences alone, which a subgrid adds to
      /// its own edge tracks.
      KRYS_NODISCARD Pair<LayoutUnit, LayoutUnit>
        NestedExtraMargin(const GridSizerNestedItem &nested,
                          GridTrackSizingDirection direction) const noexcept
      {
        auto total = Pair<LayoutUnit, LayoutUnit> {0_lu, 0_lu};
        if (!nested.In(direction))
        {
          return total;
        }
        for (const auto &link : nested.Subgrids)
        {
          auto ownDirection = link.Sizer->DirectionFrom(*this, direction);
          auto [extra, gutter] = link.Sizer->ExtraMargin(link.Area.Span(ownDirection), ownDirection);
          total.first += extra;
          total.second += gutter;
        }
        return total;
      }

      /// @brief Places the items that are subgrids, each with its own sizer, and keeps the items in them,
      /// with their areas between this grid's lines; each in its content box's sizes from its style.
      void PlaceSubgrids() noexcept
      {
        for (const auto *item : _items)
        {
          if (IsGridSubgrid(*item, GridTrackSizingDirection::Columns)
              || IsGridSubgrid(*item, GridTrackSizingDirection::Rows))
          {
            PlaceSubgrid(*item, null);
          }
        }
      }

      /// @brief Places the subgrids that aren't subgrids in their columns, and have `auto-fill` or `auto-fit`
      /// columns, again in the width their column areas give them, once the columns are sized.
      void PlaceSubgridsInTheirWidths() noexcept
      {
        for (const auto *item : _items)
        {
          if (IsGridSubgrid(*item, GridTrackSizingDirection::Rows)
              && !IsGridSubgrid(*item, GridTrackSizingDirection::Columns)
              && !item->Style().GridTemplateColumns().AutoRepeatSizes.empty())
          {
            auto areaWidth = ColumnAreaWidth(*item);
            auto laidOut = _measurer.LaidOut(*item, areaWidth, null);
            auto widthAxis = css::GridDirectionAlong(_style.GetWritingMode(), item->Style().GetWritingMode(),
                                                     GridTrackSizingDirection::Columns);
            PlaceSubgrid(*item,
                         (widthAxis == GridTrackSizingDirection::Columns ? laidOut.Width : laidOut.Height)
                           - _measurer.BorderAndPadding(*item, widthAxis, areaWidth));
          }
        }
      }

      /// @brief Places the subgrid @p item with its own sizer, @p width wide if that's known, or else as
      /// wide as its style says, and keeps the items in it.
      void PlaceSubgrid(const ElementBox &item, Maybe<LayoutUnit> width) noexcept
      {
        auto columns = IsGridSubgrid(item, GridTrackSizingDirection::Columns);
        auto rows = IsGridSubgrid(item, GridTrackSizingDirection::Rows);
        // Those it kept before go.
        List<const ElementBox *> placedBefore;
        for (const auto &[nested, entry] : _nestedItems)
        {
          if (entry.Subgrid == &item)
          {
            placedBefore.push_back(nested);
          }
        }
        for (const auto *nested : placedBefore)
        {
          _nestedItems.erase(nested);
        }
        auto &parent = _measurer.SubgridParent(item);
        parent.Placement = _placement;
        parent.Area = _grid.Area(item);
        parent.ColumnSizes.clear();
        parent.RowSizes.clear();
        parent.ColumnBaselineShims.clear();
        parent.RowBaselineShims.clear();
        parent.ColumnGap =
          GridGap(GridTrackSizingDirection::Columns, AvailableSpace(GridTrackSizingDirection::Columns));
        parent.RowGap =
          GridGap(GridTrackSizingDirection::Rows, AvailableSpace(GridTrackSizingDirection::Rows));
        auto sizer = CreateUnique<GridSizerAlgorithm>(item, _measurer, &parent);
        auto sizes = _measurer.ContentSizes(item, width ? Maybe<LayoutUnit>(ColumnAreaWidth(item)) : null);
        sizer->_minWidth = sizes.MinWidth;
        sizer->_maxWidth = sizes.MaxWidth;
        sizer->_minHeight = sizes.MinHeight;
        sizer->_maxHeight = sizes.MaxHeight;
        sizer->PlaceItems(width ? width : sizes.Width, sizes.Height);

        // Its items and theirs, between this grid's lines.
        auto addNested =
          [&](const ElementBox &nested, const GridArea &areaInSubgrid, const GridSizerNestedItem *inner)
        {
          auto entry = GridSizerNestedItem {&item, parent.Area};
          for (auto direction : {GridTrackSizingDirection::Columns, GridTrackSizingDirection::Rows})
          {
            auto ownDirection = sizer->DirectionFrom(*this, direction);
            auto subgridded = ownDirection == GridTrackSizingDirection::Columns ? columns : rows;
            if (!subgridded)
            {
              continue;
            }
            auto span = areaInSubgrid.Span(ownDirection);
            auto translated = span;
            translated.TranslateTo(parent.Area.Span(direction), sizer->IsReversedIn(ownDirection));
            (direction == GridTrackSizingDirection::Columns ? entry.Area.Columns : entry.Area.Rows) =
              translated;
            (direction == GridTrackSizingDirection::Columns ? entry.InColumns : entry.InRows) =
              !inner || inner->In(ownDirection);
          }
          if (inner)
          {
            entry.Subgrids = inner->Subgrids;
          }
          entry.Subgrids.push_back({sizer.get(), areaInSubgrid});
          _nestedItems.insert_or_assign(&nested, entry);
        };
        for (const auto *nested : sizer->_items)
        {
          addNested(*nested, sizer->_grid.Area(*nested), nullptr);
        }
        for (const auto &[nested, inner] : sizer->_nestedItems)
        {
          addNested(*nested, inner.Area, &inner);
        }
        _subgrids.insert_or_assign(&item, Subgrid {&parent, krys::move(sizer), columns, rows});
      }

      /// @brief Gives the subgrids the tracks sized in @p direction.
      void PublishTracksToSubgrids(GridTrackSizingDirection direction) noexcept
      {
        for (auto &[item, subgrid] : _subgrids)
        {
          auto &sizes = direction == GridTrackSizingDirection::Columns ? subgrid.Parent->ColumnSizes
                                                                       : subgrid.Parent->RowSizes;
          sizes.clear();
          for (const auto &track : Tracks(direction))
          {
            sizes.push_back(track.UnclampedBaseSize());
          }
          (direction == GridTrackSizingDirection::Columns ? subgrid.Parent->ColumnGap
                                                          : subgrid.Parent->RowGap) =
            GridGap(direction, AvailableSpace(direction));
          (subgrid.Sizer->DirectionFrom(*this, direction) == GridTrackSizingDirection::Columns
             ? subgrid.Parent->ColumnBaselineShims
             : subgrid.Parent->RowBaselineShims)
            .clear();
        }
        // Their items' baselines are shared across these.
        for (const auto &[item, nested] : _nestedItems)
        {
          if (!nested.In(direction))
          {
            continue;
          }
          auto shim = IsSubgridIn(direction) ? SharedBaselineShim(*item, direction)
                      : BaselineGroupAscent(*item, direction)
                        ? Maybe<LayoutUnit>(BaselineShim(*item, direction))
                        : null;
          if (shim)
          {
            auto &subgrid = _subgrids.find(nested.Subgrid)->second;
            (subgrid.Sizer->DirectionFrom(*this, direction) == GridTrackSizingDirection::Columns
               ? subgrid.Parent->ColumnBaselineShims
               : subgrid.Parent->RowBaselineShims)
              .insert_or_assign(item, *shim);
          }
        }
      }

      /// @brief In a subgridded axis, how far @p item, in this grid or a subgrid in it, moves for the
      /// baseline it shares across its parent's tracks, if it does.
      KRYS_NODISCARD Maybe<LayoutUnit> SharedBaselineShim(const ElementBox &item,
                                                          GridTrackSizingDirection direction) const noexcept
      {
        if (!IsSubgridIn(direction))
        {
          return null;
        }
        const auto &shims = direction == GridTrackSizingDirection::Columns
                              ? _subgridParent->ColumnBaselineShims
                              : _subgridParent->RowBaselineShims;
        auto shim = shims.find(&item);
        return shim == shims.end() ? null : Maybe<LayoutUnit>(shim->second);
      }

      /// @brief In a subgridded axis, its parent's tracks over its area, the other way round if it runs the
      /// other way, less its margin, border and padding at its edges and half its gaps' difference from its
      /// parent's at the others, as the render tree has it; false if the parent's aren't sized yet.
      /// @see https://drafts.csswg.org/css-grid-2/#subgrid-sizing
      bool CopyParentTracks() noexcept
      {
        auto parentDirection = DirectionInParent(_direction);
        const auto &parentSizes = parentDirection == GridTrackSizingDirection::Columns
                                    ? _subgridParent->ColumnSizes
                                    : _subgridParent->RowSizes;
        if (parentSizes.empty())
        {
          return false;
        }
        auto span = _subgridParent->Area.Span(parentDirection);
        auto &tracks = Tracks(_direction);
        auto numTracks = static_cast<int>(tracks.size());
        List<LayoutUnit> sizes;
        for (int i = 0; i < numTracks; ++i)
        {
          sizes.push_back(parentSizes[span.StartLine() + static_cast<uint32>(i)]);
        }
        if (IsReversedIn(_direction))
        {
          std::ranges::reverse(sizes);
        }
        auto removeEdge = [&](LayoutUnit edge, bool forwards)
        {
          for (int i = forwards ? 0 : numTracks - 1; edge > 0 && i >= 0 && i < numTracks;
               forwards ? ++i : --i)
          {
            auto &size = sizes[static_cast<size_t>(i)];
            if (size > edge)
            {
              size -= edge;
              edge = 0_lu;
            }
            else
            {
              edge -= size;
              size = 0_lu;
            }
          }
        };
        auto [startEdge, endEdge] = OwnEdges(_direction);
        removeEdge(startEdge, true);
        removeEdge(endEdge, false);
        auto halfGap = HalfGapDifference(_direction);
        for (int i = 0; i < numTracks; ++i)
        {
          auto size = sizes[static_cast<size_t>(i)];
          if (i)
          {
            size -= halfGap;
          }
          if (i != numTracks - 1)
          {
            size -= halfGap;
          }
          auto &track = tracks[static_cast<size_t>(i)];
          track.SetCachedTrackSize(CalculateGridTrackSize(_direction, static_cast<uint32>(i)));
          track.SetBaseSize(size);
          track.SetGrowthLimit(size);
        }
        return true;
      }

      /// @brief Tells the measurer which margins `margin-trim` trims: those of the items in the first and
      /// last rows and columns, on the grid's edges, collapsed tracks before them not counting, as the render
      /// tree has it.
      /// @see https://drafts.csswg.org/css-box-4/#margin-trim-grid
      void TrimMargins() noexcept
      {
        const auto &marginTrim = _style.MarginTrim();
        if (marginTrim.IsNone())
        {
          return;
        }
        auto startsGrid = [&](const GridSpan &span, GridTrackSizingDirection direction)
        {
          for (uint32 track = 0; track < span.StartLine(); ++track)
          {
            if (!IsEmptyAutoRepeatTrack(direction, track))
            {
              return false;
            }
          }
          return true;
        };
        auto leftToRight = _style.IsLeftToRightDirection();
        for (const auto *item : _items)
        {
          const auto &area = _grid.Area(*item);
          auto trimmed = GridItemTrimmedMargins {};
          trimmed.Top = marginTrim.Contains(css::computed::MarginTrimSide::BlockStart)
                        && startsGrid(area.Rows, GridTrackSizingDirection::Rows);
          trimmed.Bottom = marginTrim.Contains(css::computed::MarginTrimSide::BlockEnd)
                           && area.Rows.EndLine() == _grid.NumTracks(GridTrackSizingDirection::Rows);
          auto inlineStart = marginTrim.Contains(css::computed::MarginTrimSide::InlineStart)
                             && startsGrid(area.Columns, GridTrackSizingDirection::Columns);
          auto inlineEnd = marginTrim.Contains(css::computed::MarginTrimSide::InlineEnd)
                           && area.Columns.EndLine() == _grid.NumTracks(GridTrackSizingDirection::Columns);
          trimmed.Left = leftToRight ? inlineStart : inlineEnd;
          trimmed.Right = leftToRight ? inlineEnd : inlineStart;
          if (trimmed.Top || trimmed.Right || trimmed.Bottom || trimmed.Left)
          {
            _measurer.TrimMargins(*item, trimmed);
          }
        }
      }

      /// @brief How many tracks `repeat(auto-fill)` or `repeat(auto-fit)` gives the grid in @p direction: as
      /// many repetitions as fit @p availableSize, or with that indefinite, the size its size containment
      /// gives it or its max size, or as many as its min size needs; one with none of them.
      /// @see https://drafts.csswg.org/css-grid-2/#auto-repeat
      KRYS_NODISCARD uint32 AutoRepeatTracksCount(GridTrackSizingDirection direction,
                                                  Maybe<LayoutUnit> availableSize, Maybe<LayoutUnit> minSize,
                                                  Maybe<LayoutUnit> maxSize) const noexcept
      {
        const auto &tracks = _style.GridTemplateList(direction);
        const auto &autoRepeatTracks = tracks.AutoRepeatSizes;
        auto autoRepeatTrackListLength = static_cast<uint32>(autoRepeatTracks.size());
        if (!autoRepeatTrackListLength || IsSubgridIn(direction))
        {
          return 0;
        }
        auto needsToFulfillMinimumSize = false;
        if (!availableSize)
        {
          auto containedSize = ExplicitIntrinsicSize(direction);
          if (!maxSize && !minSize && !containedSize)
          {
            return autoRepeatTrackListLength;
          }
          needsToFulfillMinimumSize = !maxSize && !containedSize;
          availableSize =
            std::max({minSize.value_or(0_lu), maxSize.value_or(0_lu), containedSize.value_or(0_lu)});
          if (maxSize && *maxSize < *availableSize)
          {
            availableSize = std::max(minSize.value_or(0_lu), *maxSize);
          }
        }
        auto zoom = _style.UsedZoomForLength();
        auto autoRepeatTracksSize = 0_lu;
        for (const auto &autoTrackSize : autoRepeatTracks)
        {
          const auto &minBreadth = autoTrackSize.MinTrackBreadth();
          const auto &maxBreadth = autoTrackSize.MaxTrackBreadth();
          auto hasDefiniteMax = maxBreadth.IsLength() && !maxBreadth.IsContentSized();
          auto hasDefiniteMin = minBreadth.IsLength() && !minBreadth.IsContentSized();
          auto evaluate = [&](const css::computed::GridTrackBreadth &breadth)
          {
            return css::ToUsedKeywordsAsZero<LayoutUnit>(breadth.Length(), *availableSize, zoom);
          };
          autoRepeatTracksSize += hasDefiniteMax && hasDefiniteMin
                                    ? std::max(evaluate(minBreadth), evaluate(maxBreadth))
                                  : hasDefiniteMax ? evaluate(maxBreadth)
                                                   : evaluate(minBreadth);
        }
        // At least 1px, so as not to divide by zero.
        autoRepeatTracksSize = std::max(1_lu, autoRepeatTracksSize);
        // There's always at least one repetition.
        auto tracksSize = autoRepeatTracksSize;
        for (const auto &track : tracks.Sizes)
        {
          auto hasDefiniteMax =
            track.MaxTrackBreadth().IsLength() && !track.MaxTrackBreadth().IsContentSized();
          tracksSize += css::ToUsedKeywordsAsZero<LayoutUnit>(
            hasDefiniteMax ? track.MaxTrackBreadth().Length() : track.MinTrackBreadth().Length(),
            *availableSize, zoom);
        }
        // The gaps as if it repeated once; those between repetitions come with them.
        auto gapSize = GridGap(direction, availableSize);
        tracksSize += gapSize * static_cast<int>(tracks.Sizes.size() + autoRepeatTrackListLength - 1);
        auto freeSpace = *availableSize - tracksSize;
        if (freeSpace <= 0)
        {
          return autoRepeatTrackListLength;
        }
        auto autoRepeatSizeWithGap =
          autoRepeatTracksSize + gapSize * static_cast<int>(autoRepeatTrackListLength);
        auto repetitions = 1 + (freeSpace / autoRepeatSizeWithGap).ToUnsigned();
        freeSpace -= autoRepeatSizeWithGap * static_cast<int>(repetitions - 1);
        // With only a min size, enough repetitions to fill it.
        if (needsToFulfillMinimumSize && freeSpace)
        {
          ++repetitions;
        }
        return repetitions * autoRepeatTrackListLength;
      }

      KRYS_NODISCARD uint32 ClampAutoRepeatTracks(GridTrackSizingDirection direction,
                                                  uint32 autoRepeatTracks) const noexcept
      {
        if (!autoRepeatTracks)
        {
          return 0;
        }
        auto insertionPoint = _style.GridTemplateList(direction).AutoRepeatInsertionPoint;
        auto maxTracks = static_cast<uint32>(css::computed::GridPosition::Max());
        if (!insertionPoint)
        {
          return std::min(autoRepeatTracks, maxTracks);
        }
        if (insertionPoint >= maxTracks)
        {
          return 0;
        }
        return std::min(autoRepeatTracks, maxTracks - insertionPoint);
      }

      KRYS_NODISCARD uint32 AutoRepeatTracks(GridTrackSizingDirection direction) const noexcept
      {
        return direction == GridTrackSizingDirection::Columns ? _autoRepeatColumns : _autoRepeatRows;
      }

      /// @brief The `auto-fit` tracks no item is in, which collapse.
      KRYS_NODISCARD List<uint32> EmptyTracksForAutoRepeat(GridTrackSizingDirection direction) const noexcept
      {
        List<uint32> emptyTracks;
        // `auto-fit` is `auto-fill` in a masonry container's grid axis.
        if (_style.GridTemplateList(direction).AutoRepeatType != css::computed::AutoRepeatType::Fit
            || _masonryAxis == GridSizerOrthogonal(direction))
        {
          return emptyTracks;
        }
        auto first =
          _style.GridTemplateList(direction).AutoRepeatInsertionPoint + _grid.ExplicitGridStart(direction);
        for (auto trackIndex = first; trackIndex < first + AutoRepeatTracks(direction); ++trackIndex)
        {
          GridSizerIterator iterator(_grid, direction, trackIndex);
          if (!_grid.HasGridItems() || !iterator.NextGridItem())
          {
            emptyTracks.push_back(trackIndex);
          }
        }
        return emptyTracks;
      }

      void PlaceSpecifiedMajorAxisItems(const List<const ElementBox *> &items) noexcept
      {
        auto majorAxis = AutoPlacementMajorAxisDirection();
        auto minorAxis = GridSizerOrthogonal(majorAxis);
        auto isDense = _style.GridAutoFlow().IsDense();
        // The last auto-placed item's position on each major axis track, for sparse packing.
        HashMap<uint32, uint32> minorAxisCursors;
        for (const auto *item : items)
        {
          auto majorAxisPositions = _grid.Area(*item).Span(majorAxis);
          auto minorAxisSpanSize = SpanSizeForAutoPlacedItem(*item, minorAxis);
          auto majorAxisInitialPosition = majorAxisPositions.StartLine();
          auto cursor = minorAxisCursors.find(majorAxisInitialPosition);
          GridSizerIterator iterator(_grid, majorAxis, majorAxisPositions.StartLine(),
                                     isDense || cursor == minorAxisCursors.end() ? 0 : cursor->second);
          auto emptyArea = iterator.NextEmptyGridArea(majorAxisPositions.IntegerSpan(), minorAxisSpanSize);
          if (!emptyArea)
          {
            emptyArea = EmptyAreaOutsideGrid(*item, majorAxis, majorAxisPositions);
          }
          emptyArea = _grid.Insert(*item, *emptyArea);
          if (!isDense)
          {
            minorAxisCursors.insert_or_assign(majorAxisInitialPosition,
                                              majorAxis == GridTrackSizingDirection::Columns
                                                ? emptyArea->Rows.StartLine()
                                                : emptyArea->Columns.StartLine());
          }
        }
      }

      void PlaceAutoMajorAxisItems(const List<const ElementBox *> &items) noexcept
      {
        // The auto-placement cursor's row and column.
        auto cursor = Pair<uint32, uint32> {0, 0};
        auto isDense = _style.GridAutoFlow().IsDense();
        for (const auto *item : items)
        {
          PlaceAutoMajorAxisItem(*item, cursor);
          if (isDense)
          {
            cursor = {0, 0};
          }
        }
      }

      void PlaceAutoMajorAxisItem(const ElementBox &item, Pair<uint32, uint32> &cursor) noexcept
      {
        auto majorAxis = AutoPlacementMajorAxisDirection();
        auto minorAxis = GridSizerOrthogonal(majorAxis);
        auto majorAxisSpanSize = SpanSizeForAutoPlacedItem(item, majorAxis);
        auto endOfMajorAxis = _grid.NumTracks(majorAxis);
        auto majorAxisCursor = majorAxis == GridTrackSizingDirection::Columns ? cursor.second : cursor.first;
        auto minorAxisCursor = majorAxis == GridTrackSizingDirection::Columns ? cursor.first : cursor.second;
        auto emptyArea = Maybe<GridArea> {};
        auto minorAxisPositions = _grid.Area(item).Span(minorAxis);
        if (minorAxisPositions.IsTranslatedDefinite())
        {
          // On the next major axis track if its minor axis position is before the cursor.
          if (minorAxisPositions.StartLine() < minorAxisCursor)
          {
            ++majorAxisCursor;
          }
          if (majorAxisCursor < endOfMajorAxis)
          {
            GridSizerIterator iterator(_grid, minorAxis, minorAxisPositions.StartLine(), majorAxisCursor);
            emptyArea = iterator.NextEmptyGridArea(minorAxisPositions.IntegerSpan(), majorAxisSpanSize);
          }
          if (!emptyArea)
          {
            emptyArea = EmptyAreaOutsideGrid(item, minorAxis, minorAxisPositions);
          }
        }
        else
        {
          auto minorAxisSpanSize = SpanSizeForAutoPlacedItem(item, minorAxis);
          for (auto majorAxisIndex = majorAxisCursor; majorAxisIndex < endOfMajorAxis; ++majorAxisIndex)
          {
            GridSizerIterator iterator(_grid, majorAxis, majorAxisIndex, minorAxisCursor);
            emptyArea = iterator.NextEmptyGridArea(majorAxisSpanSize, minorAxisSpanSize);
            if (emptyArea)
            {
              // It mustn't grow the grid in the minor axis here: the explicit grid already did.
              auto minorAxisFinalPosition = minorAxis == GridTrackSizingDirection::Columns
                                              ? emptyArea->Columns.EndLine()
                                              : emptyArea->Rows.EndLine();
              if (minorAxisFinalPosition <= _grid.NumTracks(minorAxis))
              {
                break;
              }
              emptyArea = null;
            }
            // The next major axis track starts at the start of the minor axis.
            minorAxisCursor = 0;
          }
          if (!emptyArea)
          {
            emptyArea = EmptyAreaOutsideGrid(item, minorAxis,
                                             GridSpan::TranslatedDefiniteGridSpan(0, minorAxisSpanSize));
          }
        }
        emptyArea = _grid.Insert(item, *emptyArea);
        cursor = {emptyArea->Rows.StartLine(), emptyArea->Columns.StartLine()};
      }

#pragma endregion

#pragma region Track sizes

      KRYS_NODISCARD List<GridTrack> &Tracks(GridTrackSizingDirection direction) noexcept
      {
        return direction == GridTrackSizingDirection::Columns ? _columns : _rows;
      }

      KRYS_NODISCARD const List<GridTrack> &Tracks(GridTrackSizingDirection direction) const noexcept
      {
        return direction == GridTrackSizingDirection::Columns ? _columns : _rows;
      }

      KRYS_NODISCARD Maybe<LayoutUnit> AvailableSpace(GridTrackSizingDirection direction) const noexcept
      {
        return direction == GridTrackSizingDirection::Columns ? _availableSpaceColumns : _availableSpaceRows;
      }

      KRYS_NODISCARD Maybe<LayoutUnit> AvailableSpace() const noexcept
      {
        return AvailableSpace(_direction);
      }

      KRYS_NODISCARD Maybe<LayoutUnit> FreeSpace(GridTrackSizingDirection direction) const noexcept
      {
        return direction == GridTrackSizingDirection::Columns ? _freeSpaceColumns : _freeSpaceRows;
      }

      void SetFreeSpace(GridTrackSizingDirection direction, Maybe<LayoutUnit> freeSpace) noexcept
      {
        (direction == GridTrackSizingDirection::Columns ? _freeSpaceColumns : _freeSpaceRows) = freeSpace;
      }

      KRYS_NODISCARD LayoutUnit GridGap(GridTrackSizingDirection direction,
                                        Maybe<LayoutUnit> availableSize) const noexcept
      {
        const auto &gap = _style.Gap(direction);
        if (gap.IsNormal())
        {
          if (IsSubgridIn(direction))
          {
            return DirectionInParent(direction) == GridTrackSizingDirection::Columns
                     ? _subgridParent->ColumnGap
                     : _subgridParent->RowGap;
          }
          return 0_lu;
        }
        return css::ToUsedKeywordsAsZero<LayoutUnit>(gap, availableSize.value_or(0_lu),
                                                     _style.UsedZoomForLength());
      }

      KRYS_NODISCARD const List<uint32> &EmptyTracks(GridTrackSizingDirection direction) const noexcept
      {
        return direction == GridTrackSizingDirection::Columns ? _emptyColumns : _emptyRows;
      }

      KRYS_NODISCARD bool IsEmptyAutoRepeatTrack(GridTrackSizingDirection direction,
                                                 uint32 track) const noexcept
      {
        return std::ranges::binary_search(EmptyTracks(direction), track);
      }

      KRYS_NODISCARD uint32 NonCollapsedTracks(GridTrackSizingDirection direction) const noexcept
      {
        return static_cast<uint32>(Tracks(direction).size() - EmptyTracks(direction).size());
      }

      /// @brief The gaps in @p span tracks from @p startLine: none around collapsed tracks but one between
      /// the tracks either side of them, and none at the grid's edges.
      KRYS_NODISCARD LayoutUnit GuttersSize(GridTrackSizingDirection direction, uint32 startLine, uint32 span,
                                            Maybe<LayoutUnit> availableSize) const noexcept
      {
        if (span <= 1)
        {
          return 0_lu;
        }
        auto gap = GridGap(direction, availableSize);
        const auto &emptyTracks = EmptyTracks(direction);
        if (emptyTracks.empty())
        {
          return gap * static_cast<int>(span - 1);
        }
        auto gapAccumulator = 0_lu;
        auto endLine = startLine + span;
        for (auto line = startLine; line < endLine - 1; ++line)
        {
          if (!IsEmptyAutoRepeatTrack(direction, line))
          {
            gapAccumulator += gap;
          }
        }
        // The loop adds one gap too many for collapsed tracks at the end.
        if (gapAccumulator && IsEmptyAutoRepeatTrack(direction, endLine - 1))
        {
          gapAccumulator -= gap;
        }
        // Starting on a collapsed track, the gap before it counts if a track before it isn't collapsed.
        size_t nonEmptyTracksBeforeStartLine = 0;
        if (startLine && IsEmptyAutoRepeatTrack(direction, startLine))
        {
          nonEmptyTracksBeforeStartLine = startLine;
          for (auto it = emptyTracks.begin(); *it != startLine; ++it)
          {
            --nonEmptyTracksBeforeStartLine;
          }
          if (nonEmptyTracksBeforeStartLine)
          {
            gapAccumulator += gap;
          }
        }
        // Ending on a collapsed track, the gap after it counts if a track after it isn't collapsed.
        if (IsEmptyAutoRepeatTrack(direction, endLine - 1))
        {
          auto nonEmptyTracksAfterEndLine = _grid.NumTracks(direction) - endLine;
          auto current = std::ranges::lower_bound(emptyTracks, endLine - 1);
          for (auto it = current + 1; it != emptyTracks.end(); ++it)
          {
            --nonEmptyTracksAfterEndLine;
          }
          if (nonEmptyTracksAfterEndLine)
          {
            if (!nonEmptyTracksBeforeStartLine)
            {
              gapAccumulator += gap;
            }
          }
          else if (nonEmptyTracksBeforeStartLine)
          {
            gapAccumulator -= gap;
          }
        }
        return gapAccumulator;
      }

      /// @brief The track size for track @p translatedIndex as specified: an explicit track's, or an implicit
      /// one's from the auto track list.
      KRYS_NODISCARD const css::computed::GridTrackSize &
        RawGridTrackSize(GridTrackSizingDirection direction, uint32 translatedIndex) const noexcept
      {
        const auto &autoTrackStyles = _style.GridAutoList(direction);
        const auto &templateList = _style.GridTemplateList(direction);
        const auto &trackStyles = templateList.Sizes;
        const auto &autoRepeatTrackStyles = templateList.AutoRepeatSizes;
        auto insertionPoint = templateList.AutoRepeatInsertionPoint;
        auto autoRepeatTracksCount = AutoRepeatTracks(direction);
        auto explicitTracksCount = static_cast<uint32>(trackStyles.size()) + autoRepeatTracksCount;
        auto untranslatedIndex =
          static_cast<int>(translatedIndex) - static_cast<int>(_grid.ExplicitGridStart(direction));
        auto autoTrackStylesSize = static_cast<int>(autoTrackStyles.size());
        if (untranslatedIndex < 0)
        {
          // The first implicit track before the explicit grid gets the last auto track size, and so on.
          auto index = untranslatedIndex % autoTrackStylesSize;
          index += index ? autoTrackStylesSize : 0;
          return autoTrackStyles[static_cast<size_t>(index)];
        }
        if (static_cast<uint32>(untranslatedIndex) >= explicitTracksCount)
        {
          return autoTrackStyles[(static_cast<uint32>(untranslatedIndex) - explicitTracksCount)
                                 % static_cast<uint32>(autoTrackStylesSize)];
        }
        auto index = static_cast<uint32>(untranslatedIndex);
        if (!autoRepeatTracksCount || index < insertionPoint)
        {
          return trackStyles[index];
        }
        if (index < insertionPoint + autoRepeatTracksCount)
        {
          return autoRepeatTrackStyles[(index - insertionPoint) % autoRepeatTrackStyles.size()];
        }
        return trackStyles[index - autoRepeatTracksCount];
      }

      /// @brief The track size the algorithm uses: percentages with no definite space and flexible minimums
      /// as auto.
      KRYS_NODISCARD css::computed::GridTrackSize
        CalculateGridTrackSize(GridTrackSizingDirection direction, uint32 translatedIndex) const noexcept
      {
        // An empty auto-fit track collapses.
        if (IsEmptyAutoRepeatTrack(direction, translatedIndex))
        {
          return css::computed::GridTrackSize {0_css_px};
        }
        const auto &trackSize = RawGridTrackSize(direction, translatedIndex);
        if (trackSize.IsFitContent())
        {
          if (GridSizerBreadthIsAuto(trackSize.FitContentTrackLength(), AvailableSpace(direction)))
          {
            return css::computed::GridTrackSize::MinMax {
              {css::computed::GridTrackBreadth {css::keywords::Auto {}},
               css::computed::GridTrackBreadth {css::keywords::MaxContent {}}}};
          }
          return trackSize;
        }
        auto minTrackBreadth = trackSize.MinTrackBreadth();
        auto maxTrackBreadth = trackSize.MaxTrackBreadth();
        if (GridSizerBreadthIsAuto(trackSize.MinTrackBreadth(), AvailableSpace(direction)))
        {
          minTrackBreadth = css::keywords::Auto {};
        }
        if (GridSizerBreadthIsAuto(trackSize.MaxTrackBreadth(), AvailableSpace(direction)))
        {
          maxTrackBreadth = css::keywords::Auto {};
        }
        // A flexible minimum is an automatic one.
        if (minTrackBreadth.IsFlex())
        {
          minTrackBreadth = css::keywords::Auto {};
        }
        return css::computed::GridTrackSize::MinMax {
          {krys::move(minTrackBreadth), krys::move(maxTrackBreadth)}};
      }

      KRYS_NODISCARD LayoutUnit InitialBaseSize(const css::computed::GridTrackSize &trackSize) const noexcept
      {
        const auto &gridLength = trackSize.MinTrackBreadth();
        if (gridLength.IsFlex())
        {
          return 0_lu;
        }
        const auto &trackLength = gridLength.Length();
        if (trackLength.IsSpecified())
        {
          return GridSizerTrackLength(trackLength, std::max(AvailableSpace().value_or(0_lu), 0_lu), _style);
        }
        return 0_lu;
      }

      KRYS_NODISCARD LayoutUnit InitialGrowthLimit(const css::computed::GridTrackSize &trackSize,
                                                   LayoutUnit baseSize) const noexcept
      {
        const auto &gridLength = trackSize.MaxTrackBreadth();
        if (gridLength.IsFlex())
        {
          return trackSize.MinTrackBreadth().IsContentSized() ? LayoutUnit(infinity) : baseSize;
        }
        const auto &trackLength = gridLength.Length();
        if (trackLength.IsSpecified())
        {
          return GridSizerTrackLength(trackLength, std::max(AvailableSpace().value_or(0_lu), 0_lu), _style);
        }
        return LayoutUnit(infinity);
      }

      /// @brief Whether its size containment sizes its content along @p direction: columns with size or
      /// inline-size containment, rows with size containment.
      KRYS_NODISCARD bool ChecksExplicitIntrinsicSize(GridTrackSizingDirection direction) const noexcept
      {
        return direction == GridTrackSizingDirection::Columns ? _containment.Size || _containment.InlineSize
                                                              : _containment.Size;
      }

      /// @brief The size its size containment gives its content along @p direction, if any.
      KRYS_NODISCARD Maybe<LayoutUnit>
        ExplicitIntrinsicSize(GridTrackSizingDirection direction) const noexcept
      {
        if (!ChecksExplicitIntrinsicSize(direction))
        {
          return null;
        }
        return direction == GridTrackSizingDirection::Columns ? _containment.Width : _containment.Height;
      }

      /// @brief Whether track @p trackIndex along @p direction is an `auto-fit` one that size containment
      /// leaves out of its sizes.
      KRYS_NODISCARD bool IsContainedAutoFitTrack(GridTrackSizingDirection direction,
                                                  size_t trackIndex) const noexcept
      {
        if (!ChecksExplicitIntrinsicSize(direction)
            || _style.GridTemplateList(direction).AutoRepeatType != css::computed::AutoRepeatType::Fit)
        {
          return false;
        }
        auto first =
          _style.GridTemplateList(direction).AutoRepeatInsertionPoint + _grid.ExplicitGridStart(direction);
        return trackIndex >= first && trackIndex < first + AutoRepeatTracks(direction);
      }

      KRYS_NODISCARD LayoutUnit TrackBasedSize(GridTrackSizingDirection direction,
                                               bool leavesOutContainedAutoFit = false) const noexcept
      {
        if (_masonryAxis == direction)
        {
          return _masonryContentSize;
        }
        const auto &tracks = Tracks(direction);
        auto size = 0_lu;
        for (size_t index = 0; index < tracks.size(); ++index)
        {
          if (leavesOutContainedAutoFit && IsContainedAutoFitTrack(direction, index))
          {
            continue;
          }
          size += tracks[index].BaseSize();
        }
        return size
               + GuttersSize(direction, 0, static_cast<uint32>(tracks.size()), AvailableSpace(direction));
      }

      KRYS_NODISCARD css::used::ContentAlignment
        ContentAlignment(GridTrackSizingDirection direction) const noexcept
      {
        auto normalBehavior = css::used::ContentAlignment {css::used::ContentPosition::Normal,
                                                           css::used::ContentDistribution::Stretch};
        if (direction == GridTrackSizingDirection::Columns)
        {
          return css::ToUsed<css::used::ContentAlignment>(
            _style.JustifyContent(), normalBehavior,
            css::used::ContentAlignmentContext {LogicalBoxAxis::Inline, _style.GetWritingMode()});
        }
        return css::ToUsed<css::used::ContentAlignment>(
          _style.AlignContent(), normalBehavior,
          css::used::ContentAlignmentContext {LogicalBoxAxis::Block, _style.GetWritingMode()});
      }

      /// @brief Where `justify-content` or `align-content` put the first track and the space they put
      /// between tracks, with @p availableFreeSpace left.
      /// @see https://drafts.csswg.org/css-align-3/#distribution-grid
      KRYS_NODISCARD GridSizerContentOffsets ContentPositionAndDistributionOffset(
        GridTrackSizingDirection direction, LayoutUnit availableFreeSpace,
        uint32 numberOfGridTracks) const noexcept
      {
        if (IsSubgridIn(direction))
        {
          return {};
        }
        auto alignment = ContentAlignment(direction);
        auto distribution = alignment.Distribution();
        if (distribution != css::used::ContentDistribution::Default && availableFreeSpace > 0)
        {
          switch (distribution)
          {
            case css::used::ContentDistribution::SpaceBetween:
              if (numberOfGridTracks >= 2)
              {
                return {0_lu, availableFreeSpace / static_cast<int>(numberOfGridTracks - 1)};
              }
              break;
            case css::used::ContentDistribution::SpaceAround:
              if (numberOfGridTracks >= 1)
              {
                auto spaceBetweenTracks = availableFreeSpace / static_cast<int>(numberOfGridTracks);
                return {spaceBetweenTracks / 2, spaceBetweenTracks};
              }
              break;
            case css::used::ContentDistribution::SpaceEvenly:
            {
              auto space = availableFreeSpace / static_cast<int>(numberOfGridTracks + 1);
              return {space, space};
            }
            default: break;
          }
        }
        // The distribution's fallback.
        auto fallbackOverflow = css::used::OverflowAlignment::Default;
        auto fallbackPosition = css::used::ContentPosition::Start;
        if (distribution == css::used::ContentDistribution::SpaceAround
            || distribution == css::used::ContentDistribution::SpaceEvenly)
        {
          fallbackOverflow = css::used::OverflowAlignment::Safe;
          fallbackPosition = css::used::ContentPosition::Center;
        }
        if (availableFreeSpace <= 0
            && (alignment.Overflow() == css::used::OverflowAlignment::Safe
                || fallbackOverflow == css::used::OverflowAlignment::Safe))
        {
          return {};
        }
        auto position =
          distribution == css::used::ContentDistribution::Default ? alignment.Position() : fallbackPosition;
        switch (position)
        {
          case css::used::ContentPosition::Center: return {availableFreeSpace / 2, 0_lu};
          case css::used::ContentPosition::End:    return {availableFreeSpace, 0_lu};
          default:                                 return {};
        }
      }

      KRYS_NODISCARD GridAxisLayout AxisLayout(GridTrackSizingDirection direction,
                                               LayoutUnit contentSize) const noexcept
      {
        const auto &tracks = Tracks(direction);
        const auto &offsets =
          direction == GridTrackSizingDirection::Columns ? _offsetBetweenColumns : _offsetBetweenRows;
        auto layout = GridAxisLayout {};
        layout.Gap = GridGap(
          direction, _style.Gap(direction).IsPercentOrCalculated() ? Maybe<LayoutUnit>(contentSize) : null);
        layout.DistributionOffset = offsets.DistributionOffset;
        layout.CollapsedTracks = EmptyTracks(direction);
        layout.ExplicitStart = _grid.ExplicitGridStart(direction);
        layout.AutoRepeatCount = AutoRepeatTracks(direction);
        const auto &emptyTracks = layout.CollapsedTracks;
        auto numberOfLines = tracks.size() + 1;
        layout.Positions.resize(numberOfLines);
        layout.Positions[0] = offsets.PositionOffset;
        for (const auto &track : tracks)
        {
          layout.Sizes.push_back(track.UnclampedBaseSize());
          auto trackSize = CalculateGridTrackSize(direction, static_cast<uint32>(layout.AreFixed.size()));
          layout.AreFixed.push_back(!trackSize.HasIntrinsicMinTrackBreadth()
                                    && !trackSize.HasIntrinsicMaxTrackBreadth()
                                    && trackSize.MaxTrackBreadth().IsLength());
        }
        if (numberOfLines > 1)
        {
          // With collapsed tracks, the gaps go in after, as only the tracks around them show where they are.
          auto gap = emptyTracks.empty() ? layout.Gap : 0_lu;
          auto nextToLastLine = numberOfLines - 2;
          auto lastLine = numberOfLines - 1;
          for (size_t i = 0; i < nextToLastLine; ++i)
          {
            layout.Positions[i + 1] =
              layout.Positions[i] + offsets.DistributionOffset + layout.Sizes[i] + gap;
          }
          layout.Positions[lastLine] = layout.Positions[nextToLastLine] + layout.Sizes[nextToLastLine];
          if (_masonryAxis == direction)
          {
            layout.Positions[lastLine] = layout.Positions[0] + _masonryContentSize;
          }
          // Collapsed tracks' gaps coincide, and at the grid's edges are none.
          if (!emptyTracks.empty())
          {
            auto remainingEmptyTracks = emptyTracks.size();
            auto offsetAccumulator = 0_lu;
            auto gapAccumulator = 0_lu;
            for (uint32 i = 1; i < lastLine; ++i)
            {
              if (IsEmptyAutoRepeatTrack(direction, i - 1))
              {
                --remainingEmptyTracks;
                offsetAccumulator += offsets.DistributionOffset;
              }
              else
              {
                // Once for any number of collapsed tracks between two that aren't.
                auto allRemainingTracksAreEmpty = remainingEmptyTracks == lastLine - i;
                if (!allRemainingTracksAreEmpty || !IsEmptyAutoRepeatTrack(direction, i))
                {
                  gapAccumulator += layout.Gap;
                }
              }
              layout.Positions[i] += gapAccumulator - offsetAccumulator;
            }
            layout.Positions[lastLine] += gapAccumulator - offsetAccumulator;
          }
        }
        return layout;
      }

#pragma endregion

#pragma region Contributions

      KRYS_NODISCARD LayoutUnit ComputeGridSpanSize(const List<GridTrack> &tracks, const GridSpan &span,
                                                    Maybe<LayoutUnit> itemOffset,
                                                    LayoutUnit gutters) const noexcept
      {
        auto size = 0_lu;
        for (auto trackPosition : span)
        {
          size += tracks[trackPosition].BaseSize();
        }
        return size + gutters + static_cast<int>(span.IntegerSpan() - 1) * itemOffset.value_or(0_lu);
      }

      /// @brief An estimate of @p item's grid area in @p direction before its tracks are sized: its fixed
      /// tracks', or in the inline axis, at least its maximum content width.
      KRYS_NODISCARD Maybe<LayoutUnit>
        EstimatedGridAreaBreadth(const ElementBox &item, GridTrackSizingDirection direction) const noexcept
      {
        auto span = AreaOf(item).Span(direction);
        auto gridAreaSize = 0_lu;
        auto gridAreaIsIndefinite = false;
        auto availableSize = AvailableSpace(direction);
        for (auto trackPosition : span)
        {
          auto trackSize = RawGridTrackSize(direction, trackPosition);
          const auto &maxTrackSize = trackSize.MaxTrackBreadth();
          if (maxTrackSize.IsContentSized() || maxTrackSize.IsFlex()
              || GridSizerBreadthIsAuto(maxTrackSize, availableSize))
          {
            gridAreaIsIndefinite = true;
          }
          else
          {
            gridAreaSize += GridSizerTrackLength(maxTrackSize.Length(), availableSize, _style);
          }
        }
        gridAreaSize += GuttersSize(direction, span.StartLine(), span.IntegerSpan(), availableSize);
        if (gridAreaIsIndefinite)
        {
          return direction == GridTrackSizingDirection::Columns && !IsInOrthogonalSubgrid(item)
                   ? Maybe<LayoutUnit>(std::max(WidthsOf(item, true).Maximum, gridAreaSize))
                   : null;
        }
        return gridAreaSize;
      }

      /// @brief @p item's grid area in @p direction as sized so far: on a first pass, estimated in the axis
      /// not yet sized, or with the content distribution's space in the columns while sizing the rows.
      KRYS_NODISCARD Maybe<LayoutUnit> GridAreaBreadth(const ElementBox &item,
                                                       GridTrackSizingDirection direction) const noexcept
      {
        // Along the masonry axis, the container's content box's, as the render tree has it.
        if (_masonryAxis == direction)
        {
          return AvailableSpace(direction);
        }
        auto addContentAlignmentOffset =
          direction == GridTrackSizingDirection::Columns && _state == GridSizerState::RowSizingFirstIteration;
        if (direction == GridTrackSizingDirection::Rows
            && (_state == GridSizerState::ColumnSizingFirstIteration
                || _state == GridSizerState::ColumnSizingSecondIteration))
        {
          if (_state == GridSizerState::ColumnSizingFirstIteration)
          {
            return EstimatedGridAreaBreadth(item, GridTrackSizingDirection::Rows);
          }
          addContentAlignmentOffset = true;
        }
        auto span = AreaOf(item).Span(direction);
        const auto &offsets =
          direction == GridTrackSizingDirection::Columns ? _offsetBetweenColumns : _offsetBetweenRows;
        return ComputeGridSpanSize(
          Tracks(direction), span,
          addContentAlignmentOffset ? Maybe<LayoutUnit>(offsets.DistributionOffset) : null,
          GuttersSize(direction, span.StartLine(), span.IntegerSpan(), AvailableSpace(direction)));
      }

      /// @brief @p item's row area's height as far as it's known while the columns are sized, less what the
      /// subgrids between it and this grid take of it; none if they size its rows. @p isEstimate gives the
      /// first pass's estimate.
      KRYS_NODISCARD Maybe<LayoutUnit> RowAreaHeight(const ElementBox &item,
                                                     bool isEstimate = false) const noexcept
      {
        auto nested = _nestedItems.find(&item);
        auto rows = DirectionFor(item, GridTrackSizingDirection::Rows);
        if (nested != _nestedItems.end() && !nested->second.In(rows))
        {
          return null;
        }
        auto height = isEstimate ? EstimatedGridAreaBreadth(item, rows) : GridAreaBreadth(item, rows);
        if (height && nested != _nestedItems.end())
        {
          *height -= NestedExtraMargin(nested->second, rows).first;
        }
        return height;
      }

      /// @brief Whether @p predicate holds for an item whose widths size the columns: this grid's own, but
      /// for the subgrids that take its columns, and theirs.
      KRYS_NODISCARD bool AnyItemInColumns(const auto &predicate) const noexcept
      {
        // With size containment, none do.
        if (_containment.Size)
        {
          return false;
        }
        return std::ranges::any_of(_items,
                                   [&](const ElementBox *item)
                                   {
                                     return !GridSubgridAxis(_container, *item,
                                                             GridTrackSizingDirection::Columns)
                                            && predicate(*item);
                                   })
               || std::ranges::any_of(
                 _nestedItems,
                 [&](const auto &nested)
                 {
                   return nested.second.InColumns
                          && !GridSubgridAxis(nested.first->Parent(), *nested.first,
                                              DirectionFor(*nested.first, GridTrackSizingDirection::Columns))
                          && predicate(*nested.first);
                 });
      }

      KRYS_NODISCARD bool AnyWidthsMayDependOnHeight() const noexcept
      {
        return AnyItemInColumns(
          [&](const ElementBox &item)
          { return IsInOrthogonalSubgrid(item) || _measurer.WidthsMayDependOnHeight(item); });
      }

      /// @brief Whether an item's widths, in its row area now that the rows are sized, aren't those the
      /// columns were sized for.
      KRYS_NODISCARD bool AnyWidthsChangeWithRows() const noexcept
      {
        return AnyItemInColumns(
          [&](const ElementBox &item)
          {
            // Its height sizes the columns, laid out along the rows.
            if (IsInOrthogonalSubgrid(item))
            {
              auto known = _areaWidthsLaidOutIn.find(&item);
              return known == _areaWidthsLaidOutIn.end() || known->second != ColumnAreaWidth(item);
            }
            if (!_measurer.WidthsMayDependOnHeight(item))
            {
              return false;
            }
            auto estimate = RowAreaHeight(item, true);
            auto height = RowAreaHeight(item);
            if (estimate == height)
            {
              return false;
            }
            if (auto width = _measurer.OrthogonalWidth(item, estimate))
            {
              return width != _measurer.OrthogonalWidth(item, height);
            }
            auto before = _measurer.PreferredWidths(item, estimate);
            auto after = _measurer.PreferredWidths(item, height);
            return before.Minimum != after.Minimum || before.Maximum != after.Maximum;
          });
      }

      /// @brief @p item's column area's width: a nested item's less what the subgrids between take of it; or
      /// if its columns aren't this grid's, as the subgrid it's in sizes its own in its column area here.
      KRYS_NODISCARD LayoutUnit ColumnAreaWidth(const ElementBox &item) const noexcept
      {
        auto nested = _nestedItems.find(&item);
        auto columns = DirectionFor(item, GridTrackSizingDirection::Columns);
        if (nested == _nestedItems.end() || nested->second.In(columns))
        {
          auto width = GridAreaBreadth(item, columns);
          if (!width && columns == GridTrackSizingDirection::Rows)
          {
            // The rows it's laid out along aren't sized yet, so it's as wide as it would like.
            return _measurer.PreferredWidths(item, null).Maximum
                   + _measurer.Margins(item, GridTrackSizingDirection::Columns, 0_lu);
          }
          return nested == _nestedItems.end()
                   ? width.value_or(0_lu)
                   : width.value_or(0_lu) - NestedExtraMargin(nested->second, columns).first;
        }
        const auto &subgridBox = *nested->second.Subgrid;
        auto &subgrid = *_subgrids.find(&subgridBox)->second.Sizer;
        auto areaWidth = ColumnAreaWidth(subgridBox);
        auto widthAxis = css::GridDirectionAlong(_style.GetWritingMode(), subgridBox.Style().GetWritingMode(),
                                                 GridTrackSizingDirection::Columns);
        const auto &laidOut = LayOut(subgridBox, areaWidth);
        auto contentWidth = (widthAxis == GridTrackSizingDirection::Columns ? laidOut.Width : laidOut.Height)
                            - _measurer.BorderAndPadding(subgridBox, widthAxis, areaWidth);
        subgrid.SizeColumnsForParent(contentWidth);
        return subgrid.ColumnAreaWidth(item);
      }

      /// @brief Sizes the columns in @p contentWidth, for the items of this subgrid of a parent grid sizing
      /// its rows, unless they're sized for it already.
      void SizeColumnsForParent(LayoutUnit contentWidth) noexcept
      {
        if (_columnsSizedForParentWidth == contentWidth)
        {
          return;
        }
        _columnsSizedForParentWidth = contentWidth;
        _state = GridSizerState::ColumnSizingFirstIteration;
        Run(GridTrackSizingDirection::Columns, true, contentWidth);
      }

      KRYS_NODISCARD static bool HasPercentageMargins(const ElementBox &item) noexcept
      {
        const auto &style = item.Style();
        return style.MarginTop().IsPercentOrCalculated() || style.MarginRight().IsPercentOrCalculated()
               || style.MarginBottom().IsPercentOrCalculated() || style.MarginLeft().IsPercentOrCalculated();
      }

      KRYS_NODISCARD LayoutUnit ItemMargins(const ElementBox &item,
                                            GridTrackSizingDirection direction) const noexcept
      {
        // Percentages are of the column area's width once the columns are sized, as the render tree resolves
        // them while sizing the rows, and of nothing before. A nested item's include what the subgrids
        // between take of its area.
        // Only they need that width: it takes laying out the subgrid that a nested item is in.
        auto areaWidth = direction == GridTrackSizingDirection::Rows && HasPercentageMargins(item)
                           ? ColumnAreaWidth(item)
                           : 0_lu;
        auto margins = _measurer.Margins(item, direction, areaWidth);
        if (auto nested = _nestedItems.find(&item); nested != _nestedItems.end())
        {
          margins += NestedExtraMargin(nested->second, DirectionFor(item, direction)).first;
        }
        return margins;
      }

      /// @brief @p item laid out in a column area @p areaWidth wide, kept as its last layout.
      const GridLaidOutItem &LayOut(const ElementBox &item, LayoutUnit areaWidth) const noexcept
      {
        // Sizing tracks asks for it more than once, with nothing changed that the item's layout depends on.
        auto known = _areaWidthsLaidOutIn.find(&item);
        if (known == _areaWidthsLaidOutIn.end() || known->second != areaWidth)
        {
          _lastLayouts.insert_or_assign(&item, _measurer.LaidOut(item, areaWidth, null));
          _areaWidthsLaidOutIn.insert_or_assign(&item, areaWidth);
        }
        return _lastLayouts.find(&item)->second;
      }

      /// @brief @p item's minimum and maximum widths in its row area, as far as that's known; or as
      /// @p isEstimate has it.
      KRYS_NODISCARD GridItemWidths WidthsOf(const ElementBox &item, bool isEstimate = false) const noexcept
      {
        if (_measurer.WidthsMayDependOnHeight(item))
        {
          return _measurer.PreferredWidths(item, RowAreaHeight(item, isEstimate));
        }
        if (auto known = _widthsInAnyHeight.find(&item); known != _widthsInAnyHeight.end())
        {
          return known->second;
        }
        const auto widths = _measurer.PreferredWidths(item, null);
        _widthsInAnyHeight.insert_or_assign(&item, widths);
        return widths;
      }

      /// @brief Whether @p item is aligned by its baseline in either axis, which takes laying it out.
      KRYS_NODISCARD bool HasBaselinePreference(const ElementBox &item) const noexcept
      {
        const auto isBaseline = [&](GridTrackSizingDirection direction)
        {
          const auto position = GridItemSelfAlignment(item.Parent(), item, direction).Position();
          return position == css::used::SelfPosition::Baseline
                 || position == css::used::SelfPosition::LastBaseline;
        };
        return isBaseline(GridTrackSizingDirection::Rows) || isBaseline(GridTrackSizingDirection::Columns);
      }

      /// @brief @p item's height with its margins and baseline shim, laid out in its column area.
      KRYS_NODISCARD LayoutUnit LogicalHeightForItem(const ElementBox &item) const noexcept
      {
        const auto areaWidth = ColumnAreaWidth(item);
        const auto settled = _mayPreferBaselines && HasBaselinePreference(item)
                               ? null
                               : _measurer.SettledHeight(item, areaWidth);
        return (settled ? *settled : LayOut(item, areaWidth).Height)
               + ItemMargins(item, GridTrackSizingDirection::Rows) + BaselineShim(item, _direction);
      }

      /// @brief Whether @p item contributes nothing along the axis being sized: its inline axis, while the
      /// grid's inline-size containment sizes it as if empty in an indefinite size, as the render tree's
      /// indefinite size strategy has it.
      KRYS_NODISCARD bool ContributesNothing(const ElementBox &item) const noexcept
      {
        if (!_containment.InlineSize || _isDefinite)
        {
          return false;
        }
        auto orthogonal =
          item.Style().GetWritingMode().IsHorizontal() != _style.GetWritingMode().IsHorizontal();
        return (_direction == GridTrackSizingDirection::Columns) != orthogonal;
      }

      KRYS_NODISCARD LayoutUnit MinContentContribution(const ElementBox &item) const noexcept
      {
        if (ContributesNothing(item))
        {
          return 0_lu;
        }
        auto direction = DirectionFor(item, _direction);
        // An item in an orthogonal flow contributes to the rows along its own inline axis.
        if (direction == GridTrackSizingDirection::Rows)
        {
          if (auto widths = _measurer.OrthogonalPreferredWidths(item))
          {
            return widths->Minimum + ItemMargins(item, GridTrackSizingDirection::Rows)
                   + BaselineShim(item, _direction);
          }
        }
        // And to the columns as wide as it is laid out in its row area, as sized so far.
        if (direction == GridTrackSizingDirection::Columns && BlockLayoutIsOrthogonal(item))
        {
          return *_measurer.OrthogonalWidth(item, RowAreaHeight(item))
                 + ItemMargins(item, GridTrackSizingDirection::Columns) + BaselineShim(item, _direction);
        }
        if (direction == GridTrackSizingDirection::Columns)
        {
          auto widths = WidthsOf(item);
          // A fixed or max-content min width is at least the minimum.
          auto minLogicalWidth = 0_lu;
          const auto &minWidth =
            IsHorizontalAxis(_direction) ? item.Style().MinWidth() : item.Style().MinHeight();
          if (auto fixed = minWidth.TryFixed())
          {
            minLogicalWidth = LayoutUnit {fixed->ResolveZoom(item.Style().UsedZoomForLength())};
          }
          else if (minWidth.IsMaxContent())
          {
            minLogicalWidth = widths.Maximum;
          }
          return std::max(widths.Minimum, minLogicalWidth)
                 + ItemMargins(item, GridTrackSizingDirection::Columns) + BaselineShim(item, _direction);
        }
        return LogicalHeightForItem(item);
      }

      KRYS_NODISCARD LayoutUnit MaxContentContribution(const ElementBox &item) const noexcept
      {
        if (ContributesNothing(item))
        {
          return 0_lu;
        }
        auto direction = DirectionFor(item, _direction);
        if (direction == GridTrackSizingDirection::Rows)
        {
          if (auto widths = _measurer.OrthogonalPreferredWidths(item))
          {
            return widths->Maximum + ItemMargins(item, GridTrackSizingDirection::Rows)
                   + BaselineShim(item, _direction);
          }
        }
        if (direction == GridTrackSizingDirection::Columns)
        {
          if (BlockLayoutIsOrthogonal(item))
          {
            return *_measurer.OrthogonalWidth(item, RowAreaHeight(item))
                   + ItemMargins(item, GridTrackSizingDirection::Columns) + BaselineShim(item, _direction);
          }
          return WidthsOf(item).Maximum + ItemMargins(item, GridTrackSizingDirection::Columns)
                 + BaselineShim(item, _direction);
        }
        return LogicalHeightForItem(item);
      }

      /// @brief @p item's minimum contribution: its min size, or with an automatic one, its minimum content
      /// contribution, no more than its fixed tracks unless its borders, padding and margins need it.
      /// @see https://drafts.csswg.org/css-grid-2/#min-size-auto
      KRYS_NODISCARD LayoutUnit MinContribution(const ElementBox &item) const noexcept
      {
        if (ContributesNothing(item))
        {
          return 0_lu;
        }
        auto direction = DirectionFor(item, _direction);
        auto isRowAxis = direction == GridTrackSizingDirection::Columns;
        const auto &itemStyle = item.Style();
        auto isHorizontal = IsHorizontalAxis(_direction);
        const auto &itemSize = isHorizontal ? itemStyle.Width() : itemStyle.Height();
        if (!itemSize.IsAuto() && !itemSize.IsPercentOrCalculated())
        {
          return MinContentContribution(item);
        }
        const auto &itemMinSize = isHorizontal ? itemStyle.MinWidth() : itemStyle.MinHeight();
        auto baselineShim = BaselineShim(item, _direction);
        if (itemMinSize.IsAuto())
        {
          auto overflow = isHorizontal ? itemStyle.OverflowX() : itemStyle.OverflowY();
          if (overflow != css::computed::Overflow::Visible && overflow != css::computed::Overflow::Clip)
          {
            return 0_lu;
          }
          auto minSize = MinContentContribution(item);
          auto span = AreaOf(item).Span(_direction);
          auto maxBreadth = 0_lu;
          auto allFixed = true;
          for (auto trackPosition : span)
          {
            const auto &trackSize = Tracks(_direction)[trackPosition].CachedTrackSize();
            if (trackSize.MaxTrackBreadth().IsFlex() && span.IntegerSpan() > 1)
            {
              return 0_lu;
            }
            if (!trackSize.HasFixedMaxTrackBreadth())
            {
              allFixed = false;
            }
            else if (allFixed)
            {
              maxBreadth +=
                GridSizerTrackLength(trackSize.MaxTrackBreadth().Length(), AvailableSpace(), _style);
            }
          }
          if (!allFixed)
          {
            return minSize;
          }
          if (minSize > maxBreadth)
          {
            auto areaWidth = isRowAxis ? 0_lu : ColumnAreaWidth(item);
            minSize =
              std::max(maxBreadth, ItemMargins(item, direction)
                                     + _measurer.BorderAndPadding(item, direction, areaWidth) + baselineShim);
          }
          return minSize;
        }
        auto areaWidth = direction == _direction
                           ? GridAreaBreadth(item, GridTrackSizingDirection::Columns).value_or(0_lu)
                           : ColumnAreaWidth(item);
        return _measurer.MinSize(item, direction, areaWidth) + ItemMargins(item, direction) + baselineShim;
      }

#pragma endregion

#pragma region Absolutely positioned children

      /// @brief Gives @p layout the grid areas of the absolutely positioned boxes under @p parent whose
      /// containing block this grid is: its children's, and those of others placed in it by their style.
      /// @see https://drafts.csswg.org/css-grid-2/#abspos-items
      void CollectOutOfFlowItems(const ElementBox &parent, GridTrackLayout &layout) const noexcept
      {
        for (const auto *child = parent.FirstChild(); child; child = child->NextSibling())
        {
          const auto *box = DynamicDowncast<ElementBox>(*child);
          if (!box)
          {
            continue;
          }
          const auto &style = box->Style();
          if (box->IsOutOfFlowPositioned() && &box->OutOfFlowContainingBlock() == &_container
              && (&parent == &_container || !style.GridItemColumnStart().IsAuto()
                  || !style.GridItemColumnEnd().IsAuto() || !style.GridItemRowStart().IsAuto()
                  || !style.GridItemRowEnd().IsAuto()))
          {
            auto &outOfFlow = layout.OutOfFlowItems.emplace_back(GridOutOfFlowItem {box});
            OutOfFlowRange(*box, GridTrackSizingDirection::Columns, layout.Columns, outOfFlow.ColumnStart,
                           outOfFlow.ColumnEnd);
            OutOfFlowRange(*box, GridTrackSizingDirection::Rows, layout.Rows, outOfFlow.RowStart,
                           outOfFlow.RowEnd);
          }
          CollectOutOfFlowItems(*box, layout);
        }
      }

      /// @brief Where an absolutely positioned child's grid area starts and ends in @p direction, laid out in
      /// @p axis, from the content box's start: its lines' positions, except one that's auto or outside the
      /// grid, as the render tree has it. Its end is its last track's, before the gap and content
      /// distribution's space after it.
      void OutOfFlowRange(const ElementBox &child, GridTrackSizingDirection direction,
                          const GridAxisLayout &axis, Maybe<LayoutUnit> &start,
                          Maybe<LayoutUnit> &end) const noexcept
      {
        auto span = css::GridPositionsResolver::ResolveGridPositionsFromStyle(_placement, child.Style(), null,
                                                                              direction);
        if (span.IsIndefinite())
        {
          return;
        }
        auto lastLine = static_cast<int>(_grid.NumTracks(direction));
        auto explicitStart = static_cast<int>(_grid.ExplicitGridStart(direction));
        auto startLine = span.UntranslatedStartLine() + explicitStart;
        auto endLine = span.UntranslatedEndLine() + explicitStart;
        const auto &style = child.Style();
        auto startIsAuto = style.GridItemStart(direction).IsAuto() || startLine < 0 || startLine > lastLine;
        auto endIsAuto = style.GridItemEnd(direction).IsAuto() || endLine < 0 || endLine > lastLine;
        if (startIsAuto && endIsAuto)
        {
          return;
        }
        if (!startIsAuto)
        {
          start = axis.Positions[static_cast<size_t>(startLine)];
        }
        if (!endIsAuto)
        {
          auto position = axis.Positions[static_cast<size_t>(endLine)];
          if (endLine > 0 && endLine < lastLine)
          {
            position -= GuttersSize(direction, static_cast<uint32>(endLine - 1), 2, AvailableSpace(direction))
                        + axis.DistributionOffset;
          }
          end = position;
        }
      }

#pragma endregion

#pragma region Baseline alignment

      /// @brief Whether this grid's tracks in @p direction are side by side, so items' widths size them.
      KRYS_NODISCARD bool IsHorizontalAxis(GridTrackSizingDirection direction) const noexcept
      {
        return (direction == GridTrackSizingDirection::Columns) == _style.GetWritingMode().IsHorizontal();
      }

      /// @brief Whether @p item is aligned by its first or last baseline in the @p alignmentContext tracks,
      /// its margins in their axis not auto.
      KRYS_NODISCARD bool IsBaselineAligned(const ElementBox &item,
                                            GridTrackSizingDirection alignmentContext) const noexcept
      {
        // A subgrid's items share baselines across its parent's tracks in its subgridded axes.
        if (IsSubgridIn(alignmentContext))
        {
          return false;
        }
        auto position = BaselinePreference(item, alignmentContext);
        if (position != css::used::SelfPosition::Baseline
            && position != css::used::SelfPosition::LastBaseline)
        {
          return false;
        }
        const auto &style = item.Style();
        return IsHorizontalAxis(alignmentContext)
                 ? !style.MarginLeft().IsAuto() && !style.MarginRight().IsAuto()
                 : !style.MarginTop().IsAuto() && !style.MarginBottom().IsAuto();
      }

      KRYS_NODISCARD css::used::SelfPosition
        BaselinePreference(const ElementBox &item, GridTrackSizingDirection alignmentContext) const noexcept
      {
        return GridItemSelfAlignment(item.Parent(), item, DirectionFor(item, alignmentContext)).Position();
      }

      /// @brief Where the baseline @p item is aligned by in the @p alignmentContext tracks is, from its last
      /// layout.
      KRYS_NODISCARD GridItemBaseline BaselineOf(const ElementBox &item,
                                                 GridTrackSizingDirection alignmentContext) const noexcept
      {
        // It's found in the axes of the grid the item is in.
        auto lastLayout = _lastLayouts.find(&item);
        auto direction = DirectionFor(item, alignmentContext);
        auto marginStart = _measurer.StartMargin(item, direction, 0_lu);
        auto baseline =
          GridItemBaselineIn(item.Parent(), item, direction, BaselinePreference(item, alignmentContext),
                             lastLayout == _lastLayouts.end() ? GridLaidOutItem {} : lastLayout->second,
                             marginStart, _measurer.Margins(item, direction, 0_lu) - marginStart);
        if (auto nested = _nestedItems.find(&item); nested != _nestedItems.end())
        {
          baseline.IsFromEnd = baseline.IsFromEnd != RunsAgainst(item.Parent(), alignmentContext);
          baseline.Ascent += NestedExtraMarginAt(nested->second, alignmentContext, baseline.IsFromEnd);
        }
        return baseline;
      }

      /// @brief The baseline-sharing group @p item is in: its area's first track for `baseline`, its last for
      /// `last baseline`, with those aligned at the same end of it.
      KRYS_NODISCARD uint64 BaselineGroupKey(const ElementBox &item,
                                             GridTrackSizingDirection alignmentContext) const noexcept
      {
        auto span = AreaOf(item).Span(alignmentContext);
        auto first = (BaselinePreference(item, alignmentContext) == css::used::SelfPosition::Baseline)
                     != (&item.Parent() != &_container && RunsAgainst(item.Parent(), alignmentContext));
        return (static_cast<uint64>(first ? span.StartLine() : span.EndLine() - 1) << 1)
               | (BaselineOf(item, alignmentContext).IsFromEnd ? 1u : 0u);
      }

      /// @brief Whether @p item's area spans tracks whose size depends on it in @p direction.
      KRYS_NODISCARD bool IsIntrinsicSizedGridArea(const ElementBox &item,
                                                   GridTrackSizingDirection direction) const noexcept
      {
        // Rows sized again in the height that they gave the grid still depend on what's in them.
        auto isDefinite = direction == GridTrackSizingDirection::Rows ? _hasDefiniteHeight
                                                                      : AvailableSpace(direction).has_value();
        for (auto trackPosition : AreaOf(item).Span(direction))
        {
          const auto &trackSize = RawGridTrackSize(direction, trackPosition);
          if (trackSize.IsContentSized() || trackSize.IsFitContent() || trackSize.MinTrackBreadth().IsFlex()
              || (trackSize.MaxTrackBreadth().IsFlex() && !isDefinite))
          {
            return true;
          }
        }
        return false;
      }

      /// @brief Whether @p item can take part in baseline alignment without a cyclic dependency: one on its
      /// own baseline, or one synthesized in tracks that don't depend on it or with no relative
      /// size.
      KRYS_NODISCARD bool
        CanParticipateInBaselineAlignment(const ElementBox &item,
                                          GridTrackSizingDirection alignmentContext) const noexcept
      {
        if (auto lastLayout = _lastLayouts.find(&item); lastLayout != _lastLayouts.end())
        {
          if (DirectionFor(item, alignmentContext) == GridTrackSizingDirection::Rows
                ? lastLayout->second.FirstBaseline.has_value()
                : lastLayout->second.FirstBaselineAcross.has_value())
          {
            return true;
          }
        }
        if (!IsIntrinsicSizedGridArea(item, alignmentContext))
        {
          return true;
        }
        const auto &style = item.Style();
        return IsHorizontalAxis(alignmentContext)
                 ? !style.Width().IsPercentOrCalculated() && !style.MinWidth().IsPercentOrCalculated()
                     && !style.MaxWidth().IsPercentOrCalculated()
                 : !style.Height().IsPercentOrCalculated() && !style.MinHeight().IsPercentOrCalculated()
                     && !style.MaxHeight().IsPercentOrCalculated();
      }

      /// @brief Groups the items aligned by their baselines in the tracks being sized, from their last
      /// layouts.
      void ComputeBaselineAlignmentContext() noexcept
      {
        auto alignmentContext = _direction;
        auto &items =
          alignmentContext == GridTrackSizingDirection::Rows ? _baselineItemsRows : _baselineItemsColumns;
        for (auto &[item, participates] : items)
        {
          participates = CanParticipateInBaselineAlignment(*item, alignmentContext);
        }
        GroupBaselines(alignmentContext);
      }

      /// @brief The same for the items that take part in the @p alignmentContext tracks already.
      void GroupBaselines(GridTrackSizingDirection alignmentContext) noexcept
      {
        const auto &items =
          alignmentContext == GridTrackSizingDirection::Rows ? _baselineItemsRows : _baselineItemsColumns;
        auto &groups =
          alignmentContext == GridTrackSizingDirection::Rows ? _baselineGroupsRows : _baselineGroupsColumns;
        groups.clear();
        for (const auto &[item, participates] : items)
        {
          if (!participates)
          {
            continue;
          }
          auto ascent = BaselineOf(*item, alignmentContext).Ascent;
          auto [group, inserted] = groups.try_emplace(BaselineGroupKey(*item, alignmentContext), ascent, 0u);
          group->second.first = std::max(group->second.first, ascent);
          ++group->second.second;
        }
      }

      /// @brief The largest ascent in @p item's baseline-sharing group in the @p alignmentContext tracks, if
      /// it takes part in one with other items.
      KRYS_NODISCARD Maybe<LayoutUnit>
        BaselineGroupAscent(const ElementBox &item, GridTrackSizingDirection alignmentContext) const noexcept
      {
        if (!_alignsBaselines || Tracks(alignmentContext).empty())
        {
          return null;
        }
        const auto &items =
          alignmentContext == GridTrackSizingDirection::Rows ? _baselineItemsRows : _baselineItemsColumns;
        auto entry = items.find(&item);
        if (entry == items.end() || !entry->second)
        {
          return null;
        }
        const auto &groups =
          alignmentContext == GridTrackSizingDirection::Rows ? _baselineGroupsRows : _baselineGroupsColumns;
        auto group = groups.find(BaselineGroupKey(item, alignmentContext));
        if (group == groups.end() || group->second.second <= 1)
        {
          return null;
        }
        return group->second.first;
      }

      /// @brief How far @p item's baseline alignment moves it in the @p alignmentContext tracks: its group's
      /// largest ascent less its own, from its last layout.
      KRYS_NODISCARD LayoutUnit BaselineShim(const ElementBox &item,
                                             GridTrackSizingDirection alignmentContext) const noexcept
      {
        auto groupAscent = BaselineGroupAscent(item, alignmentContext);
        return groupAscent ? *groupAscent - BaselineOf(item, alignmentContext).Ascent : 0_lu;
      }

      KRYS_NODISCARD LayoutUnit ItemSizeForPhase(GridSizerPhase phase, const ElementBox &item) const noexcept
      {
        switch (phase)
        {
          case GridSizerPhase::ResolveIntrinsicMinimums:    return MinContribution(item);
          case GridSizerPhase::ResolveContentBasedMinimums:
          case GridSizerPhase::ResolveIntrinsicMaximums:    return MinContentContribution(item);
          case GridSizerPhase::ResolveMaxContentMinimums:
          case GridSizerPhase::ResolveMaxContentMaximums:   return MaxContentContribution(item);
          case GridSizerPhase::MaximizeTracks:              break;
        }
        krys_debug_assert(false);
        return 0_lu;
      }

#pragma endregion

#pragma region Masonry

      /// @brief Whether @p item is placed in the masonry container's grid axis by its style rather than
      /// auto-placed.
      KRYS_NODISCARD bool HasDefiniteGridAxisPosition(const ElementBox &item) const noexcept
      {
        auto gridAxis = GridSizerOrthogonal(*_masonryAxis);
        return !css::GridPositionsResolver::ResolveGridPositionsFromStyle(
                  _placement, item.Style(), GridSubgridAxis(_container, item, gridAxis), gridAxis)
                  .IsIndefinite();
      }

      KRYS_NODISCARD static LayoutUnit MasonrySizeForPhase(GridSizerPhase phase,
                                                           const GridSizerMasonrySizes &sizes) noexcept
      {
        switch (phase)
        {
          case GridSizerPhase::ResolveIntrinsicMinimums:    return sizes.Minimum;
          case GridSizerPhase::ResolveContentBasedMinimums:
          case GridSizerPhase::ResolveIntrinsicMaximums:    return sizes.MinContent;
          case GridSizerPhase::ResolveMaxContentMinimums:
          case GridSizerPhase::ResolveMaxContentMaximums:   return sizes.MaxContent;
          case GridSizerPhase::MaximizeTracks:              break;
        }
        krys_debug_assert(false);
        return 0_lu;
      }

      /// @brief Sizes the grid axis's intrinsic tracks of a masonry container, as the render tree does: items
      /// placed in it by their style size the tracks they span, as in a grid; the auto-placed ones, which may
      /// go anywhere, each span's largest contributions every run of tracks that long.
      /// @see https://drafts.csswg.org/css-grid-3/#track-sizing
      void ResolveIntrinsicTrackSizesMasonry() noexcept
      {
        auto &tracks = Tracks(_direction);
        auto trackCount = static_cast<uint32>(tracks.size());
        std::map<uint32, GridSizerMasonrySizes> indefiniteSpanSizes;
        std::map<uint32, List<GridSizerSpanningItem>> definiteItems;
        List<GridSizerSpanningItem> itemsCrossingFlexibleTracks;
        if (_grid.HasGridItems())
        {
          for (uint32 trackIndex = 0; trackIndex < trackCount; ++trackIndex)
          {
            GridSizerIterator iterator(_grid, _direction, trackIndex);
            while (const auto *item = iterator.NextGridItem())
            {
              auto span = _grid.Area(*item).Span(_direction);
              auto spanLength = span.IntegerSpan();
              if (HasDefiniteGridAxisPosition(*item))
              {
                if (span.StartLine() != trackIndex)
                {
                  continue;
                }
                auto sizes = GridSizerMasonrySizes {MinContentContribution(*item),
                                                    MaxContentContribution(*item), MinContribution(*item)};
                auto crossesFlexibleTracks = SpanningItemCrossesFlexibleSizedTracks(span);
                if (spanLength == 1 && !crossesFlexibleTracks)
                {
                  SizeTrackToFitNonSpanningItem(*item, tracks[trackIndex]);
                }
                else if (crossesFlexibleTracks)
                {
                  itemsCrossingFlexibleTracks.push_back({item, span, sizes});
                }
                else
                {
                  definiteItems[spanLength].push_back({item, span, sizes});
                }
                continue;
              }
              if (trackIndex + spanLength > trackCount)
              {
                continue;
              }
              auto &sizes = indefiniteSpanSizes[spanLength];
              sizes.MinContent = std::max(sizes.MinContent, MinContentContribution(*item));
              sizes.MaxContent = std::max(sizes.MaxContent, MaxContentContribution(*item));
              sizes.Minimum = std::max(sizes.Minimum, MinContribution(*item));
            }
          }

          // Auto-placed items spanning one track size each of the intrinsic tracks that isn't flexible.
          if (auto single = indefiniteSpanSizes.find(1); single != indefiniteSpanSizes.end())
          {
            for (auto trackIndex : _contentSizedTracks)
            {
              if (!SpanningItemCrossesFlexibleSizedTracks(
                    GridSpan::TranslatedDefiniteGridSpan(trackIndex, trackIndex + 1)))
              {
                SizeTrackToFitMasonrySizes(single->second, tracks[trackIndex]);
              }
            }
          }
          // The others every run of tracks they could span.
          for (const auto &[spanLength, sizes] : indefiniteSpanSizes)
          {
            for (uint32 trackIndex = 0; trackIndex + spanLength <= trackCount; ++trackIndex)
            {
              auto span = GridSpan::TranslatedDefiniteGridSpan(trackIndex, trackIndex + spanLength);
              auto crossesFlexibleTracks = SpanningItemCrossesFlexibleSizedTracks(span);
              if (spanLength != 1 && !crossesFlexibleTracks)
              {
                definiteItems[spanLength].push_back({nullptr, span, sizes});
              }
              if (crossesFlexibleTracks)
              {
                itemsCrossingFlexibleTracks.push_back({nullptr, span, sizes});
              }
            }
          }
          for (auto &[spanLength, items] : definiteItems)
          {
            IncreaseSizesToAccommodateSpanningItems(Span<GridSizerSpanningItem>(items), false);
          }
          IncreaseSizesToAccommodateSpanningItems(Span<GridSizerSpanningItem>(itemsCrossingFlexibleTracks),
                                                  true);
        }
        // Infinite growth limits become their base sizes.
        for (auto trackIndex : _contentSizedTracks)
        {
          auto &track = tracks[trackIndex];
          if (track.GrowthLimit() == infinity)
          {
            track.SetGrowthLimit(track.BaseSize());
          }
        }
      }

      /// @brief Sizes @p track to fit auto-placed items with contributions @p sizes spanning only it.
      void SizeTrackToFitMasonrySizes(const GridSizerMasonrySizes &sizes, GridTrack &track) noexcept
      {
        const auto &trackSize = track.CachedTrackSize();
        if (trackSize.HasMinContentMinTrackBreadth())
        {
          track.SetBaseSize(std::max(track.BaseSize(), sizes.MinContent));
        }
        else if (trackSize.HasMaxContentMinTrackBreadth())
        {
          track.SetBaseSize(std::max(track.BaseSize(), sizes.MaxContent));
        }
        else if (trackSize.HasAutoMinTrackBreadth())
        {
          track.SetBaseSize(std::max(track.BaseSize(), sizes.Minimum));
        }
        if (trackSize.HasMinContentMaxTrackBreadth())
        {
          track.SetGrowthLimit(std::max(track.GrowthLimit(), sizes.MinContent));
        }
        else if (trackSize.HasMaxContentOrAutoMaxTrackBreadth())
        {
          auto growthLimit = sizes.MaxContent;
          if (trackSize.IsFitContent())
          {
            growthLimit = std::min(
              growthLimit, GridSizerTrackLength(trackSize.FitContentTrackLength(), AvailableSpace(), _style));
          }
          track.SetGrowthLimit(std::max(track.GrowthLimit(), growthLimit));
        }
      }

      /// @brief The flex fraction a masonry container's items need of its flexible tracks with no definite
      /// free space: those placed by their style in the tracks they span, the auto-placed ones from each
      /// flexible track.
      KRYS_NODISCARD double MasonryFlexFraction() const noexcept
      {
        double flexFraction = 0;
        if (!_grid.HasGridItems())
        {
          return flexFraction;
        }
        auto trackCount = static_cast<uint32>(Tracks(_direction).size());
        List<const ElementBox *> indefiniteItems;
        for (uint32 trackIndex = 0; trackIndex < trackCount; ++trackIndex)
        {
          GridSizerIterator iterator(_grid, _direction, trackIndex);
          while (const auto *item = iterator.NextGridItem())
          {
            if (!HasDefiniteGridAxisPosition(*item))
            {
              indefiniteItems.push_back(item);
            }
          }
        }
        HashSet<const ElementBox *> itemsSet;
        auto contribute = [&](const ElementBox &item, const GridSpan &span)
        {
          // Without the gutters, which the fr size leaves out.
          auto leftOverSpace =
            MaxContentContribution(item)
            - GuttersSize(_direction, span.StartLine(), span.IntegerSpan(), AvailableSpace());
          flexFraction = std::max(flexFraction, FindFrUnitSize(span, leftOverSpace));
        };
        for (auto trackIndex : _flexibleSizedTracks)
        {
          GridSizerIterator iterator(_grid, _direction, trackIndex);
          while (const auto *item = iterator.NextGridItem())
          {
            if (HasDefiniteGridAxisPosition(*item) && itemsSet.insert(item).second)
            {
              contribute(*item, _grid.Area(*item).Span(_direction));
            }
          }
          for (const auto *item : indefiniteItems)
          {
            auto spanLength = _grid.Area(*item).Span(_direction).IntegerSpan();
            if (trackIndex + spanLength <= trackCount)
            {
              contribute(*item, GridSpan::TranslatedDefiniteGridSpan(trackIndex, trackIndex + spanLength));
            }
          }
        }
        return flexFraction;
      }

      /// @brief How far @p tolerance lets an auto-placed item go past the shortest track: `normal` being the
      /// container's font size, and percentages of its content box along the masonry axis.
      /// @see https://drafts.csswg.org/css-grid-3/#placement-tolerance
      KRYS_NODISCARD LayoutUnit FitToleranceValue() const noexcept
      {
        auto contentBoxSize = AvailableSpace(*_masonryAxis).value_or(0_lu);
        return _style.FitTolerance().SwitchOn(
          [&](const css::keywords::Normal &) { return LayoutUnit {_style.ComputedFontSize()}; },
          [&](const css::computed::FitTolerance::Fixed &fixed)
          { return LayoutUnit {fixed.ResolveZoom(_style.UsedZoomForLength())}; },
          [&](const css::computed::FitTolerance::Percentage &percentage)
          { return css::ToUsed<LayoutUnit>(percentage, contentBoxSize); },
          [&](const css::computed::FitTolerance::Calc &calc)
          { return css::ToUsed<LayoutUnit>(calc, contentBoxSize, _style.UsedZoomForLength()); },
          [](const css::keywords::Infinite &) { return LayoutUnit::Max(); });
      }

      /// @brief Places the items along the masonry axis, in `order`-modified document order, as the render
      /// tree does: each where its style places it in the grid axis, or else at the first run of tracks from
      /// the last item's end whose items go no further than the tolerance past the shortest run's (or with
      /// an infinite tolerance, just there), below the items before it in those tracks with a gap between;
      /// measured as @p phase asks.
      /// @see https://drafts.csswg.org/css-grid-3/#masonry-layout-algorithm
      void PlaceMasonryItems(GridSizerMasonryPhase phase) noexcept
      {
        auto masonryAxis = *_masonryAxis;
        auto gridAxis = GridSizerOrthogonal(masonryAxis);
        auto trackCount = _grid.NumTracks(gridAxis);
        _masonryContentSize = 0_lu;
        _masonryOffsets.clear();
        if (!trackCount)
        {
          return;
        }
        auto gap = GridGap(masonryAxis, AvailableSpace(masonryAxis));
        List<LayoutUnit> runningPositions(trackCount, 0_lu);
        uint32 cursor = 0;
        auto tolerance = FitToleranceValue();
        auto maxRunningPosition = [&](uint32 startLine, uint32 spanLength)
        {
          auto position = 0_lu;
          for (uint32 line = startLine; line < startLine + spanLength; ++line)
          {
            position = std::max(position, runningPositions[line]);
          }
          return position;
        };
        for (const auto *item : _items)
        {
          auto span = GridSpan::IndefiniteGridSpan();
          if (HasDefiniteGridAxisPosition(*item))
          {
            span = css::GridPositionsResolver::ResolveGridPositionsFromStyle(
              _placement, item->Style(), GridSubgridAxis(_container, *item, gridAxis), gridAxis);
            span.Translate(_grid.ExplicitGridStart(gridAxis));
          }
          else
          {
            // An item can't span more tracks than the grid axis has.
            auto spanLength = std::min(SpanSizeForAutoPlacedItem(*item, gridAxis), trackCount);
            auto startLine = 0u;
            if (tolerance == LayoutUnit::Max())
            {
              startLine = cursor + spanLength > trackCount ? 0 : cursor;
            }
            else
            {
              auto maxStartingLine = trackCount + 1 - spanLength;
              auto shortest = LayoutUnit::Max();
              for (uint32 line = 0; line < maxStartingLine; ++line)
              {
                shortest = std::min(shortest, maxRunningPosition(line, spanLength));
              }
              auto shift = cursor > maxStartingLine ? 0 : cursor;
              for (uint32 i = 0; i < maxStartingLine; ++i)
              {
                auto line = (shift + i) % maxStartingLine;
                if (maxRunningPosition(line, spanLength) <= shortest + tolerance)
                {
                  startLine = line;
                  break;
                }
              }
            }
            span = GridSpan::TranslatedDefiniteGridSpan(startLine, startLine + spanLength);
          }
          auto masonrySpan = GridSpan::TranslatedDefiniteGridSpan(0, 1);
          _grid.SetArea(*item, masonryAxis == GridTrackSizingDirection::Rows ? GridArea {masonrySpan, span}
                                                                             : GridArea {span, masonrySpan});

          // Its margin box along the masonry axis, in its area across that.
          auto size = 0_lu;
          auto areaBreadth = ComputeGridSpanSize(
            Tracks(gridAxis), span, null,
            GuttersSize(gridAxis, span.StartLine(), span.IntegerSpan(), AvailableSpace(gridAxis)));
          if (masonryAxis == GridTrackSizingDirection::Rows)
          {
            auto areaWidth = areaBreadth;
            size = LayOut(*item, areaWidth).Height + _measurer.Margins(*item, masonryAxis, areaWidth);
          }
          else
          {
            const auto &width = item->Style().Width();
            auto orthogonalWidth = _measurer.OrthogonalWidth(*item, areaBreadth);
            auto widths = orthogonalWidth ? GridItemWidths {*orthogonalWidth, *orthogonalWidth}
                                          : _measurer.PreferredWidths(*item, areaBreadth);
            auto areaWidth = AvailableSpace(masonryAxis).value_or(0_lu);
            size = phase != GridSizerMasonryPhase::Layout && (width.IsAuto() || width.IsPercentOrCalculated())
                     ? (phase == GridSizerMasonryPhase::MinContent ? widths.Minimum : widths.Maximum)
                     : _measurer.LaidOut(*item, areaWidth, areaBreadth).Width;
            size += _measurer.Margins(*item, masonryAxis, areaWidth);
          }

          span.Clamp(static_cast<int>(trackCount));
          auto previousRunningPosition = maxRunningPosition(span.StartLine(), span.IntegerSpan());
          auto newRunningPosition = size + previousRunningPosition + gap;
          _masonryContentSize = std::max(_masonryContentSize, newRunningPosition - gap);
          for (auto line : span)
          {
            runningPositions[line] = newRunningPosition;
          }
          _masonryOffsets.insert_or_assign(item, previousRunningPosition);
          cursor = span.EndLine() % trackCount;
        }
      }

#pragma endregion

#pragma region The algorithm

      /// @brief Sizes the tracks in @p direction, in @p availableSpace for a definite size, or else for an
      /// intrinsic one.
      void Run(GridTrackSizingDirection direction, bool isDefinite, Maybe<LayoutUnit> availableSpace) noexcept
      {
        Setup(direction, isDefinite, availableSpace);
        if (_masonryAxis != direction && (!IsSubgridIn(direction) || !CopyParentTracks()))
        {
          RunSteps();
        }
        PublishTracksToSubgrids(direction);
        _areaWidthsLaidOutIn.clear();
        // The next pass.
        switch (_state)
        {
          case GridSizerState::ColumnSizingFirstIteration:
            _state = GridSizerState::RowSizingFirstIteration;
            break;
          case GridSizerState::RowSizingFirstIteration:
            _state = GridSizerState::ColumnSizingSecondIteration;
            break;
          case GridSizerState::ColumnSizingSecondIteration:
            _state = GridSizerState::RowSizingSecondIteration;
            break;
          case GridSizerState::RowSizingSecondIteration:
            _state = GridSizerState::ColumnSizingFirstIteration;
            break;
        }
      }

      void Setup(GridTrackSizingDirection direction, bool isDefinite,
                 Maybe<LayoutUnit> availableSpace) noexcept
      {
        _direction = direction;
        _isDefinite = isDefinite;
        auto available = availableSpace ? Maybe<LayoutUnit>(std::max(0_lu, *availableSpace)) : null;
        (direction == GridTrackSizingDirection::Columns ? _availableSpaceColumns : _availableSpaceRows) =
          available;
        _contentSizedTracks.clear();
        _areaWidthsLaidOutIn.clear();
        _widthsInAnyHeight.clear();
        _flexibleSizedTracks.clear();
        _autoSizedTracksForStretch.clear();
        auto numTracks = _grid.NumTracks(direction);
        if (availableSpace)
        {
          SetFreeSpace(direction,
                       *availableSpace - GuttersSize(direction, 0, numTracks, AvailableSpace(direction)));
        }
        else
        {
          SetFreeSpace(direction, null);
        }
        auto &tracks = Tracks(direction);
        tracks.clear();
        tracks.resize(numTracks);
        _hasPercentSizedRowsIndefiniteHeight = false;
        _hasFlexibleMaxTrackBreadth = false;
        if (_alignsBaselines)
        {
          ComputeBaselineAlignmentContext();
        }
      }

      void RunSteps() noexcept
      {
        // 1. Initialize the track sizes.
        auto initialFreeSpace = FreeSpace(_direction);
        InitializeTrackSizes();

        // 2. Resolve intrinsic track sizes.
        if (!_contentSizedTracks.empty())
        {
          ResolveIntrinsicTrackSizes();
        }

        // The track sizes up to now are the grid's intrinsic sizes.
        ComputeGridContainerIntrinsicSizes();
        if (auto freeSpace = FreeSpace(_direction))
        {
          auto updatedFreeSpace = *freeSpace - _minContentSize;
          SetFreeSpace(_direction, updatedFreeSpace);
          if (updatedFreeSpace <= 0)
          {
            return;
          }
        }

        // 3. Maximize tracks.
        MaximizeTracks();

        // 4. Expand flexible tracks.
        StretchFlexibleTracks(initialFreeSpace);

        // 5. Stretch auto tracks.
        StretchAutoTracks();
      }

      void InitializeTrackSizes() noexcept
      {
        auto &tracks = Tracks(_direction);
        auto indefiniteHeight = _direction == GridTrackSizingDirection::Rows && !_hasDefiniteHeight;
        auto maxSize = std::max(0_lu, AvailableSpace().value_or(0_lu));
        for (uint32 i = 0; i < tracks.size(); ++i)
        {
          auto &track = tracks[i];
          auto trackSize = CalculateGridTrackSize(_direction, i);
          track.SetCachedTrackSize(trackSize);
          track.SetBaseSize(InitialBaseSize(trackSize));
          track.SetGrowthLimit(InitialGrowthLimit(trackSize, track.BaseSize()));
          track.SetInfinitelyGrowable(false);
          if (trackSize.IsFitContent())
          {
            track.SetGrowthLimitCap(GridSizerTrackLength(trackSize.FitContentTrackLength(), maxSize, _style));
          }
          if (trackSize.IsContentSized())
          {
            _contentSizedTracks.push_back(i);
          }
          if (trackSize.MaxTrackBreadth().IsFlex())
          {
            _flexibleSizedTracks.push_back(i);
          }
          if (trackSize.HasAutoMaxTrackBreadth() && !trackSize.IsFitContent())
          {
            _autoSizedTracksForStretch.push_back(i);
          }
          if (indefiniteHeight)
          {
            // Flexible or percentage rows in an indefinite height size the tracks again in the height they
            // give it.
            const auto &rawTrackSize = RawGridTrackSize(_direction, i);
            if (rawTrackSize.MaxTrackBreadth().IsFlex())
            {
              _hasFlexibleMaxTrackBreadth = true;
            }
            if (rawTrackSize.MinTrackBreadth().IsPercentOrCalculated()
                || rawTrackSize.MaxTrackBreadth().IsPercentOrCalculated())
            {
              _hasPercentSizedRowsIndefiniteHeight = true;
            }
          }
        }
      }

      void SizeTrackToFitNonSpanningItem(const ElementBox &item, GridTrack &track) noexcept
      {
        const auto &trackSize = track.CachedTrackSize();
        if (trackSize.HasMinContentMinTrackBreadth())
        {
          track.SetBaseSize(std::max(track.BaseSize(), MinContentContribution(item)));
        }
        else if (trackSize.HasMaxContentMinTrackBreadth())
        {
          track.SetBaseSize(std::max(track.BaseSize(), MaxContentContribution(item)));
        }
        else if (trackSize.HasAutoMinTrackBreadth())
        {
          track.SetBaseSize(std::max(track.BaseSize(), MinContribution(item)));
        }
        if (trackSize.HasMinContentMaxTrackBreadth())
        {
          track.SetGrowthLimit(std::max(track.GrowthLimit(), MinContentContribution(item)));
        }
        else if (trackSize.HasMaxContentOrAutoMaxTrackBreadth())
        {
          auto growthLimit = MaxContentContribution(item);
          if (trackSize.IsFitContent())
          {
            growthLimit = std::min(
              growthLimit, GridSizerTrackLength(trackSize.FitContentTrackLength(), AvailableSpace(), _style));
          }
          track.SetGrowthLimit(std::max(track.GrowthLimit(), growthLimit));
        }
      }

      KRYS_NODISCARD bool SpanningItemCrossesFlexibleSizedTracks(const GridSpan &span) const noexcept
      {
        for (auto trackPosition : span)
        {
          const auto &trackSize = Tracks(_direction)[trackPosition].CachedTrackSize();
          if (trackSize.MinTrackBreadth().IsFlex() || trackSize.MaxTrackBreadth().IsFlex())
          {
            return true;
          }
        }
        return false;
      }

      void ResolveIntrinsicTrackSizes() noexcept
      {
        // With size containment, its tracks are sized as if it had no items in an indefinite size, as the
        // render tree's indefinite size strategy sizes them; in a definite one, its items count.
        if (_containment.Size && !_isDefinite)
        {
          for (auto &track : Tracks(_direction))
          {
            if (track.GrowthLimit() == infinity)
            {
              track.SetGrowthLimit(track.BaseSize());
            }
          }
          return;
        }
        if (_masonryAxis)
        {
          ResolveIntrinsicTrackSizesMasonry();
          return;
        }
        auto &tracks = Tracks(_direction);
        List<GridSizerSpanningItem> itemsSortedByIncreasingSpan;
        List<GridSizerSpanningItem> itemsCrossingFlexibleTracks;
        HashSet<const ElementBox *> itemsSet;
        if (_grid.HasGridItems())
        {
          for (auto trackIndex : _contentSizedTracks)
          {
            AccumulateIntrinsicSizesForTrack(tracks[trackIndex], trackIndex, *this, trackIndex, 0_lu,
                                             itemsSortedByIncreasingSpan, itemsCrossingFlexibleTracks,
                                             itemsSet);
          }
          std::stable_sort(itemsSortedByIncreasingSpan.begin(), itemsSortedByIncreasingSpan.end());
        }
        auto remaining = Span<GridSizerSpanningItem>(itemsSortedByIncreasingSpan);
        while (!remaining.empty())
        {
          auto upperBound = std::upper_bound(remaining.begin(), remaining.end(), remaining[0]);
          auto groupSize = static_cast<size_t>(upperBound - remaining.begin());
          IncreaseSizesToAccommodateSpanningItems(remaining.first(groupSize), false);
          remaining = remaining.subspan(groupSize);
        }
        IncreaseSizesToAccommodateSpanningItems(Span<GridSizerSpanningItem>(itemsCrossingFlexibleTracks),
                                                true);
        // Infinite growth limits become their base sizes.
        for (auto trackIndex : _contentSizedTracks)
        {
          auto &track = tracks[trackIndex];
          if (track.GrowthLimit() == infinity)
          {
            track.SetGrowthLimit(track.BaseSize());
          }
        }
      }

      /// @brief The subgrid @p item of @p grid, if it's one in the axis being sized.
      KRYS_NODISCARD const GridSizerAlgorithm *SubgridIn(const GridSizerAlgorithm &grid,
                                                         const ElementBox &item) const noexcept
      {
        auto subgrid = grid._subgrids.find(&item);
        if (subgrid == grid._subgrids.end()
            || !(subgrid->second.Sizer->DirectionFrom(*this, _direction) == GridTrackSizingDirection::Columns
                   ? subgrid->second.Columns
                   : subgrid->second.Rows))
        {
          return nullptr;
        }
        return subgrid->second.Sizer.get();
      }

      /// @brief The track of the subgrid @p subgrid, an item of @p grid, that's track @p indexInGrid of it.
      KRYS_NODISCARD uint32 TrackInSubgrid(const GridSizerAlgorithm &grid, const GridSizerAlgorithm &subgrid,
                                           uint32 indexInGrid) const noexcept
      {
        auto index =
          indexInGrid
          - grid._grid.Area(subgrid._container).Span(grid.DirectionFrom(*this, _direction)).StartLine();
        auto direction = subgrid.DirectionFrom(*this, _direction);
        return subgrid.IsReversedIn(direction) ? subgrid._grid.NumTracks(direction) - index - 1 : index;
      }

      /// @brief Gathers the items in track @p trackIndex, which is @p indexInGrid of @p grid, this grid or a
      /// subgrid in it, sizing it to fit those spanning only it: the items of the subgrids in it too, which
      /// add their margins, borders and padding, with @p accumulatedEdges of those they're in, to the
      /// tracks at their edges with intrinsic min sizes, as the render tree has it.
      /// @see https://drafts.csswg.org/css-grid-2/#subgrid-edge-placeholders
      void AccumulateIntrinsicSizesForTrack(GridTrack &track, uint32 trackIndex,
                                            const GridSizerAlgorithm &grid, uint32 indexInGrid,
                                            LayoutUnit accumulatedEdges,
                                            List<GridSizerSpanningItem> &itemsSortedByIncreasingSpan,
                                            List<GridSizerSpanningItem> &itemsCrossingFlexibleTracks,
                                            HashSet<const ElementBox *> &itemsSet) noexcept
      {
        GridSizerIterator iterator(grid._grid, grid.DirectionFrom(*this, _direction), indexInGrid);
        while (const auto *item = iterator.NextGridItem())
        {
          auto span = AreaOf(*item).Span(_direction);
          if (const auto *subgrid = SubgridIn(grid, *item))
          {
            auto edges = accumulatedEdges;
            if (track.CachedTrackSize().HasIntrinsicMinTrackBreadth())
            {
              // Its edge on this grid's start side and on its end side.
              auto direction = subgrid->DirectionFrom(*this, _direction);
              auto [first, second] = subgrid->OwnEdges(direction);
              auto startIsFirst = css::GridTracksRunBackwards(_style.GetWritingMode(), _direction)
                                  == css::GridTracksRunBackwards(subgrid->_style.GetWritingMode(), direction);
              if (trackIndex == span.StartLine())
              {
                edges += startIsFirst ? first : second;
              }
              if (trackIndex == span.EndLine() - 1)
              {
                edges += startIsFirst ? second : first;
              }
            }
            auto gutters = 0_lu;
            if (trackIndex == span.StartLine() || trackIndex == span.EndLine() - 1)
            {
              if (auto nested = _nestedItems.find(item); nested != _nestedItems.end())
              {
                gutters = NestedExtraMargin(nested->second, _direction).second;
              }
            }
            track.SetBaseSize(std::max(track.BaseSize(), edges + gutters));
            AccumulateIntrinsicSizesForTrack(
              track, trackIndex, *subgrid, TrackInSubgrid(grid, *subgrid, indexInGrid), edges,
              itemsSortedByIncreasingSpan, itemsCrossingFlexibleTracks, itemsSet);
            continue;
          }
          if (!itemsSet.insert(item).second)
          {
            continue;
          }
          if (SpanningItemCrossesFlexibleSizedTracks(span))
          {
            itemsCrossingFlexibleTracks.push_back({item, span});
          }
          else if (span.IntegerSpan() == 1)
          {
            SizeTrackToFitNonSpanningItem(*item, track);
          }
          else
          {
            itemsSortedByIncreasingSpan.push_back({item, span});
          }
        }
      }

      /// @brief The items in track @p indexInGrid of @p grid, this grid or a subgrid in it, and in the
      /// subgrids in it, that aren't in @p itemsSet already.
      void CollectTrackItems(const GridSizerAlgorithm &grid, uint32 indexInGrid,
                             HashSet<const ElementBox *> &itemsSet,
                             List<const ElementBox *> &items) const noexcept
      {
        GridSizerIterator iterator(grid._grid, grid.DirectionFrom(*this, _direction), indexInGrid);
        while (const auto *item = iterator.NextGridItem())
        {
          if (const auto *subgrid = SubgridIn(grid, *item))
          {
            CollectTrackItems(*subgrid, TrackInSubgrid(grid, *subgrid, indexInGrid), itemsSet, items);
          }
          else if (itemsSet.insert(item).second)
          {
            items.push_back(item);
          }
        }
      }

      void IncreaseSizesToAccommodateSpanningItems(Span<GridSizerSpanningItem> items,
                                                   bool crossingFlexibleTracks) noexcept
      {
        for (auto phase :
             {GridSizerPhase::ResolveIntrinsicMinimums, GridSizerPhase::ResolveContentBasedMinimums,
              GridSizerPhase::ResolveMaxContentMinimums, GridSizerPhase::ResolveIntrinsicMaximums,
              GridSizerPhase::ResolveMaxContentMaximums})
        {
          IncreaseSizesForPhase(items, crossingFlexibleTracks, phase);
        }
      }

      KRYS_NODISCARD static bool
        ShouldProcessTrackForPhase(GridSizerPhase phase,
                                   const css::computed::GridTrackSize &trackSize) noexcept
      {
        switch (phase)
        {
          case GridSizerPhase::ResolveIntrinsicMinimums: return trackSize.HasIntrinsicMinTrackBreadth();
          case GridSizerPhase::ResolveContentBasedMinimums:
            return trackSize.HasMinOrMaxContentMinTrackBreadth();
          case GridSizerPhase::ResolveMaxContentMinimums: return trackSize.HasMaxContentMinTrackBreadth();
          case GridSizerPhase::ResolveIntrinsicMaximums:  return trackSize.HasIntrinsicMaxTrackBreadth();
          case GridSizerPhase::ResolveMaxContentMaximums:
            return trackSize.HasMaxContentOrAutoMaxTrackBreadth();
          case GridSizerPhase::MaximizeTracks: break;
        }
        krys_debug_assert(false);
        return false;
      }

      KRYS_NODISCARD static LayoutUnit TrackSizeForPhase(GridSizerPhase phase, const GridTrack &track,
                                                         bool allowInfinity) noexcept
      {
        switch (phase)
        {
          case GridSizerPhase::ResolveIntrinsicMinimums:
          case GridSizerPhase::ResolveContentBasedMinimums:
          case GridSizerPhase::ResolveMaxContentMinimums:
          case GridSizerPhase::MaximizeTracks:              return track.BaseSize();
          case GridSizerPhase::ResolveIntrinsicMaximums:
          case GridSizerPhase::ResolveMaxContentMaximums:
            return allowInfinity ? track.GrowthLimit() : track.GrowthLimitIfNotInfinite();
        }
        krys_debug_assert(false);
        return track.BaseSize();
      }

      static void UpdateTrackSizeForPhase(GridSizerPhase phase, GridTrack &track) noexcept
      {
        switch (phase)
        {
          case GridSizerPhase::ResolveIntrinsicMinimums:
          case GridSizerPhase::ResolveContentBasedMinimums:
          case GridSizerPhase::ResolveMaxContentMinimums:   track.SetBaseSize(track.PlannedSize()); return;
          case GridSizerPhase::ResolveIntrinsicMaximums:
          case GridSizerPhase::ResolveMaxContentMaximums:   track.SetGrowthLimit(track.PlannedSize()); return;
          case GridSizerPhase::MaximizeTracks:              break;
        }
        krys_debug_assert(false);
      }

      KRYS_NODISCARD static bool
        TrackShouldGrowBeyondGrowthLimitsForPhase(GridSizerPhase phase,
                                                  const css::computed::GridTrackSize &trackSize) noexcept
      {
        switch (phase)
        {
          case GridSizerPhase::ResolveIntrinsicMinimums:
          case GridSizerPhase::ResolveContentBasedMinimums:
            return trackSize.HasAutoOrMinContentMinTrackBreadthAndIntrinsicMaxTrackBreadth();
          case GridSizerPhase::ResolveMaxContentMinimums:
            return trackSize.HasMaxContentMinTrackBreadthAndMaxContentMaxTrackBreadth();
          case GridSizerPhase::ResolveIntrinsicMaximums:
          case GridSizerPhase::ResolveMaxContentMaximums: return true;
          case GridSizerPhase::MaximizeTracks:            break;
        }
        krys_debug_assert(false);
        return false;
      }

      static void MarkAsInfinitelyGrowableForPhase(GridSizerPhase phase, GridTrack &track) noexcept
      {
        if (phase == GridSizerPhase::ResolveIntrinsicMaximums)
        {
          if (TrackSizeForPhase(phase, track, true) == infinity && track.PlannedSize() != infinity)
          {
            track.SetInfinitelyGrowable(true);
          }
        }
        else if (phase == GridSizerPhase::ResolveMaxContentMaximums && track.InfinitelyGrowable())
        {
          track.SetInfinitelyGrowable(false);
        }
      }

      void IncreaseSizesForPhase(Span<GridSizerSpanningItem> items, bool crossingFlexibleTracks,
                                 GridSizerPhase phase) noexcept
      {
        auto &tracks = Tracks(_direction);
        for (auto trackIndex : _contentSizedTracks)
        {
          auto &track = tracks[trackIndex];
          track.SetPlannedSize(TrackSizeForPhase(phase, track, true));
        }
        List<GridTrack *> growBeyondGrowthLimitsTracks;
        List<GridTrack *> filteredTracks;
        for (const auto &item : items)
        {
          filteredTracks.clear();
          growBeyondGrowthLimitsTracks.clear();
          auto spanningTracksSize = 0_lu;
          for (auto trackPosition : item.Span)
          {
            auto &track = tracks[trackPosition];
            const auto &trackSize = track.CachedTrackSize();
            spanningTracksSize += TrackSizeForPhase(phase, track, false);
            if (crossingFlexibleTracks && !trackSize.MaxTrackBreadth().IsFlex())
            {
              continue;
            }
            if (!ShouldProcessTrackForPhase(phase, trackSize))
            {
              continue;
            }
            filteredTracks.push_back(&track);
            if (TrackShouldGrowBeyondGrowthLimitsForPhase(phase, trackSize))
            {
              growBeyondGrowthLimitsTracks.push_back(&track);
            }
          }
          if (filteredTracks.empty())
          {
            continue;
          }
          spanningTracksSize +=
            GuttersSize(_direction, item.Span.StartLine(), item.Span.IntegerSpan(), AvailableSpace());
          auto itemSize = item.MasonrySizes ? MasonrySizeForPhase(phase, *item.MasonrySizes)
                                            : ItemSizeForPhase(phase, *item.Box);
          auto extraSpace = std::max(0_lu, itemSize - spanningTracksSize);
          auto &tracksToGrowBeyondGrowthLimits =
            growBeyondGrowthLimitsTracks.empty() ? filteredTracks : growBeyondGrowthLimitsTracks;
          DistributeSpaceToTracks(crossingFlexibleTracks, phase, filteredTracks,
                                  &tracksToGrowBeyondGrowthLimits, extraSpace);
        }
        for (auto trackIndex : _contentSizedTracks)
        {
          auto &track = tracks[trackIndex];
          MarkAsInfinitelyGrowableForPhase(phase, track);
          UpdateTrackSizeForPhase(phase, track);
        }
      }

      KRYS_NODISCARD static bool SortByGrowthPotential(const GridTrack *track1,
                                                       const GridTrack *track2) noexcept
      {
        auto track1HasInfiniteGrowthPotentialWithoutCap =
          track1->InfiniteGrowthPotential() && !track1->GrowthLimitCap();
        auto track2HasInfiniteGrowthPotentialWithoutCap =
          track2->InfiniteGrowthPotential() && !track2->GrowthLimitCap();
        if (track1HasInfiniteGrowthPotentialWithoutCap && track2HasInfiniteGrowthPotentialWithoutCap)
        {
          return false;
        }
        if (track1HasInfiniteGrowthPotentialWithoutCap || track2HasInfiniteGrowthPotentialWithoutCap)
        {
          return track2HasInfiniteGrowthPotentialWithoutCap;
        }
        auto track1Limit = track1->GrowthLimitCap().value_or(track1->GrowthLimit());
        auto track2Limit = track2->GrowthLimitCap().value_or(track2->GrowthLimit());
        return track1Limit - track1->BaseSize() < track2Limit - track2->BaseSize();
      }

      static void DistributeIncreaseToTrack(GridSizerPhase phase, bool beyondGrowthLimit, GridTrack &track,
                                            LayoutUnit &freeSpace, double shareFraction) noexcept
      {
        auto freeSpaceShare = LayoutUnit(freeSpace.ToDouble() / shareFraction);
        auto growthShare =
          beyondGrowthLimit || track.InfiniteGrowthPotential()
            ? freeSpaceShare
            : std::min(freeSpaceShare, track.GrowthLimit() - TrackSizeForPhase(phase, track, false));
        // A fit-content() track stops growing at its cap.
        if (phase == GridSizerPhase::ResolveMaxContentMaximums && track.GrowthLimitCap())
        {
          auto distanceToCap = *track.GrowthLimitCap() - track.TempSize();
          if (distanceToCap > 0)
          {
            growthShare = std::min(growthShare, distanceToCap);
          }
        }
        track.GrowTempSize(growthShare);
        freeSpace -= growthShare;
      }

      static void DistributeIncreases(bool crossingFlexibleTracks, GridSizerPhase phase,
                                      bool beyondGrowthLimit, List<GridTrack *> &tracks,
                                      LayoutUnit &freeSpace) noexcept
      {
        auto tracksSize = static_cast<uint32>(tracks.size());
        if (!tracksSize)
        {
          return;
        }
        if (!crossingFlexibleTracks)
        {
          // By growth potential, even beyond growth limits, for the tracks with fit-content() caps.
          std::ranges::sort(tracks, SortByGrowthPotential);
          for (uint32 i = 0; i < tracksSize; ++i)
          {
            DistributeIncreaseToTrack(phase, beyondGrowthLimit, *tracks[i], freeSpace, tracksSize - i);
          }
          return;
        }
        // Flexible tracks share by their flex factors.
        List<double> fractionsOfRemainingSpace(tracksSize);
        double weightSum = 0;
        for (auto i = static_cast<int32>(tracksSize) - 1; i >= 0; --i)
        {
          auto weight = tracks[static_cast<size_t>(i)]->CachedTrackSize().MaxTrackBreadth().GetFlex().Value;
          weightSum += weight;
          fractionsOfRemainingSpace[static_cast<size_t>(i)] =
            weightSum > 0 ? weightSum / weight : tracksSize - i;
        }
        for (uint32 i = 0; i < tracksSize; ++i)
        {
          DistributeIncreaseToTrack(phase, beyondGrowthLimit, *tracks[i], freeSpace,
                                    fractionsOfRemainingSpace[i]);
        }
      }

      static void DistributeSpaceToTracks(bool crossingFlexibleTracks, GridSizerPhase phase,
                                          List<GridTrack *> &tracks,
                                          List<GridTrack *> *growBeyondGrowthLimitsTracks,
                                          LayoutUnit &freeSpace) noexcept
      {
        for (auto *track : tracks)
        {
          track->SetTempSize(TrackSizeForPhase(phase, *track, false));
        }
        if (freeSpace > 0)
        {
          DistributeIncreases(crossingFlexibleTracks, phase, false, tracks, freeSpace);
        }
        if (freeSpace > 0 && growBeyondGrowthLimitsTracks)
        {
          DistributeIncreases(crossingFlexibleTracks, phase, true, *growBeyondGrowthLimitsTracks, freeSpace);
        }
        for (auto *track : tracks)
        {
          track->SetPlannedSize(track->PlannedSize() == infinity
                                  ? track->TempSize()
                                  : std::max(track->PlannedSize(), track->TempSize()));
        }
      }

      void ComputeGridContainerIntrinsicSizes() noexcept
      {
        auto contained = !_isDefinite && ChecksExplicitIntrinsicSize(_direction);
        if (_direction == GridTrackSizingDirection::Columns && contained)
        {
          if (auto size = ExplicitIntrinsicSize(_direction))
          {
            _minContentSize = _maxContentSize = *size;
            return;
          }
        }
        _minContentSize = _maxContentSize = 0_lu;
        auto &tracks = Tracks(_direction);
        for (size_t index = 0; index < tracks.size(); ++index)
        {
          auto &track = tracks[index];
          if (contained && IsContainedAutoFitTrack(_direction, index))
          {
            continue;
          }
          _minContentSize += track.BaseSize();
          _maxContentSize += track.GrowthLimitIsInfinite() ? track.BaseSize() : track.GrowthLimit();
          // The caps go, for sorting by growth potential when the tracks are maximized.
          track.SetGrowthLimitCap(null);
        }
      }

      void MaximizeTracks() noexcept
      {
        auto &tracks = Tracks(_direction);
        if (!_isDefinite)
        {
          for (auto &track : tracks)
          {
            track.SetBaseSize(track.GrowthLimit());
          }
          return;
        }
        List<GridTrack *> tracksForDistribution;
        for (auto &track : tracks)
        {
          track.SetPlannedSize(track.BaseSize());
          tracksForDistribution.push_back(&track);
        }
        auto freeSpace = *FreeSpace(_direction);
        DistributeSpaceToTracks(false, GridSizerPhase::MaximizeTracks, tracksForDistribution, nullptr,
                                freeSpace);
        // What the tracks take is no longer free.
        SetFreeSpace(_direction, freeSpace);
        for (auto *track : tracksForDistribution)
        {
          track->SetBaseSize(track->PlannedSize());
        }
      }

      KRYS_NODISCARD double
        ComputeFlexFactorUnitSize(double flexFactorSum, LayoutUnit leftOverSpace,
                                  const List<uint32> &flexibleTracksIndexes,
                                  HashSet<uint32> tracksToTreatAsInflexible) const noexcept
      {
        const auto &tracks = Tracks(_direction);
        // Flex factors summing to less than 1 don't grow the unit.
        auto hypotheticalFactorUnitSize = leftOverSpace.ToDouble() / std::max<double>(1, flexFactorSum);
        auto validFlexFactorUnit = true;
        for (auto index : flexibleTracksIndexes)
        {
          if (tracksToTreatAsInflexible.contains(index))
          {
            continue;
          }
          auto baseSize = tracks[index].BaseSize();
          auto flexFactor = tracks[index].CachedTrackSize().MaxTrackBreadth().GetFlex().Value;
          // A track whose base size is more than its share is inflexible.
          if (baseSize.ToDouble() > hypotheticalFactorUnitSize * flexFactor)
          {
            leftOverSpace -= baseSize;
            flexFactorSum -= flexFactor;
            tracksToTreatAsInflexible.insert(index);
            validFlexFactorUnit = false;
          }
        }
        if (!validFlexFactorUnit)
        {
          return ComputeFlexFactorUnitSize(flexFactorSum, leftOverSpace, flexibleTracksIndexes,
                                           krys::move(tracksToTreatAsInflexible));
        }
        return hypotheticalFactorUnitSize;
      }

      /// @brief The size of 1fr filling @p leftOverSpace in @p tracksSpan.
      /// @see https://drafts.csswg.org/css-grid-2/#algo-find-fr-size
      KRYS_NODISCARD double FindFrUnitSize(const GridSpan &tracksSpan,
                                           LayoutUnit leftOverSpace) const noexcept
      {
        if (leftOverSpace <= 0)
        {
          return 0;
        }
        const auto &tracks = Tracks(_direction);
        double flexFactorSum = 0;
        List<uint32> flexibleTracksIndexes;
        for (auto trackIndex : tracksSpan)
        {
          const auto &trackSize = tracks[trackIndex].CachedTrackSize();
          if (!trackSize.MaxTrackBreadth().IsFlex())
          {
            leftOverSpace -= tracks[trackIndex].BaseSize();
          }
          else
          {
            flexibleTracksIndexes.push_back(trackIndex);
            flexFactorSum += trackSize.MaxTrackBreadth().GetFlex().Value;
          }
        }
        return ComputeFlexFactorUnitSize(flexFactorSum, leftOverSpace, flexibleTracksIndexes, {});
      }

      KRYS_NODISCARD double FindUsedFlexFraction(Maybe<LayoutUnit> freeSpace) const noexcept
      {
        const auto &tracks = Tracks(_direction);
        auto allTracksSpan = GridSpan::TranslatedDefiniteGridSpan(0, static_cast<uint32>(tracks.size()));
        if (_isDefinite)
        {
          return FindFrUnitSize(allTracksSpan, *freeSpace);
        }
        double flexFraction = 0;
        for (auto trackIndex : _flexibleSizedTracks)
        {
          const auto &track = tracks[trackIndex];
          auto flexFactor = track.CachedTrackSize().MaxTrackBreadth().GetFlex().Value;
          flexFraction =
            std::max(flexFraction, track.BaseSize().ToDouble() / std::max<double>(1, flexFactor));
        }
        // Sized as if empty, its items don't count.
        if (!_grid.HasGridItems()
            || (ChecksExplicitIntrinsicSize(_direction) && !ExplicitIntrinsicSize(_direction)))
        {
          return flexFraction;
        }
        if (_masonryAxis)
        {
          return std::max(flexFraction, MasonryFlexFraction());
        }
        HashSet<const ElementBox *> itemsSet;
        for (auto trackIndex : _flexibleSizedTracks)
        {
          List<const ElementBox *> items;
          CollectTrackItems(*this, trackIndex, itemsSet, items);
          for (const auto *item : items)
          {
            // Without the gutters, which the fr size leaves out.
            auto span = AreaOf(*item).Span(_direction);
            auto leftOverSpace =
              MaxContentContribution(*item)
              - GuttersSize(_direction, span.StartLine(), span.IntegerSpan(), AvailableSpace());
            flexFraction = std::max(flexFraction, FindFrUnitSize(span, leftOverSpace));
          }
        }
        return flexFraction;
      }

      void ComputeFlexSizedTracksGrowth(double flexFraction, List<LayoutUnit> &increments,
                                        LayoutUnit &totalGrowth) const noexcept
      {
        const auto &tracks = Tracks(_direction);
        // The fractions each track's size loses to LayoutUnit carry over to the next.
        double leftOverSize = 0;
        for (size_t i = 0; i < _flexibleSizedTracks.size(); ++i)
        {
          const auto &track = tracks[_flexibleSizedTracks[i]];
          auto oldBaseSize = track.BaseSize();
          auto frShare =
            flexFraction * track.CachedTrackSize().MaxTrackBreadth().GetFlex().Value + leftOverSize;
          auto stretchedSize = LayoutUnit(frShare);
          auto newBaseSize = std::max(oldBaseSize, stretchedSize);
          increments[i] = newBaseSize - oldBaseSize;
          totalGrowth += increments[i];
          leftOverSize = std::max(frShare - stretchedSize.ToDouble(), 0.0);
        }
      }

      /// @brief With rows in an indefinite height, the flex fraction again if they'd make the grid shorter
      /// than its min height or taller than its max height, filling that.
      KRYS_NODISCARD bool RecomputeUsedFlexFractionIfNeeded(double &flexFraction,
                                                            LayoutUnit totalGrowth) const noexcept
      {
        if (_isDefinite || _direction == GridTrackSizingDirection::Columns)
        {
          return false;
        }
        auto rowsSize = totalGrowth + TrackBasedSize(GridTrackSizingDirection::Rows);
        auto checkMinSize = _minHeight && rowsSize < *_minHeight;
        auto checkMaxSize = _maxHeight && rowsSize > *_maxHeight;
        if (!checkMinSize && !checkMaxSize)
        {
          return false;
        }
        auto freeSpace = checkMaxSize ? *_maxHeight : -1_lu;
        freeSpace = std::max(freeSpace, _minHeight.value_or(0_lu))
                    - GuttersSize(GridTrackSizingDirection::Rows, 0, static_cast<uint32>(_rows.size()),
                                  AvailableSpace());
        flexFraction = FindFrUnitSize(
          GridSpan::TranslatedDefiniteGridSpan(0, static_cast<uint32>(_rows.size())), freeSpace);
        return true;
      }

      void StretchFlexibleTracks(Maybe<LayoutUnit> freeSpace) noexcept
      {
        if (_flexibleSizedTracks.empty())
        {
          return;
        }
        auto flexFraction = FindUsedFlexFraction(freeSpace);
        auto totalGrowth = 0_lu;
        List<LayoutUnit> increments(_flexibleSizedTracks.size());
        ComputeFlexSizedTracksGrowth(flexFraction, increments, totalGrowth);
        if (RecomputeUsedFlexFractionIfNeeded(flexFraction, totalGrowth))
        {
          totalGrowth = 0_lu;
          ComputeFlexSizedTracksGrowth(flexFraction, increments, totalGrowth);
        }
        auto &tracks = Tracks(_direction);
        for (size_t i = 0; i < _flexibleSizedTracks.size(); ++i)
        {
          if (auto increment = increments[i])
          {
            auto &track = tracks[_flexibleSizedTracks[i]];
            track.SetBaseSize(track.BaseSize() + increment);
          }
        }
        if (auto current = FreeSpace(_direction))
        {
          SetFreeSpace(_direction, *current - totalGrowth);
        }
        _maxContentSize += totalGrowth;
      }

      void StretchAutoTracks() noexcept
      {
        auto currentFreeSpace = 0_lu;
        if (_isDefinite)
        {
          currentFreeSpace = *FreeSpace(_direction);
        }
        else if (_direction == GridTrackSizingDirection::Rows && _minHeight)
        {
          currentFreeSpace = *_minHeight - TrackBasedSize(GridTrackSizingDirection::Rows);
        }
        if (_autoSizedTracksForStretch.empty() || currentFreeSpace <= 0
            || ContentAlignment(_direction).Distribution() != css::used::ContentDistribution::Stretch)
        {
          return;
        }
        auto sizeToIncrease = currentFreeSpace / static_cast<int32>(_autoSizedTracksForStretch.size());
        auto &tracks = Tracks(_direction);
        for (auto trackIndex : _autoSizedTracksForStretch)
        {
          auto &track = tracks[trackIndex];
          track.SetBaseSize(track.BaseSize() + sizeToIncrease);
        }
        SetFreeSpace(_direction, 0_lu);
      }

#pragma endregion
    };
  }

  Pair<LayoutUnit, LayoutUnit> GridAxisLayout::AreaPosition(const GridSpan &span) const noexcept
  {
    auto start = Positions[span.StartLine()];
    auto end = Positions[span.EndLine()];
    // The positions include the gaps and content distribution's space, but the last track has none after,
    // nor a collapsed one.
    if (span.EndLine() < Positions.size() - 1 && !std::ranges::binary_search(CollapsedTracks, span.EndLine()))
    {
      end -= Gap + DistributionOffset;
    }
    return {start, end};
  }

  LayoutUnit GridAxisLayout::AreaBreadth(const GridSpan &span) const noexcept
  {
    return Positions[span.EndLine() - 1] - Positions[span.StartLine()] + Sizes[span.EndLine() - 1];
  }

  bool IsGridMasonry(const ElementBox &box, GridTrackSizingDirection direction) noexcept
  {
    // A subgrid's tracks in its parent's masonry axis are masonry too, as the render tree has it.
    const auto &style = box.Style();
    if (style.GridTemplateList(direction).Subgrid && !box.IsInitialContainingBlock()
        && box.Parent().IsGridFormattingContext())
    {
      return IsGridMasonry(box.Parent(), direction);
    }
    if (!box.IsGridLanesBox())
    {
      return false;
    }
    return (direction == GridTrackSizingDirection::Columns) == style.GridAutoFlow().IsColumn();
  }

  bool IsGridSubgrid(const ElementBox &box, GridTrackSizingDirection direction) noexcept
  {
    if (!box.HasSubgridTracks())
    {
      return false;
    }
    // One that establishes an independent formatting context isn't one.
    const auto &style = box.Style();
    if (!style.GridTemplateList(direction).Subgrid || !box.IsGridFormattingContext()
        || box.IsOutOfFlowPositioned() || style.UsedFloat() != css::computed::Float::None
        || style.ContainerType() != css::computed::ContainerType::Normal)
    {
      return false;
    }
    auto contain = css::used::Contain(style);
    if (contain.Contains(css::computed::ContainValue::Layout)
        || contain.Contains(css::computed::ContainValue::Paint))
    {
      return false;
    }
    // Nor in a masonry container's masonry axis.
    const auto &parent = box.Parent();
    return parent.IsGridFormattingContext()
           && !IsGridMasonry(parent, css::GridDirectionAlong(parent.Style().GetWritingMode(),
                                                             style.GetWritingMode(), direction));
  }

  css::used::SelfAlignment GridItemSelfAlignment(const ElementBox &container, const ElementBox &item,
                                                 GridTrackSizingDirection alignmentContext) noexcept
  {
    // A subgrid stretches in the axes it's a subgrid in.
    if (GridSubgridAxis(container, item, alignmentContext))
    {
      return css::used::SelfAlignment {css::used::SelfPosition::Stretch};
    }
    const auto &style = container.Style();
    const auto &itemStyle = item.Style();
    auto normal = css::used::SelfAlignment {item.IsReplacedBox() ? css::used::SelfPosition::Start
                                                                 : css::used::SelfPosition::Stretch};
    if (alignmentContext == GridTrackSizingDirection::Columns)
    {
      return css::ToUsed<css::used::SelfAlignment>(
        itemStyle.JustifySelf(), style.JustifyItems(), normal,
        css::used::SelfAlignmentContext {LogicalBoxAxis::Inline, style.GetWritingMode(),
                                         itemStyle.GetWritingMode()});
    }
    return css::ToUsed<css::used::SelfAlignment>(
      itemStyle.AlignSelf(), style.AlignItems(), normal,
      css::used::SelfAlignmentContext {LogicalBoxAxis::Block, style.GetWritingMode(),
                                       itemStyle.GetWritingMode()});
  }

  namespace
  {
    KRYS_NODISCARD BoxSide GridBlockStartSide(WritingMode writingMode) noexcept
    {
      if (writingMode.IsHorizontal())
      {
        return writingMode.IsBlockFlipped() ? BoxSide::Bottom : BoxSide::Top;
      }
      return writingMode.IsBlockFlipped() ? BoxSide::Right : BoxSide::Left;
    }

    KRYS_NODISCARD BoxSide GridInlineStartSide(WritingMode writingMode) noexcept
    {
      if (writingMode.IsHorizontal())
      {
        return writingMode.IsInlineLeftToRight() ? BoxSide::Left : BoxSide::Right;
      }
      return writingMode.IsInlineTopToBottom() ? BoxSide::Top : BoxSide::Bottom;
    }

    /// @brief The physical side that the axis of a grid's tracks in @p direction starts from.
    KRYS_NODISCARD BoxSide GridAxisStartSide(WritingMode writingMode,
                                             css::GridTrackSizingDirection direction) noexcept
    {
      return direction == css::GridTrackSizingDirection::Rows ? GridBlockStartSide(writingMode)
                                                              : GridInlineStartSide(writingMode);
    }

    /// @brief The writing mode that @p item's baselines are of along the axis of @p container's tracks in
    /// @p alignmentContext: its own if its lines run along the tracks, or else one whose lines would.
    KRYS_NODISCARD WritingMode GridBaselineWritingMode(
      WritingMode container, WritingMode item, css::GridTrackSizingDirection alignmentContext) noexcept
    {
      auto isOrthogonal = container.IsHorizontal() != item.IsHorizontal();
      if (alignmentContext == css::GridTrackSizingDirection::Rows)
      {
        return isOrthogonal ? container : item;
      }
      if (isOrthogonal)
      {
        return item;
      }
      if (item.IsVertical())
      {
        return {};
      }
      return {item.IsBidiLTR() ? StyleWritingMode::VerticalLr : StyleWritingMode::VerticalRl,
              text::TextDirection::LTR, TextOrientation::Sideways};
    }
  }

  bool GridItemStartsWithGrid(const ElementBox &container, const ElementBox &item,
                              css::GridTrackSizingDirection direction) noexcept
  {
    auto writingMode = container.Style().GetWritingMode();
    auto itemWritingMode = item.Style().GetWritingMode();
    auto itemDirection = direction;
    if (writingMode.IsHorizontal() != itemWritingMode.IsHorizontal())
    {
      itemDirection = direction == css::GridTrackSizingDirection::Rows
                        ? css::GridTrackSizingDirection::Columns
                        : css::GridTrackSizingDirection::Rows;
    }
    return GridAxisStartSide(writingMode, direction) == GridAxisStartSide(itemWritingMode, itemDirection);
  }

  GridItemBaseline GridItemBaselineIn(const ElementBox &container, const ElementBox &item,
                                      css::GridTrackSizingDirection alignmentContext,
                                      css::used::SelfPosition preference, const GridLaidOutItem &laidOut,
                                      LayoutUnit marginStart, LayoutUnit marginEnd) noexcept
  {
    auto inRows = alignmentContext == css::GridTrackSizingDirection::Rows;
    auto writingMode = container.Style().GetWritingMode();
    auto baselineWritingMode =
      GridBaselineWritingMode(writingMode, item.Style().GetWritingMode(), alignmentContext);
    auto axisStart = GridAxisStartSide(writingMode, alignmentContext);
    auto isFirst = preference == css::used::SelfPosition::Baseline;
    auto size = inRows ? laidOut.Height : laidOut.Width;

    // From the item's start edge along the axis.
    auto baseline = inRows ? (isFirst ? laidOut.FirstBaseline : laidOut.LastBaseline)
                           : (isFirst ? laidOut.FirstBaselineAcross : laidOut.LastBaselineAcross);
    if (baseline && !inRows && !writingMode.IsBidiLTR())
    {
      baseline = size - *baseline;
    }
    if (!baseline)
    {
      // The line-under edge, or the middle where the grid's lines are aligned by that.
      auto under = baselineWritingMode.IsHorizontal()     ? BoxSide::Bottom
                   : baselineWritingMode.IsLineOverLeft() ? BoxSide::Right
                                                          : BoxSide::Left;
      baseline = writingMode.PrefersCentralBaseline() ? size / 2 : under == axisStart ? 0_lu : size;
    }
    auto startsWithAxis = GridBlockStartSide(baselineWritingMode) == axisStart;
    if (startsWithAxis != isFirst)
    {
      return {true, marginEnd + size - *baseline};
    }
    return {false, marginStart + *baseline};
  }

  GridItemWidths GridTrackSizer::IntrinsicWidths(const ElementBox &container, GridItemMeasurer &measurer,
                                                 const GridSubgridParent *subgridParent,
                                                 Maybe<LayoutUnit> minWidth, Maybe<LayoutUnit> maxWidth,
                                                 Maybe<LayoutUnit> height, Maybe<LayoutUnit> minHeight,
                                                 Maybe<LayoutUnit> maxHeight) noexcept
  {
    GridSizerAlgorithm algorithm(container, measurer, subgridParent);
    return algorithm.IntrinsicWidths(minWidth, maxWidth, height, minHeight, maxHeight);
  }

  GridTrackLayout GridTrackSizer::Layout(const ElementBox &container, GridItemMeasurer &measurer,
                                         const GridSubgridParent *subgridParent, LayoutUnit contentWidth,
                                         Maybe<LayoutUnit> contentHeight, Maybe<LayoutUnit> minHeight,
                                         Maybe<LayoutUnit> maxHeight) noexcept
  {
    GridSizerAlgorithm algorithm(container, measurer, subgridParent);
    return algorithm.Layout(contentWidth, contentHeight, minHeight, maxHeight);
  }
}
