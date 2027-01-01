#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Block/BlockLayoutState.hpp"
#include "Krystal.Web/BoxLayout/Columns/ColumnFlow.hpp"
#include "Krystal.Web/BoxLayout/Columns/ColumnFragments.hpp"
#include "Krystal.Web/BoxLayout/Floats/PlacedFloats.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"

#include <algorithm>
#include <cstddef>
#include <ranges>

namespace krys::web::layout
{
  /// @brief A multi-column container whose flow is being laid out.
  struct BlockLayoutColumns
  {
    const ElementBox *Container {nullptr};

    /// @brief Where the flow starts: the container's content box's top, from its border box's.
    LayoutUnit ContentTop;

    LayoutUnit ColumnWidth;
    LayoutUnit ColumnGap;

    /// @brief The spanner before each column set, if one is.
    List<const ElementBox *> Spanners;

    ColumnFlow Flow;

    /// @brief Where the flow's layout has put what's in it.
    ColumnPlacements Placements {};

    /// @brief How many layouts balancing has taken before this one, and whether it takes another.
    uint32 PassCount {0};
    bool NeedsAnotherPass {false};

    /// @brief The columns the container is itself in, if they can break it, and how much room what comes
    /// first in each of its column sets needs in one of those, if it was more than there was.
    BlockLayoutColumns *Outer {nullptr};
    List<LayoutUnit> NeededRoom {};

    /// @brief Whether the container's auto scrollbars changed, which takes laying it out afresh.
    bool ScrollbarsChanged {false};

    /// @brief The floats, flex and grid items and table cells and captions whose content is being laid out
    /// in the flow, most of them parallel to what's around them, each in the one before.
    List<const Box *> ParallelBoxes {};

    /// @brief Where the border boxes of the absolutely positioned boxes, and the spanners of columns in the
    /// flow, whose content is being laid out in it start.
    HashMap<const Box *, LayoutUnit> DetachedTops {};
  };

  /// @brief The lines of a block container as they come to a column flow, each once it's laid out. How many
  /// come after one, which `widows` goes by, is only known at their end, when they come to the flow again
  /// as they first did.
  /// @see https://drafts.csswg.org/css-break-3/#widows-orphans
  class BlockLayoutColumnLines
  {
  private:
    /// @brief A line where it was laid out, which may not have been where it went.
    struct Attempt
    {
      size_t Index {0};
      LayoutUnit Offset;
      LayoutUnit Height;
      bool IsBelowFloats {false};
      LayoutUnit LessRoomBefore;
    };

    /// @brief A float that a line met, which only counts once the line has been placed.
    struct NewFloat
    {
      const Box *FloatBox {nullptr};
      ColumnFlow::FloatExtent Extent;
    };

    ColumnFlow &_flow;
    const PlacedFloats &_placedFloats;

    /// @brief Whether the first line of each column has its start trimmed, and the last its end.
    bool _trimsStarts {false};
    bool _trimsEnds {false};

    /// @brief Where a line that only has room in its column with its end trimmed is.
    Maybe<LayoutUnit> _trimmedEnd {};
    LayoutUnit _untrimmedHeight;

    /// @brief The last line laid out trimmed only to see how much that takes off it, for balancing, and
    /// whether it's being laid out like that.
    Maybe<LayoutUnit> _measured {};
    bool _isMeasuring {false};

    /// @brief How much is trimmed off the last line of a column, and how much more of it than of the first
    /// line of the next: how much less room the lines after a break need before it.
    LayoutUnit _endTrim;
    LayoutUnit _lessRoomBefore;

    /// @brief Where the block container's border box starts in the flow.
    LayoutUnit _top;

    size_t _orphans;
    size_t _widows;

    /// @brief Where the flow was before the lines, and whether a block came right before them.
    ColumnFlow::Position _start;
    bool _areAfterBlock {false};

    List<Attempt> _attempts;
    List<NewFloat> _newFloats;
    List<ColumnFlow::FloatExtent> _floats;
    size_t _lineCount {0};

    /// @brief The first line in the column they've got to, and in the one before it if they started there.
    size_t _firstInColumn {0};
    size_t _firstInColumnBefore {0};

    /// @brief The column that each line, on either side of the blocks between them, went to.
    List<ColumnFlow::Column> _columns;

  public:
    BlockLayoutColumnLines(ColumnFlow &flow, const PlacedFloats &placedFloats, LayoutUnit top,
                           const css::ComputedStyle &style) noexcept
        : _flow(flow), _placedFloats(placedFloats), _top(top), _orphans(style.Orphans().Value),
          _widows(style.Widows().Value)
    {
      Begin(false);
    }

    /// @brief Starts lines that have no block between them, but for one before the first if
    /// @p areAfterBlock.
    void Begin(bool areAfterBlock) noexcept
    {
      _start = _flow.CurrentPosition();
      _areAfterBlock = areAfterBlock;
      _attempts.clear();
      _floats.clear();
      _lineCount = 0;
      _firstInColumn = 0;
      _firstInColumnBefore = 0;
    }

    /// @brief Adds @p floatBox, which the line being laid out has met and which reaches as far as
    /// @p extent, or replaces where it was before.
    void AddFloat(const Box &floatBox, const ColumnFlow::FloatExtent &extent) noexcept
    {
      std::erase_if(_newFloats, [&](const NewFloat &added) { return added.FloatBox == &floatBox; });
      _newFloats.push_back({&floatBox, extent});
    }

    /// @brief Has the first line of each column after the first trimmed at its start, if @p starts, and the
    /// last at its end, if @p ends.
    void TrimColumns(bool starts, bool ends) noexcept
    {
      _trimsStarts = starts;
      _trimsEnds = ends;
    }

    /// @brief Whether a line at @p top in the block container's border box has its start trimmed.
    KRYS_NODISCARD bool TrimsStartAt(LayoutUnit top) const noexcept
    {
      return _trimsStarts && (_isMeasuring || _flow.IsFirstLineOfLaterColumn(_flow.Continue(_top + top)));
    }

    /// @brief Whether a line at @p top in the block container's border box has its end trimmed.
    KRYS_NODISCARD bool TrimsEndAt(LayoutUnit top) const noexcept
    {
      return _trimmedEnd == top || (_isMeasuring && _trimsEnds);
    }

    /// @brief Finds where @p line goes, from the top of the block container's border box, as laid out
    /// there, or null for it to be laid out there again, trimmed.
    KRYS_NODISCARD Maybe<LayoutUnit> Place(const BlockLayoutState::LineExtent &line) noexcept
    {
      if (auto isMeasured = _measured == line.Top; (_trimsStarts || _trimsEnds) && line.HasContent
                                                   && (_isMeasuring || !isMeasured)
                                                   && !_flow.HasColumnHeightAt(_top + line.Top))
      {
        _isMeasuring = !isMeasured;
        if (isMeasured)
        {
          _lessRoomBefore = _untrimmedHeight - line.Height;
        }
        else
        {
          _untrimmedHeight = line.Height;
        }
        _measured = line.Top;
        _newFloats.clear();
        return null;
      }
      // A line that only fits in its column trimmed is the last in it.
      // @see https://drafts.csswg.org/css-inline-3/#text-box-trim
      if (auto offset = _top + line.Top; _trimsEnds && line.HasContent && _trimmedEnd != line.Top
                                         && !_flow.IsRestarting() && _flow.Continue(offset) == offset
                                         && !_flow.IsAtColumnTop(offset)
                                         && offset + line.Height > _flow.EndOfColumnAt(offset))
      {
        _trimmedEnd = line.Top;
        _untrimmedHeight = line.Height;
        _newFloats.clear();
        return null;
      }
      auto top = line.HasContent ? PlaceContent(line) : line.Top;
      if (top == line.Top)
      {
        TakeNewFloats();
      }
      _newFloats.clear();
      return top;
    }

    KRYS_NODISCARD const List<ColumnFlow::Column> &Columns() const noexcept
    {
      return _columns;
    }

    /// @brief Ends them; whether there were any.
    bool End() noexcept
    {
      TakeNewFloats();
      _newFloats.clear();
      if (_widows > 1 && !_attempts.empty() && !_flow.IsRestarting())
      {
        auto lineCount = _lineCount;
        _firstInColumn = 0;
        _firstInColumnBefore = 0;
        _flow.GoBackTo(_start);
        for (const auto &attempt : _attempts)
        {
          (void)Take(attempt, lineCount);
          if (_flow.IsRestarting())
          {
            break;
          }
        }
        for (const auto &extent : _floats)
        {
          _flow.TakeFloat(extent);
        }
      }
      return !_attempts.empty();
    }

  private:
    /// @brief Takes the floats met since the last line that have been placed into the flow.
    void TakeNewFloats() noexcept
    {
      for (const auto &added : _newFloats)
      {
        if (std::ranges::any_of(_placedFloats.GetList(),
                                [&](const auto &item) { return item.LayoutBox() == added.FloatBox; }))
        {
          _flow.TakeFloat(added.Extent);
          _floats.push_back(added.Extent);
        }
      }
    }

    KRYS_NODISCARD LayoutUnit PlaceContent(const BlockLayoutState::LineExtent &line) noexcept
    {
      // The margin above it ends with its column.
      auto offset = _top + line.Top;
      if (auto top = _flow.EndOfMargin(offset - line.MarginBefore, offset); top < offset)
      {
        return top - _top;
      }
      if (_trimmedEnd == line.Top)
      {
        _endTrim = _untrimmedHeight - line.Height;
      }
      else if (_trimmedEnd && _trimsEnds)
      {
        // It's in the next column now, with its start trimmed if that has it so.
        _lessRoomBefore = _endTrim - (TrimsStartAt(line.Top) ? _untrimmedHeight - line.Height : 0_lu);
        _trimmedEnd = null;
      }

      auto attempt = Attempt {_lineCount, offset, line.Height, line.IsBelowFloats, _lessRoomBefore};
      _attempts.push_back(attempt);
      auto placed = Take(attempt, null);
      if (placed == offset)
      {
        _columns.push_back(_flow.CurrentColumn());
      }
      return placed - _top;
    }

    LayoutUnit Take(const Attempt &attempt, Maybe<size_t> lineCount) noexcept
    {
      // The column before has lines enough already for the first of this one to go back there alone.
      auto offset =
        _flow.TryPlace(attempt.Offset, attempt.Height, AppealBefore(attempt, lineCount, _firstInColumn),
                       AppealBefore(attempt, lineCount, _firstInColumnBefore), attempt.LessRoomBefore);
      if (offset == attempt.Offset)
      {
        _lineCount = attempt.Index + 1;
        _flow.TakeLine();
        if (_flow.StartsColumn(offset))
        {
          _firstInColumnBefore = _firstInColumn;
          _firstInColumn = attempt.Index;
        }
      }
      return offset;
    }

    /// @brief How well the flow breaks before the line of @p attempt, of @p lineCount, or of any number if
    /// that's null, in a column whose first is at @p firstInColumn.
    KRYS_NODISCARD BreakAppeal AppealBefore(const Attempt &attempt, Maybe<size_t> lineCount,
                                            size_t firstInColumn) const noexcept
    {
      auto index = attempt.Index;
      if (!index)
      {
        // Columns can break in the gap that floats leave above it.
        // @see https://drafts.csswg.org/css-break-3/#possible-breaks
        return _areAfterBlock || attempt.IsBelowFloats ? BreakAppeal::Allowed : BreakAppeal::LastResort;
      }
      auto linesBefore = index - firstInColumn;
      if (linesBefore >= _orphans && (!lineCount || index + _widows <= *lineCount))
      {
        return BreakAppeal::Allowed;
      }
      // With enough lines before it but too few after it, `widows` has it come sooner, as far as `orphans`
      // allows.
      auto last =
        lineCount ? std::max(*lineCount - std::min(_widows, *lineCount), firstInColumn + _orphans) : index;

      auto isLateEnough = linesBefore >= (firstInColumn ? std::max(_orphans, _widows) : _orphans);
      return index > last && isLateEnough ? BreakAppeal::LastResort : BreakAppeal::TooFewLines;
    }
  };
}
