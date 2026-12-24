/*
 * Copyright (C) 2014-2017 Igalia S.L.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/CSS/Grid/GridPositionsResolver.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridPosition.hpp"
#include "Krystal.Web/CSS/Grid/GridPositionSide.hpp"
#include "Krystal.Web/CSS/Grid/GridTrackSizingDirection.hpp"
#include "Krystal.Web/Rendering/Grid/AncestorSubgridIterator.hpp"
#include "Krystal.Web/Rendering/Grid/GridLayoutFunctions.hpp"
#include "Krystal.Web/Rendering/Grid/RenderGrid.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/Style/GridArea.hpp"
#include <algorithm>
#include <cstdlib>

namespace krys::web::css
{
  bool GridTracksRunBackwards(WritingMode writingMode, GridTrackSizingDirection direction) noexcept
  {
    if (direction == GridTrackSizingDirection::Rows)
    {
      return writingMode.IsBlockFlipped();
    }
    return writingMode.IsHorizontal() ? !writingMode.IsInlineLeftToRight()
                                      : !writingMode.IsInlineTopToBottom();
  }

  GridTrackSizingDirection GridDirectionAlong(WritingMode writingMode, WritingMode otherWritingMode,
                                              GridTrackSizingDirection direction) noexcept
  {
    if (writingMode.IsHorizontal() == otherWritingMode.IsHorizontal())
    {
      return direction;
    }
    return direction == GridTrackSizingDirection::Columns ? GridTrackSizingDirection::Rows
                                                          : GridTrackSizingDirection::Columns;
  }

  namespace
  {
    KRYS_NODISCARD bool IsSubgridContainer(const GridPlacementContainer &container,
                                           GridTrackSizingDirection direction) noexcept
    {
      if (container.Renderer)
      {
        return container.Renderer->IsSubgrid(direction);
      }
      return direction == GridTrackSizingDirection::Columns ? container.SubgridColumns
                                                            : container.SubgridRows;
    }

    /// @brief The lines of the area in its parent grid of @p subgrid, outside the render tree.
    KRYS_NODISCARD GridSpan SpanInParentOf(const GridPlacementContainer &subgrid,
                                           GridTrackSizingDirection direction) noexcept
    {
      return direction == GridTrackSizingDirection::Columns
               ? GridSpan::TranslatedDefiniteGridSpan(subgrid.ColumnStartInParent, subgrid.ColumnEndInParent)
               : GridSpan::TranslatedDefiniteGridSpan(subgrid.RowStartInParent, subgrid.RowEndInParent);
    }

    /// @brief Whether a grid's tracks in @p direction run from the right or bottom.
    KRYS_NODISCARD bool IsFlippedPlacementContainer(const GridPlacementContainer &container,
                                                    GridTrackSizingDirection direction) noexcept
    {
      return GridTracksRunBackwards(container.Style->GetWritingMode(), direction);
    }

    KRYS_NODISCARD uint32 AutoRepeatCount(const GridPlacementContainer &container,
                                          GridTrackSizingDirection direction) noexcept
    {
      return direction == GridTrackSizingDirection::Columns ? container.AutoRepeatColumns
                                                            : container.AutoRepeatRows;
    }

    KRYS_NODISCARD Maybe<GridTrackSizingDirection>
      RenderSubgridAxis(const RenderBox &gridItem, GridTrackSizingDirection direction) noexcept
    {
      const auto *renderGrid = DynamicDowncast<RenderGrid>(gridItem);
      return renderGrid && renderGrid->IsSubgrid(direction) ? Maybe<GridTrackSizingDirection>(direction)
                                                            : null;
    }

    KRYS_NODISCARD GridPlacementContainer PlacementContainerOf(const RenderGrid &grid) noexcept
    {
      return {&grid.Style(), grid.AutoRepeatCountForDirection(GridTrackSizingDirection::Rows),
              grid.AutoRepeatCountForDirection(GridTrackSizingDirection::Columns), &grid};
    }

    /// @brief The lines of a grid with a given name, including the ones in its auto repeat tracks.
    class NamedLineCollectionBase
    {
      KRYS_NON_COPY_MOVABLE(NamedLineCollectionBase);

    protected:
      const List<uint32> *_namedLinesIndices {nullptr};
      const List<uint32> *_autoRepeatNamedLinesIndices {nullptr};
      const List<uint32> *_implicitNamedLinesIndices {nullptr};

      List<uint32> _inheritedNamedLinesIndices;

      uint32 _insertionPoint {0};
      uint32 _lastLine {0};
      uint32 _autoRepeatTotalTracks {0};
      uint32 _autoRepeatLines {0};
      uint32 _autoRepeatTrackListLength {0};
      bool _isSubgrid {false};

    public:
      NamedLineCollectionBase(const GridPlacementContainer &initialGrid, const CSSOMString &name,
                              GridPositionSide side, bool nameIsAreaName) noexcept;

      KRYS_NODISCARD bool HasNamedLines() const noexcept;

      KRYS_NODISCARD bool HasExplicitNamedLines() const noexcept;

      KRYS_NODISCARD bool Contains(uint32 line) const noexcept;

    protected:
      void EnsureInheritedNamedIndices() noexcept;
    };

    /// @brief The lines of a grid with a given name, including the ones it inherits from the grids it's a
    /// subgrid of.
    class NamedLineCollection : public NamedLineCollectionBase
    {
      KRYS_NON_COPY_MOVABLE(NamedLineCollection);

    public:
      NamedLineCollection(const GridPlacementContainer &initialGrid, const CSSOMString &name,
                          GridPositionSide side, bool nameIsAreaName = false) noexcept;

      KRYS_NODISCARD int FirstPosition() const noexcept;

      KRYS_NODISCARD uint32 LastLine() const noexcept;

    private:
      KRYS_NODISCARD int FirstExplicitPosition() const noexcept;
    };

    KRYS_NODISCARD inline bool IsStartSide(GridPositionSide side) noexcept
    {
      return side == GridPositionSide::ColumnStartSide || side == GridPositionSide::RowStartSide;
    }

    KRYS_NODISCARD inline GridTrackSizingDirection DirectionFromSide(GridPositionSide side) noexcept
    {
      return side == GridPositionSide::ColumnStartSide || side == GridPositionSide::ColumnEndSide
               ? GridTrackSizingDirection::Columns
               : GridTrackSizingDirection::Rows;
    }

    KRYS_NODISCARD CSSOMString ImplicitNamedGridLineForSide(const CSSOMString &lineName,
                                                            GridPositionSide side) noexcept
    {
      return lineName + (IsStartSide(side) ? u8"-start" : u8"-end");
    }

    KRYS_NODISCARD uint32 ExplicitGridSizeForSide(const GridPlacementContainer &gridContainer,
                                                  GridPositionSide side) noexcept
    {
      return GridPositionsResolver::ExplicitGridCount(gridContainer, DirectionFromSide(side));
    }

    KRYS_NODISCARD inline GridPositionSide TransposedSide(GridPositionSide side) noexcept
    {
      switch (side)
      {
        case GridPositionSide::ColumnStartSide: return GridPositionSide::RowStartSide;
        case GridPositionSide::ColumnEndSide:   return GridPositionSide::RowEndSide;
        case GridPositionSide::RowStartSide:    return GridPositionSide::ColumnStartSide;
        default:                                return GridPositionSide::ColumnEndSide;
      }
    }

    KRYS_NODISCARD Maybe<int> ClampedImplicitLineForArea(const ComputedStyle &style, const CSSOMString &name,
                                                         int min, int max, GridTrackSizingDirection direction,
                                                         bool isStartSide) noexcept
    {
      auto &areas = style.GridTemplateAreas().Map.Map;
      auto gridAreaIt = areas.find(name);
      if (gridAreaIt != areas.end())
      {
        auto &gridArea = gridAreaIt->second;
        auto gridSpan = gridArea.Span(direction);
        if (gridSpan.Clamp(min, max))
        {
          return isStartSide ? static_cast<int>(gridSpan.StartLine()) : static_cast<int>(gridSpan.EndLine());
        }
      }
      return null;
    }

    template <typename TMap>
    KRYS_NODISCARD const List<uint32> *FindIndices(const TMap &map, const CSSOMString &name) noexcept
    {
      auto iterator = map.find(name);
      return iterator == map.end() ? nullptr : &iterator->second;
    }

    NamedLineCollectionBase::NamedLineCollectionBase(const GridPlacementContainer &initialGrid,
                                                     const CSSOMString &name, GridPositionSide side,
                                                     bool nameIsAreaName) noexcept
    {
      CSSOMString lineName = nameIsAreaName ? ImplicitNamedGridLineForSide(name, side) : name;
      auto direction = DirectionFromSide(side);
      const auto *grid = &initialGrid;
      const auto *gridContainerStyle = grid->Style;

      _lastLine = ExplicitGridSizeForSide(*grid, side);

      auto &tracks = gridContainerStyle->GridTemplateList(direction);
      auto &gridLineNames = tracks.NamedLines.Map;
      auto &autoRepeatGridLineNames = tracks.AutoRepeatNamedLines.Map;
      auto &implicitGridLineNames =
        gridContainerStyle->GridTemplateAreas().ImplicitNamedGridLines(direction).Map;

      _namedLinesIndices = FindIndices(gridLineNames, lineName);
      _autoRepeatNamedLinesIndices = FindIndices(autoRepeatGridLineNames, lineName);
      _implicitNamedLinesIndices = FindIndices(implicitGridLineNames, lineName);
      _isSubgrid = IsSubgridContainer(*grid, direction);

      _autoRepeatTotalTracks = AutoRepeatCount(*grid, direction);
      _autoRepeatTrackListLength = static_cast<uint32>(tracks.AutoRepeatSizes.size());
      _autoRepeatLines = 0;
      _insertionPoint = tracks.AutoRepeatInsertionPoint;

      if (!_isSubgrid)
      {
        if (tracks.Subgrid)
        {
          // If subgrid was specified, but the grid wasn't able to actually become a subgrid, the used
          // value of the style should be the initial 'none' value.
          _namedLinesIndices = nullptr;
          _autoRepeatNamedLinesIndices = nullptr;
        }
        return;
      }

      if (_implicitNamedLinesIndices)
      {
        // The implicit lines list was created based on the areas specified for the grid areas property, but
        // the subgrid might have inherited fewer tracks than needed to cover the specified area. We want to
        // clamp the specified area down to explicit grid we actually have, and then generate implicit
        // -start/-end lines for the new area.
        krys_debug_assert(_implicitNamedLinesIndices->size() == 1);
        _implicitNamedLinesIndices = &_inheritedNamedLinesIndices;

        // Find the area name that creates the implicit line we're looking for. If the input was an area name,
        // then we can use that, otherwise we need to choose the substring and infer which side the input
        // specified. It's possible for authors to manually name a *-start implicit line name for the end line
        // search, and vice-versa, so we need to remember which side we inferred from the name, separately
        // from the side we're searching for.
        CSSOMString areaName = name;
        bool startSide = IsStartSide(side);
        if (!nameIsAreaName)
        {
          size_t suffix = name.find(u8"-start");
          if (suffix == CSSOMString::npos)
          {
            suffix = name.find(u8"-end");
            krys_debug_assert(suffix != CSSOMString::npos);
            startSide = false;
          }
          else
          {
            startSide = true;
          }
          areaName = name.substr(0, suffix);
        }
        auto implicitLine = ClampedImplicitLineForArea(*gridContainerStyle, areaName, 0,
                                                       static_cast<int>(_lastLine), direction, startSide);
        if (implicitLine)
        {
          _inheritedNamedLinesIndices.push_back(static_cast<uint32>(*implicitLine));
        }
      }

      krys_debug_assert(!_autoRepeatTotalTracks);
      _autoRepeatTrackListLength = static_cast<uint32>(tracks.AutoRepeatOrderedNamedLines.Map.size());
      if (_autoRepeatTrackListLength)
      {
        auto namedLines = static_cast<uint32>(tracks.OrderedNamedLines.Map.size());
        uint32 totalLines = _lastLine + 1;
        if (namedLines < totalLines)
        {
          // auto repeat in a subgrid specifies the line names that should be repeated, not
          // the tracks.
          _autoRepeatLines = (totalLines - namedLines) / _autoRepeatTrackListLength;
          _autoRepeatLines *= _autoRepeatTrackListLength;
        }
      }
    }

    void NamedLineCollectionBase::EnsureInheritedNamedIndices() noexcept
    {
      if (_implicitNamedLinesIndices != &_inheritedNamedLinesIndices)
      {
        if (_implicitNamedLinesIndices)
        {
          _inheritedNamedLinesIndices.insert(_inheritedNamedLinesIndices.end(),
                                             _implicitNamedLinesIndices->begin(),
                                             _implicitNamedLinesIndices->end());
        }
        _implicitNamedLinesIndices = &_inheritedNamedLinesIndices;
      }
    }

    bool NamedLineCollectionBase::Contains(uint32 line) const noexcept
    {
      krys_debug_assert(HasNamedLines());

      if (line > _lastLine)
      {
        return false;
      }

      auto contains = [](const List<uint32> *indices, uint32 line)
      {
        return indices && std::ranges::find(*indices, line) != indices->end();
      };

      if (contains(_implicitNamedLinesIndices, line))
      {
        return true;
      }

      if (!_autoRepeatTrackListLength || line < _insertionPoint)
      {
        return contains(_namedLinesIndices, line);
      }

      if (_isSubgrid)
      {
        if (line >= _insertionPoint + _autoRepeatLines)
        {
          return contains(_namedLinesIndices, line - _autoRepeatLines);
        }

        if (!_autoRepeatLines)
        {
          return contains(_namedLinesIndices, line);
        }

        uint32 autoRepeatIndexInFirstRepetition = (line - _insertionPoint) % _autoRepeatTrackListLength;
        return contains(_autoRepeatNamedLinesIndices, autoRepeatIndexInFirstRepetition);
      }

      krys_debug_assert(_autoRepeatTotalTracks);

      if (line > _insertionPoint + _autoRepeatTotalTracks)
      {
        return contains(_namedLinesIndices, line - (_autoRepeatTotalTracks - 1));
      }

      if (line == _insertionPoint)
      {
        return contains(_namedLinesIndices, line) || contains(_autoRepeatNamedLinesIndices, 0);
      }

      if (line == _insertionPoint + _autoRepeatTotalTracks)
      {
        return contains(_autoRepeatNamedLinesIndices, _autoRepeatTrackListLength)
               || contains(_namedLinesIndices, _insertionPoint + 1);
      }

      uint32 autoRepeatIndexInFirstRepetition = (line - _insertionPoint) % _autoRepeatTrackListLength;
      if (!autoRepeatIndexInFirstRepetition
          && contains(_autoRepeatNamedLinesIndices, _autoRepeatTrackListLength))
      {
        return true;
      }
      return contains(_autoRepeatNamedLinesIndices, autoRepeatIndexInFirstRepetition);
    }

    NamedLineCollection::NamedLineCollection(const GridPlacementContainer &initialGrid,
                                             const CSSOMString &name, GridPositionSide side,
                                             bool nameIsAreaName) noexcept
        : NamedLineCollectionBase(initialGrid, name, side, nameIsAreaName)
    {
      if (!_lastLine)
      {
        return;
      }
      auto search = GridSpan::TranslatedDefiniteGridSpan(0, _lastLine);
      auto currentSide = side;
      auto direction = DirectionFromSide(currentSide);

      // If we're a subgrid, we want to inherit the line names from any ancestor grids.
      if (!IsSubgridContainer(initialGrid, direction))
      {
        return;
      }
      auto initialFlipped = false;
      // Inherits the lines named so from the parent grid @p parentContainer of a subgrid that's an ancestor
      // (or the initial grid), whose area in it is @p span in @p direction, the other way round if
      // @p reversed.
      auto inheritFrom = [&](const GridPlacementContainer &parentContainer, const ComputedStyle &parentStyle,
                             const GridSpan &span, bool reversed, bool parentFlipped)
      {
        // Translate our explicit grid set of lines into the coordinate space of the
        // parent grid, adjusting direction/side as needed.
        search.TranslateTo(span, reversed);

        auto convertToInitialSpace = [&](uint32 i)
        {
          krys_debug_assert(i >= search.StartLine());
          i -= search.StartLine();
          if (parentFlipped != initialFlipped)
          {
            krys_debug_assert(_lastLine >= i);
            i = _lastLine - i;
          }
          return i;
        };

        // Create a line collection for the parent grid, and check to see if any of our lines
        // are present. If we find any, add them to a locally stored line name list (with numbering
        // relative to our grid).
        bool appended = false;
        NamedLineCollectionBase parentCollection(parentContainer, name, currentSide, nameIsAreaName);
        if (parentCollection.HasNamedLines())
        {
          for (uint32 i = search.StartLine(); i <= search.EndLine(); i++)
          {
            if (parentCollection.Contains(i))
            {
              EnsureInheritedNamedIndices();
              appended = true;
              _inheritedNamedLinesIndices.push_back(convertToInitialSpace(i));
            }
          }
        }

        if (nameIsAreaName)
        {
          // We now need to look at the grid areas for the parent (not the implicit
          // lines for the parent!), and insert the ones that intersect as implicit
          // lines (but in our single combined list).
          auto implicitLine =
            ClampedImplicitLineForArea(parentStyle, name, static_cast<int>(search.StartLine()),
                                       static_cast<int>(search.EndLine()), direction, IsStartSide(side));
          if (implicitLine)
          {
            EnsureInheritedNamedIndices();
            appended = true;
            _inheritedNamedLinesIndices.push_back(convertToInitialSpace(static_cast<uint32>(*implicitLine)));
          }
        }

        if (appended)
        {
          // Re-sort m_inheritedNamedLinesIndices
          std::ranges::sort(_inheritedNamedLinesIndices);
        }
      };

      if (!initialGrid.Renderer)
      {
        // Outside the render tree, each subgrid gives its parent grid and its area in it.
        initialFlipped = IsFlippedPlacementContainer(initialGrid, direction);
        for (const auto *subgrid = &initialGrid; subgrid->Parent && IsSubgridContainer(*subgrid, direction);
             subgrid = subgrid->Parent)
        {
          const auto &parent = *subgrid->Parent;
          // auto-placed subgrids inside a masonry grid do not inherit any line names
          const auto &subgridStyle = *subgrid->Style;
          if ((parent.MasonryRows
               && (subgridStyle.GridItemColumnStart().IsAuto()
                   || subgridStyle.GridItemColumnStart().IsSpan()))
              || (parent.MasonryColumns
                  && (subgridStyle.GridItemRowStart().IsAuto() || subgridStyle.GridItemRowStart().IsSpan())))
          {
            return;
          }
          auto span = SpanInParentOf(*subgrid, direction);
          auto flipped = IsFlippedPlacementContainer(*subgrid, direction);
          if (parent.Style->GetWritingMode().IsHorizontal() != subgridStyle.GetWritingMode().IsHorizontal())
          {
            currentSide = TransposedSide(currentSide);
            direction = DirectionFromSide(currentSide);
          }
          auto parentFlipped = IsFlippedPlacementContainer(parent, direction);
          inheritFrom(parent, *parent.Style, span, parentFlipped != flipped, parentFlipped);
        }
        return;
      }

      initialFlipped = grid_layout_functions::IsFlippedDirection(*initialGrid.Renderer, direction);
      for (auto &currentAncestorSubgrid : AncestorSubgridIterator(initialGrid.Renderer, direction))
      {
        auto *currentAncestorSubgridParent = Downcast<RenderGrid>(currentAncestorSubgrid.Parent());
        auto &currentAncestorStyle = currentAncestorSubgrid.Style();

        // auto-placed subgrids inside a masonry grid do not inherit any line names
        if ((currentAncestorSubgridParent->AreMasonryRows()
             && (currentAncestorStyle.GridItemColumnStart().IsAuto()
                 || currentAncestorStyle.GridItemColumnStart().IsSpan()))
            || (currentAncestorSubgridParent->AreMasonryColumns()
                && (currentAncestorStyle.GridItemRowStart().IsAuto()
                    || currentAncestorStyle.GridItemRowStart().IsSpan())))
        {
          return;
        }
        if (currentAncestorSubgrid.IsHorizontalWritingMode()
            != currentAncestorSubgridParent->IsHorizontalWritingMode())
        {
          currentSide = TransposedSide(currentSide);
        }
        direction = DirectionFromSide(currentSide);

        auto span = currentAncestorSubgridParent->GridSpanForGridItem(currentAncestorSubgrid, direction);
        inheritFrom(PlacementContainerOf(*currentAncestorSubgridParent),
                    currentAncestorSubgridParent->Style(), span,
                    grid_layout_functions::IsSubgridReversedDirection(*currentAncestorSubgridParent,
                                                                      direction, currentAncestorSubgrid),
                    grid_layout_functions::IsFlippedDirection(*currentAncestorSubgridParent, direction));
      }
    }

    bool NamedLineCollectionBase::HasExplicitNamedLines() const noexcept
    {
      if (_namedLinesIndices)
      {
        return true;
      }
      return _autoRepeatNamedLinesIndices && (!_isSubgrid || _autoRepeatLines);
    }

    bool NamedLineCollectionBase::HasNamedLines() const noexcept
    {
      return HasExplicitNamedLines() || (_implicitNamedLinesIndices && !_implicitNamedLinesIndices->empty());
    }

    uint32 NamedLineCollection::LastLine() const noexcept
    {
      return _lastLine;
    }

    int NamedLineCollection::FirstExplicitPosition() const noexcept
    {
      krys_debug_assert(HasExplicitNamedLines());
      uint32 autoRepeats = _isSubgrid ? _autoRepeatLines : _autoRepeatTotalTracks;

      // If there is no auto repeat(), there must be some named line outside, return the 1st one. Also return
      // it if it precedes the auto-repeat().
      if (_namedLinesIndices && (!autoRepeats || _namedLinesIndices->front() <= _insertionPoint))
      {
        return static_cast<int>(_namedLinesIndices->front());
      }

      // Return the 1st named line inside the auto repeat(), if any.
      if (_autoRepeatNamedLinesIndices)
      {
        return static_cast<int>(_autoRepeatNamedLinesIndices->front() + _insertionPoint);
      }

      // The 1st named line must be after the auto repeat().
      krys_debug_assert(_namedLinesIndices);
      if (_isSubgrid)
      {
        return static_cast<int>(_namedLinesIndices->front() + autoRepeats);
      }
      return static_cast<int>(_namedLinesIndices->front() + autoRepeats - 1);
    }

    int NamedLineCollection::FirstPosition() const noexcept
    {
      krys_debug_assert(HasNamedLines());
      if (!_implicitNamedLinesIndices)
      {
        return FirstExplicitPosition();
      }
      if (!HasExplicitNamedLines())
      {
        return static_cast<int>(_implicitNamedLinesIndices->front());
      }
      return std::min<int>(FirstExplicitPosition(), static_cast<int>(_implicitNamedLinesIndices->front()));
    }

    /// @see https://drafts.csswg.org/css-grid-2/#indefinite-grid-span
    KRYS_NODISCARD bool IsIndefiniteSpan(const computed::GridPosition &initialPosition,
                                         const computed::GridPosition &finalPosition) noexcept
    {
      if (initialPosition.IsAuto())
      {
        return !finalPosition.IsSpan();
      }
      if (finalPosition.IsAuto())
      {
        return !initialPosition.IsSpan();
      }
      return false;
    }

    KRYS_NODISCARD bool HasNamedGridLine(const computed::GridPosition &position) noexcept
    {
      return position.SwitchOn([](const computed::GridPosition::Explicit &explicitPosition)
                               { return explicitPosition.Name.Value != null; },
                               [](const computed::GridPosition::Span &spanPosition)
                               { return spanPosition.Name.Value != null; }, [](const CustomIdentifier &)
                               { return true; }, [](const keywords::Auto &) { return false; });
    }

    KRYS_NODISCARD computed::GridPosition SpanPosition(int span) noexcept
    {
      auto spanPosition = computed::GridPosition::Span {};
      spanPosition.Position = computed::GridPosition::Span::PositionType {span};
      return computed::GridPosition {spanPosition};
    }

    KRYS_NODISCARD Pair<computed::GridPosition, computed::GridPosition>
      AdjustGridPositionsFromStyle(const ComputedStyle &gridItemStyle,
                                   Maybe<GridTrackSizingDirection> gridItemSubgridAxis,
                                   GridTrackSizingDirection direction) noexcept
    {
      auto initialPosition = gridItemStyle.GridItemStart(direction);
      auto finalPosition = gridItemStyle.GridItemEnd(direction);

      // We must handle the placement error handling code here instead of in `AdjustComputedStyle` because we
      // don't want to overwrite the specified values.
      if (initialPosition.IsSpan() && finalPosition.IsSpan())
      {
        finalPosition = keywords::Auto {};
      }

      // If the grid item has an automatic position and a grid span for a named line in a given dimension,
      // instead treat the grid span as one.
      if (initialPosition.IsAuto() && finalPosition.IsSpan() && HasNamedGridLine(finalPosition))
      {
        finalPosition = SpanPosition(1);
      }
      if (finalPosition.IsAuto() && initialPosition.IsSpan() && HasNamedGridLine(initialPosition))
      {
        initialPosition = SpanPosition(1);
      }

      if (IsIndefiniteSpan(initialPosition, finalPosition))
      {
        if (gridItemSubgridAxis)
        {
          // Indefinite span for an item that is subgridded in this axis.
          int lineCount = static_cast<int>(
            gridItemStyle.GridTemplateList(*gridItemSubgridAxis).OrderedNamedLines.Map.size());

          if (initialPosition.IsAuto())
          {
            // Set initial position to span <line names - 1>
            initialPosition = SpanPosition(std::max(1, lineCount - 1));
          }
          else
          {
            // Set final position to span <line names - 1>
            finalPosition = SpanPosition(std::max(1, lineCount - 1));
          }
        }
      }

      return {krys::move(initialPosition), krys::move(finalPosition)};
    }

    KRYS_NODISCARD uint32 LookAheadForNamedGridLine(int start, uint32 numberOfLines,
                                                    NamedLineCollection &linesCollection) noexcept
    {
      krys_debug_assert(numberOfLines);

      // Only implicit lines on the search direction are assumed to have the given name, so we can start to
      // look from first line.
      // @see https://drafts.csswg.org/css-grid/#grid-placement-span-int
      uint32 end = static_cast<uint32>(std::max(start, 0));

      if (!linesCollection.HasNamedLines())
      {
        return std::max(end, linesCollection.LastLine() + 1) + numberOfLines - 1;
      }

      for (; numberOfLines; ++end)
      {
        if (end > linesCollection.LastLine() || linesCollection.Contains(end))
        {
          numberOfLines--;
        }
      }

      krys_debug_assert(end);
      return end - 1;
    }

    KRYS_NODISCARD int LookBackForNamedGridLine(int end, uint32 numberOfLines,
                                                NamedLineCollection &linesCollection) noexcept
    {
      krys_debug_assert(numberOfLines);

      // Only implicit lines on the search direction are assumed to have the given name, so we can start to
      // look from last line.
      // @see https://drafts.csswg.org/css-grid/#grid-placement-span-int
      int start = std::min<int>(end, static_cast<int>(linesCollection.LastLine()));

      if (!linesCollection.HasNamedLines())
      {
        return std::min(start, -1) - static_cast<int>(numberOfLines) + 1;
      }

      for (; numberOfLines; --start)
      {
        if (start < 0 || linesCollection.Contains(static_cast<uint32>(start)))
        {
          numberOfLines--;
        }
      }

      return start + 1;
    }

    KRYS_NODISCARD CSSOMString NameOf(const CustomIdentifier &name) noexcept
    {
      return name.Value.ToString();
    }

    KRYS_NODISCARD int ResolveNamedGridLinePositionFromStyle(const GridPlacementContainer &gridContainer,
                                                             const CustomIdentifier &name, int position,
                                                             GridPositionSide side) noexcept
    {
      NamedLineCollection linesCollection(gridContainer, NameOf(name), side);

      if (position > 0)
      {
        return static_cast<int>(
          LookAheadForNamedGridLine(0, static_cast<uint32>(std::abs(position)), linesCollection));
      }
      return LookBackForNamedGridLine(static_cast<int>(linesCollection.LastLine()),
                                      static_cast<uint32>(std::abs(position)), linesCollection);
    }

    KRYS_NODISCARD GridSpan DefiniteGridSpanWithNamedLineSpanAgainstOpposite(
      int oppositeLine, int spanPosition, GridPositionSide side,
      NamedLineCollection &linesCollection) noexcept
    {
      int start;
      int end;
      if (side == GridPositionSide::RowStartSide || side == GridPositionSide::ColumnStartSide)
      {
        start =
          LookBackForNamedGridLine(oppositeLine - 1, static_cast<uint32>(spanPosition), linesCollection);
        end = oppositeLine;
      }
      else
      {
        start = oppositeLine;
        end = static_cast<int>(
          LookAheadForNamedGridLine(oppositeLine + 1, static_cast<uint32>(spanPosition), linesCollection));
      }

      return GridSpan::UntranslatedDefiniteGridSpan(start, end);
    }

    KRYS_NODISCARD GridSpan ResolveNamedGridLinePositionAgainstOppositePosition(
      const GridPlacementContainer &gridContainer, int oppositeLine, const CustomIdentifier &name,
      int spanPosition, GridPositionSide side) noexcept
    {
      NamedLineCollection linesCollection(gridContainer, NameOf(name), side);

      return DefiniteGridSpanWithNamedLineSpanAgainstOpposite(oppositeLine, spanPosition, side,
                                                              linesCollection);
    }

    KRYS_NODISCARD GridSpan ResolveGridPositionAgainstOppositePosition(
      const GridPlacementContainer &gridContainer, int oppositeLine, const computed::GridPosition &position,
      GridPositionSide side) noexcept
    {
      krys_debug_assert(position.ShouldBeResolvedAgainstOppositePosition());

      return position.SwitchOn(
        [&](const keywords::Auto &) -> GridSpan
        {
          if (IsStartSide(side))
          {
            return GridSpan::UntranslatedDefiniteGridSpan(oppositeLine - 1, oppositeLine);
          }
          return GridSpan::UntranslatedDefiniteGridSpan(oppositeLine, oppositeLine + 1);
        },
        [&](const computed::GridPosition::Span &spanPosition) -> GridSpan
        {
          if (spanPosition.Name.Value != null)
          {
            // span 2 'c' -> we need to find the appropriate grid line before / after our opposite position.
            return ResolveNamedGridLinePositionAgainstOppositePosition(
              gridContainer, oppositeLine, spanPosition.Name, spanPosition.Position.Value, side);
          }

          // 'span 1' is contained inside a single grid track regardless of the direction.
          // That's why the CSS span value is one more than the offset we apply.
          auto positionOffset = spanPosition.Position.Value;
          if (IsStartSide(side))
          {
            return GridSpan::UntranslatedDefiniteGridSpan(oppositeLine - positionOffset, oppositeLine);
          }
          return GridSpan::UntranslatedDefiniteGridSpan(oppositeLine, oppositeLine + positionOffset);
        },
        [&](const computed::GridPosition::Explicit &) -> GridSpan
        {
          krys_debug_assert(false);
          return GridSpan::IndefiniteGridSpan();
        },
        [&](const CustomIdentifier &) -> GridSpan
        {
          krys_debug_assert(false);
          return GridSpan::IndefiniteGridSpan();
        });
    }

    KRYS_NODISCARD int ResolveGridPositionFromStyle(const GridPlacementContainer &gridContainer,
                                                    const computed::GridPosition &position,
                                                    GridPositionSide side) noexcept
    {
      return position.SwitchOn(
        [&](const computed::GridPosition::Explicit &explicitPosition) -> int
        {
          krys_debug_assert(explicitPosition.Position.Value != 0);

          if (explicitPosition.Name.Value != null)
          {
            return ResolveNamedGridLinePositionFromStyle(gridContainer, explicitPosition.Name,
                                                         explicitPosition.Position.Value, side);
          }

          // Handle <integer> explicit position.
          if (explicitPosition.Position.Value > 0)
          {
            return explicitPosition.Position.Value - 1;
          }

          auto resolvedPosition = static_cast<uint32>(std::abs(explicitPosition.Position.Value) - 1);
          uint32 endOfTrack = ExplicitGridSizeForSide(gridContainer, side);

          return static_cast<int>(endOfTrack) - static_cast<int>(resolvedPosition);
        },
        [&](const CustomIdentifier &namedGridAreaPosition) -> int
        {
          // First attempt to match the grid area's edge to a named grid area: if there is a named line with
          // the name
          // ''<custom-ident>-start (for grid-*-start) / <custom-ident>-end'' (for grid-*-end), contributes
          // the first such line to the grid item's placement.
          auto namedGridLine = NameOf(namedGridAreaPosition);
          krys_debug_assert(!namedGridLine.empty());

          NamedLineCollection implicitLines(gridContainer, namedGridLine, side, true);
          if (implicitLines.HasNamedLines())
          {
            return implicitLines.FirstPosition();
          }

          // Otherwise, if there is a named line with the specified name, contributes the first such line to
          // the grid item's placement.
          NamedLineCollection explicitLines(gridContainer, namedGridLine, side);
          if (explicitLines.HasNamedLines())
          {
            return explicitLines.FirstPosition();
          }

          // If none of the above works specs mandate to assume that all the lines in the implicit grid have
          // this name.
          return static_cast<int>(ExplicitGridSizeForSide(gridContainer, side)) + 1;
        },
        [&](const keywords::Auto &) -> int
        {
          // 'auto' depends on the opposite position for resolution (e.g. `grid-row: auto / 1`).
          krys_debug_assert(false);
          return 0;
        },
        [&](const computed::GridPosition::Span &) -> int
        {
          // `span` depends on the opposite position for resolution (e.g. `grid-column: span 3 / "myHeader"`).
          krys_debug_assert(false);
          return 0;
        });
    }
  }

  uint32 GridPositionsResolver::ExplicitGridCount(const RenderGrid &gridContainer,
                                                  GridTrackSizingDirection direction) noexcept
  {
    return ExplicitGridCount(PlacementContainerOf(gridContainer), direction);
  }

  uint32 GridPositionsResolver::ExplicitGridCount(const GridPlacementContainer &gridContainer,
                                                  GridTrackSizingDirection direction) noexcept
  {
    if (IsSubgridContainer(gridContainer, direction) && !gridContainer.Renderer)
    {
      return SpanInParentOf(gridContainer, direction).IntegerSpan();
    }
    if (IsSubgridContainer(gridContainer, direction))
    {
      const auto &subgrid = *gridContainer.Renderer;
      auto &parent = *Downcast<RenderGrid>(subgrid.Parent());
      auto flowAwareDirection =
        grid_layout_functions::FlowAwareDirectionForGridItem(parent, subgrid, direction);
      return parent.GridSpanForGridItem(subgrid, flowAwareDirection).IntegerSpan();
    }
    auto &style = *gridContainer.Style;
    return std::min<uint32>(std::max(static_cast<uint32>(style.GridTemplateList(direction).Sizes.size()
                                                         + AutoRepeatCount(gridContainer, direction)),
                                     static_cast<uint32>(style.GridTemplateAreas().Count(direction))),
                            static_cast<uint32>(computed::GridPosition::Max()));
  }

  GridPositionSide GridPositionsResolver::InitialPositionSide(GridTrackSizingDirection direction) noexcept
  {
    return direction == GridTrackSizingDirection::Columns ? GridPositionSide::ColumnStartSide
                                                          : GridPositionSide::RowStartSide;
  }

  GridPositionSide GridPositionsResolver::FinalPositionSide(GridTrackSizingDirection direction) noexcept
  {
    return direction == GridTrackSizingDirection::Columns ? GridPositionSide::ColumnEndSide
                                                          : GridPositionSide::RowEndSide;
  }

  uint32 GridPositionsResolver::SpanSizeForAutoPlacedItem(const RenderBox &gridItem,
                                                          GridTrackSizingDirection direction) noexcept
  {
    return SpanSizeForAutoPlacedItem(gridItem.Style(), RenderSubgridAxis(gridItem, direction), direction);
  }

  uint32 GridPositionsResolver::SpanSizeForAutoPlacedItem(const ComputedStyle &gridItemStyle,
                                                          Maybe<GridTrackSizingDirection> gridItemSubgridAxis,
                                                          GridTrackSizingDirection direction) noexcept
  {
    auto [initialPosition, finalPosition] =
      AdjustGridPositionsFromStyle(gridItemStyle, gridItemSubgridAxis, direction);

    // This method will only be used when both positions need to be resolved against the opposite one.
    krys_debug_assert(initialPosition.ShouldBeResolvedAgainstOppositePosition()
                      && finalPosition.ShouldBeResolvedAgainstOppositePosition());

    if (initialPosition.IsAuto() && finalPosition.IsAuto())
    {
      return 1;
    }

    auto &position = initialPosition.IsSpan() ? initialPosition : finalPosition;
    krys_debug_assert(position.IsSpan());

    krys_debug_assert(position.SpanPosition());
    return static_cast<uint32>(position.SpanPosition());
  }

  GridSpan GridPositionsResolver::ResolveGridPositionsFromStyle(const RenderGrid &gridContainer,
                                                                const RenderBox &gridItem,
                                                                GridTrackSizingDirection direction) noexcept
  {
    return ResolveGridPositionsFromStyle(PlacementContainerOf(gridContainer), gridItem.Style(),
                                         RenderSubgridAxis(gridItem, direction), direction);
  }

  GridSpan GridPositionsResolver::ResolveGridPositionsFromStyle(
    const GridPlacementContainer &gridContainer, const ComputedStyle &gridItemStyle,
    Maybe<GridTrackSizingDirection> gridItemSubgridAxis, GridTrackSizingDirection direction) noexcept
  {
    auto [initialPosition, finalPosition] =
      AdjustGridPositionsFromStyle(gridItemStyle, gridItemSubgridAxis, direction);

    auto initialSide = InitialPositionSide(direction);
    auto finalSide = FinalPositionSide(direction);

    // We can't get our grid positions without running the auto placement algorithm.
    if (initialPosition.ShouldBeResolvedAgainstOppositePosition()
        && finalPosition.ShouldBeResolvedAgainstOppositePosition())
    {
      return GridSpan::IndefiniteGridSpan();
    }

    if (initialPosition.ShouldBeResolvedAgainstOppositePosition())
    {
      // Infer the position from the final position ('auto / 1' or 'span 2 / 3' case).
      auto endLine = ResolveGridPositionFromStyle(gridContainer, finalPosition, finalSide);
      return ResolveGridPositionAgainstOppositePosition(gridContainer, endLine, initialPosition, initialSide);
    }

    if (finalPosition.ShouldBeResolvedAgainstOppositePosition())
    {
      // Infer our position from the initial position ('1 / auto' or '3 / span 2' case).
      auto startLine = ResolveGridPositionFromStyle(gridContainer, initialPosition, initialSide);
      return ResolveGridPositionAgainstOppositePosition(gridContainer, startLine, finalPosition, finalSide);
    }

    int startLine = ResolveGridPositionFromStyle(gridContainer, initialPosition, initialSide);
    int endLine = ResolveGridPositionFromStyle(gridContainer, finalPosition, finalSide);

    if (startLine > endLine)
    {
      std::swap(startLine, endLine);
    }
    else if (startLine == endLine)
    {
      endLine = startLine + 1;
    }

    return GridSpan::UntranslatedDefiniteGridSpan(startLine, std::max(startLine, endLine));
  }
}
