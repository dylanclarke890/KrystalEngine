/*
 * Copyright (C) 2014-2016 Igalia S.L.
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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"

namespace krys::web
{
  class GridSpan;
  class RenderBox;
  class RenderGrid;
}

namespace krys::web::css
{
  class ComputedStyle;
  enum class GridPositionSide : uint8;
  enum class GridTrackSizingDirection : bool;

  /// @brief What placing items in a grid container needs of it: its style, how many tracks its auto
  /// repeat()s give each axis, and if it's a render tree grid, the grid, which a subgrid inherits from.
  /// Outside the render tree, it says which axis it lays out by masonry, if any, and a subgrid which axes
  /// it's a subgrid in, and gives its parent grid's and its area's lines in it, along its own axes.
  struct GridPlacementContainer
  {
    const ComputedStyle *Style {nullptr};
    uint32 AutoRepeatRows {0};
    uint32 AutoRepeatColumns {0};
    const RenderGrid *Renderer {nullptr};
    bool MasonryRows {false};
    bool MasonryColumns {false};
    const GridPlacementContainer *Parent {nullptr};
    bool SubgridRows {false};
    bool SubgridColumns {false};
    uint32 RowStartInParent {0};
    uint32 RowEndInParent {0};
    uint32 ColumnStartInParent {0};
    uint32 ColumnEndInParent {0};

    friend bool operator==(const GridPlacementContainer &, const GridPlacementContainer &) noexcept = default;
  };

  /// @brief Whether a grid's tracks in @p direction run from the right or bottom in @p writingMode.
  KRYS_NODISCARD bool GridTracksRunBackwards(WritingMode writingMode,
                                             GridTrackSizingDirection direction) noexcept;

  /// @brief The axis of a grid in @p writingMode that runs along the @p direction one of a grid in
  /// @p otherWritingMode.
  KRYS_NODISCARD GridTrackSizingDirection GridDirectionAlong(WritingMode writingMode,
                                                             WritingMode otherWritingMode,
                                                             GridTrackSizingDirection direction) noexcept;

  /// @brief Resolves grid items' positions from their style.
  class GridPositionsResolver
  {
  public:
    KRYS_NODISCARD static GridPositionSide InitialPositionSide(GridTrackSizingDirection direction) noexcept;

    KRYS_NODISCARD static GridPositionSide FinalPositionSide(GridTrackSizingDirection direction) noexcept;

    KRYS_NODISCARD static uint32 SpanSizeForAutoPlacedItem(const RenderBox &gridItem,
                                                           GridTrackSizingDirection direction) noexcept;

    /// @brief The span in @p direction of an auto-placed item with style @p gridItemStyle, which is a subgrid
    /// there in its own @p gridItemSubgridAxis, if any.
    KRYS_NODISCARD static uint32
      SpanSizeForAutoPlacedItem(const ComputedStyle &gridItemStyle,
                                Maybe<GridTrackSizingDirection> gridItemSubgridAxis,
                                GridTrackSizingDirection direction) noexcept;

    KRYS_NODISCARD static GridSpan ResolveGridPositionsFromStyle(const RenderGrid &gridContainer,
                                                                 const RenderBox &gridItem,
                                                                 GridTrackSizingDirection direction) noexcept;

    /// @brief The lines an item with style @p gridItemStyle, which is a subgrid in
    /// @p direction in its own @p gridItemSubgridAxis, if any, is placed between in @p gridContainer,
    /// untranslated, or indefinite if it's auto-placed.
    KRYS_NODISCARD static GridSpan ResolveGridPositionsFromStyle(
      const GridPlacementContainer &gridContainer, const ComputedStyle &gridItemStyle,
      Maybe<GridTrackSizingDirection> gridItemSubgridAxis, GridTrackSizingDirection direction) noexcept;

    KRYS_NODISCARD static uint32 ExplicitGridCount(const RenderGrid &gridContainer,
                                                   GridTrackSizingDirection direction) noexcept;

    /// @brief How many tracks @p gridContainer's explicit grid has in @p direction.
    KRYS_NODISCARD static uint32 ExplicitGridCount(const GridPlacementContainer &gridContainer,
                                                   GridTrackSizingDirection direction) noexcept;
  };
}
