#include "Krystal.Web/Layout/FormattingContexts/Block/ColumnFlow.hpp"

#include "Krystal.Core/Assert.hpp"

#include <algorithm>
#include <limits>
#include <ranges>
#include <utility>

namespace krys::web::layout
{
  namespace
  {
    /// @brief How high a column that nothing limits may get.
    constexpr LayoutUnit MaximumColumnHeight = LayoutUnit::Max() / 2;

    /// @brief How high columns starting @p top down a content box @p height high may be.
    KRYS_NODISCARD LayoutUnit ColumnHeightBelow(LayoutUnit top, LayoutUnit height) noexcept
    {
      return std::max(height - top, 1_lu);
    }
  }

  uint32 ColumnFlow::Set::ColumnCount() const noexcept
  {
    if (ColumnHeight <= 0)
    {
      return ColumnsBeforeLastRow() + 1;
    }
    auto last = FlowBottom > FlowTop ? ColumnAt(FlowBottom - LayoutUnit::FromRawValue(1)).Index + 1 : 0;
    return std::max(last, ColumnAt(LastColumnTop).Index + 1);
  }

  ColumnFlow::ColumnPlace ColumnFlow::Set::ColumnAt(LayoutUnit offset) const noexcept
  {
    auto above = std::max(offset - FlowTop, 0_lu);
    auto place = ColumnPlace {0, FlowTop, ColumnHeight, Top};
    auto moveTo = [&](LayoutUnit height)
    {
      auto index = height ? above.RawValue() / height.RawValue() : 0;
      place.Index += static_cast<uint32>(index);
      place.FlowTop += height * index;
    };
    for (const auto &row : FullRows)
    {
      auto rowHeight = row.ColumnHeight * static_cast<int32>(ColumnsPerRow);
      if (above < rowHeight)
      {
        place.Height = row.ColumnHeight;
        place.RowTop = row.Top;
        moveTo(row.ColumnHeight);
        return place;
      }
      above -= rowHeight;
      place.Index += ColumnsPerRow;
      place.FlowTop += rowHeight;
    }
    moveTo(ColumnHeight);
    return place;
  }

  ColumnFlow::ColumnPlace ColumnFlow::Set::ColumnByIndex(uint32 index) const noexcept
  {
    auto place = ColumnPlace {index, FlowTop, ColumnHeight, Top};
    for (const auto &row : FullRows)
    {
      if (index < ColumnsPerRow)
      {
        place.Height = row.ColumnHeight;
        place.RowTop = row.Top;
        break;
      }
      index -= ColumnsPerRow;
      place.FlowTop += row.ColumnHeight * static_cast<int32>(ColumnsPerRow);
    }
    place.FlowTop += place.Height * static_cast<int32>(index);
    return place;
  }

  ColumnFlow::ColumnFlow(uint32 columnCount, size_t setCount, LayoutUnit availableHeight,
                         Maybe<LayoutUnit> maximumHeight, bool isBalanced, RoomBelow roomBelow) noexcept
      : _columnCount(columnCount), _availableHeight(availableHeight), _maximumHeight(maximumHeight),
        _isBalanced(isBalanced), _sets(setCount), _balances(setCount)
  {
    for (size_t index = 0; index < setCount; ++index)
    {
      _sets[index].ColumnsPerRow = columnCount;
      PlaceSet(index, 0_lu);
    }
    // It's only known where the container is once its content is laid out.
    _roomBelow = krys::move(roomBelow);
  }

  void ColumnFlow::BeginPass() noexcept
  {
    for (size_t index = 0; index < _sets.size(); ++index)
    {
      auto &set = _sets[index];
      auto &balance = _balances[index];
      // The columns before a spanner are balanced whatever `column-fill` says.
      // @see https://drafts.csswg.org/css-multicol-1/#cf
      // Those in another container's column fill that, if they aren't balanced.
      balance.IsNeeded = _isBalanced || (!_availableHeight && !_maximumHeight && !balance.IsLimitedByRoom)
                         || index + 1 < _sets.size();
      if (!balance.IsNeeded)
      {
        set.ColumnHeight = balance.MaximumHeight;
      }
      balance.Shortage = null;
      balance.HasPoorBreak = false;
      balance.Runs.clear();
      balance.FloatBreaks = 0;
      set.FlowTop = 0_lu;
      set.FlowBottom = MaximumColumnHeight;
      set.LastColumnTop = 0_lu;
    }
    _position = {};
    _breakPoints.clear();
    _breaks.clear();
    _overflows.clear();
    _outOfFlows.clear();
    _lastOutOfFlowSet = 0;
  }

  bool ColumnFlow::EndPass() noexcept
  {
    auto hasChanged = false;
    for (size_t index = 0; index < _sets.size(); ++index)
    {
      auto &set = _sets[index];
      auto &balance = _balances[index];
      auto height = set.ColumnHeight;
      auto columnCount = set.ColumnCount();
      auto laidOutColumnCount = columnCount;
      for (const auto &outOfFlow : _outOfFlows)
      {
        if (outOfFlow.Set != index)
        {
          continue;
        }
        if (!outOfFlow.IsWithinSet)
        {
          if (height && outOfFlow.Bottom > set.FlowTop)
          {
            auto last = set.ColumnAt(outOfFlow.Bottom - LayoutUnit::FromRawValue(1));
            laidOutColumnCount = std::max(laidOutColumnCount, last.Index + 1);
          }
          continue;
        }
        if (!height)
        {
          auto &bottom = balance.Runs.back().Bottom;
          bottom = std::max(bottom, outOfFlow.Bottom);
          balance.MinimumHeight = std::max(balance.MinimumHeight, outOfFlow.MinimumHeight);
          continue;
        }
        if (outOfFlow.Bottom > set.FlowTop)
        {
          auto last = set.ColumnAt(outOfFlow.Bottom - LayoutUnit::FromRawValue(1));
          columnCount = std::max(columnCount, last.Index + 1);
        }
        if (outOfFlow.Shortage)
        {
          balance.Shortage = std::min(*outOfFlow.Shortage, balance.Shortage.value_or(*outOfFlow.Shortage));
        }
      }
      set.LaidOutColumnCount = std::max(columnCount, laidOutColumnCount);
      if (balance.IsNeeded && !height)
      {
        height = FirstBalancedHeight(set, balance);
      }
      else if (balance.IsNeeded && (balance.HasPoorBreak || columnCount > MostColumns(set, balance)))
      {
        height += balance.Shortage.value_or(0_lu);
      }
      height = balance.IsNeeded || !balance.IsLimitedByRoom ? std::min(height, balance.MaximumHeight)
                                                            : balance.MaximumHeight;
      if (height != set.ColumnHeight)
      {
        hasChanged = true;
        set.ColumnHeight = height;
      }
      // Absolutely positioned boxes go on beside the columns there are, rather than in another row.
      else if (balance.IsLimitedByRoom && set.ColumnCount() > set.ColumnsBeforeLastRow() + set.ColumnsPerRow)
      {
        AddRow(index);
        hasChanged = true;
      }
    }
    return hasChanged;
  }

  void ColumnFlow::AddRow(size_t index) noexcept
  {
    auto &set = _sets[index];
    auto &balance = _balances[index];
    auto room = _roomBelow(set.Top).value_or(set.ColumnHeight);
    set.FullRows.push_back({set.Top, set.ColumnHeight});
    set.Top += room;
    LimitLastRow(index);
    set.ColumnHeight = balance.IsNeeded ? 0_lu : balance.MaximumHeight;
  }

  void ColumnFlow::LimitLastRow(size_t index) noexcept
  {
    auto top = _sets[index].Top;
    auto &balance = _balances[index];
    auto height = _availableHeight ? _availableHeight : MaximumColumnHeight;
    balance.MaximumHeight = ColumnHeightBelow(top, std::min(height, _maximumHeight.value_or(height)));
    auto room = _roomBelow ? _roomBelow(top) : null;
    balance.IsLimitedByRoom = room && *room < balance.MaximumHeight;
    if (balance.IsLimitedByRoom)
    {
      balance.MaximumHeight = std::max(*room, 1_lu);
    }
  }

  LayoutUnit ColumnFlow::LastRowHeight(size_t index) const noexcept
  {
    const auto &set = _sets[index];
    const auto &balance = _balances[index];
    if (balance.IsNeeded || _availableHeight)
    {
      return set.ColumnHeight;
    }
    auto rowTop = set.ColumnByIndex(set.ColumnsBeforeLastRow()).FlowTop;
    return std::clamp(set.FlowBottom - rowTop, 0_lu, set.ColumnHeight);
  }

  Maybe<LayoutUnit> ColumnFlow::NeededByFirstColumn(size_t index) const noexcept
  {
    const auto &set = _sets[index];
    auto first = set.ColumnByIndex(0);
    // More than there is, if something breaks badly for want of it.
    auto needed =
      _balances[index].IsFirstRowPoor ? Maybe<LayoutUnit>(first.Height + LayoutUnit::FromRawValue(1)) : null;
    for (const auto &overflow : _overflows)
    {
      if (first.Height && overflow.ColumnBottom == first.FlowTop + first.Height)
      {
        needed = std::max(needed.value_or(0_lu), overflow.Bottom - first.FlowTop);
      }
    }
    return needed;
  }

  LayoutUnit ColumnFlow::BeginSet(size_t index, LayoutUnit offset) noexcept
  {
    if (IsRestarting())
    {
      return offset;
    }
    offset = std::max({offset, _position._lowestBottom, _position._lowestFloatBottom});
    if (index)
    {
      EndSet(offset);
    }
    _sets[index].FlowTop = offset;
    _sets[index].FlowBottom = MaximumColumnHeight;
    _balances[index].Runs.clear();
    _position._set = index;
    _position._unbrokenTop = offset;
    _position._minimumHeight = 0_lu;
    _position._shortage = null;
    _position._hasPoorBreak = false;
    _position._isFirstRowPoor = false;
    _position._lowestBottom = offset;
    _position._lowestFloatBottom = offset;
    _position._floatBreaks = 0;
    _position._brokenFloatBottom = offset;
    _position._earlierFloatBreaks = 0;
    _position._lastColumnTop = offset;
    return EnterColumnAfterForcedBreak(offset);
  }

  void ColumnFlow::EndFlow(LayoutUnit offset) noexcept
  {
    EndSet(std::max({offset, _position._lowestBottom, _position._lowestFloatBottom}));
  }

  void ColumnFlow::PlaceSet(size_t index, LayoutUnit top) noexcept
  {
    auto &set = _sets[index];
    if (set.ColumnByIndex(0).RowTop != top)
    {
      set.FullRows.clear();
      set.Top = top;
      // It's balanced afresh there.
      set.ColumnHeight = _roomBelow ? 0_lu : set.ColumnHeight;
    }
    LimitLastRow(index);
  }

  LayoutUnit ColumnFlow::TryPlace(LayoutUnit offset, LayoutUnit height, BreakAppeal appeal,
                                  Maybe<BreakAppeal> appealInColumnBefore, LayoutUnit lessRoomBefore) noexcept
  {
    if (IsRestarting())
    {
      return offset;
    }
    if (auto next = Continue(offset); next != offset)
    {
      return next;
    }

    auto columnTop = ColumnTopFor(offset);
    auto columnBottom = ColumnBottomFrom(columnTop);
    if (columnTop > _position._columnTop)
    {
      if (offset == columnTop)
      {
        // What came before filled its column. Something with no height still fits at the end of that, unless
        // it overflowed it.
        if (!height && !_position._hasOverflowed)
        {
          _position._isColumnEmpty = false;
          AddBreakPoint(offset, appeal);
          return offset;
        }
        // The break comes here by itself, unless there's a better place for it.
        if (FindsBetterBreak(appeal, height, offset))
        {
          return offset;
        }
      }
      EnterColumn(columnTop, 0_lu);
      if (auto start = ColumnStart(columnTop); start > offset)
      {
        return start;
      }
    }

    if (columnBottom == columnTop)
    {
      // Balancing goes by how high what has no good place to break in it is, with the margin above what's
      // first.
      auto isFirst = std::exchange(_position._isColumnEmpty, false);
      if (appeal == BreakAppeal::Allowed && _avoidedBreaks.empty() && !isFirst)
      {
        _position._unbrokenTop = offset;
      }
      if (height || isFirst)
      {
        // On its own in a column, it counts with its whole height, as in Chrome.
        auto less = offset > _position._unbrokenTop ? lessRoomBefore : 0_lu;
        _position._minimumHeight =
          std::max(_position._minimumHeight, offset + height - less - _position._unbrokenTop);
      }
      ReachTo(offset + height);
      return offset;
    }

    // Where only cloned decorations are above it, there's no more room for it in the next column.
    auto contentStart = FirstContentTop(columnTop);
    if (offset > contentStart)
    {
      auto known = std::ranges::lower_bound(_breaks, _position._nextBreakPoint, {}, &Break::Index);
      if (known != _breaks.end() && known->Index == _position._nextBreakPoint && known->Offset == offset)
      {
        RecordBreak(known->Appeal);
        // The smallest there is only says that something has to be higher, not by how much.
        if (known->Shortage > LayoutUnit::FromRawValue(1))
        {
          RecordShortage(known->Shortage);
        }
        AddBreakPoint(offset, appeal);
        return EnterColumn(NextColumnTop(columnTop), columnBottom - offset);
      }
    }
    else
    {
      // Nothing comes before it in its column, so it stays there, even if it's higher than that.
      _position._isColumnEmpty = false;
      ExtendFirstRun(offset, offset + height - lessRoomBefore, appeal);
      ReachTo(std::min(offset + height, columnBottom));
      if (auto shortage = offset + height - columnBottom; shortage > 0)
      {
        RecordShortage(shortage);
        AddOverflow(columnTop, offset + height);
        _position._hasOverflowed = true;
      }
      return offset;
    }

    // With only a margin above it, after a forced break, it's no good to break again.
    if (std::exchange(_position._isColumnEmpty, false) && !_position._hasFloat)
    {
      appeal = BreakAppeal::LastResort;
    }
    if (offset + height > columnBottom)
    {
      if (FindsBetterBreak(appeal, offset + height - columnBottom))
      {
        return offset;
      }
      if (appeal == BreakAppeal::LastResort && IsConfined())
      {
        // It's first in a box that ends in this column, and stays there with it.
        ReachTo(columnBottom);
        RecordShortage(offset + height - columnBottom);
        AddOverflow(columnTop, offset + height);
        _position._hasOverflowed = true;
        return offset;
      }
      return EnterColumn(NextColumnTop(columnTop), columnBottom - offset);
    }
    ExtendFirstRun(offset, offset + height - lessRoomBefore, appealInColumnBefore.value_or(appeal));
    ReachTo(offset + height);
    AddBreakPoint(offset, appeal);
    return offset;
  }

  LayoutUnit ColumnFlow::LeaveColumn(LayoutUnit offset, BreakAppeal appeal,
                                     const FloatExtent &shortOfRoom) noexcept
  {
    auto room = EndOfColumnAt(offset) - offset;
    offset = TryPlace(offset, room + LayoutUnit::FromRawValue(1), appeal);
    if (IsRestarting())
    {
      _breaks.back().Shortage = shortOfRoom._shortage.value_or(0_lu);
      return offset;
    }
    TakeShortage(shortOfRoom);
    return offset;
  }

  bool ColumnFlow::HasBreakBetterThanAvoided() const noexcept
  {
    // Those in a box that avoids breaks are no better.
    auto last = _avoidedBreaks.empty() ? _breakPoints.size() : _avoidedBreaks.front();
    for (auto index = _position._firstBreakPoint; index < last; ++index)
    {
      if (_breakPoints[index].Appeal > BreakAppeal::Avoided
          && !std::ranges::contains(_breaks, _breakPoints[index].Index, &Break::Index))
      {
        return true;
      }
    }
    return false;
  }

  void ColumnFlow::AddOverflow(LayoutUnit columnTop, LayoutUnit bottom) noexcept
  {
    // What comes next goes on from the column's end, whatever is cloned there.
    auto columnBottom = NextColumnTop(columnTop);
    _overflows.push_back({columnBottom, std::max(bottom, columnBottom)});
    _position._hasOverflowed = true;
    _position._roomAfterOverflow = std::max(columnBottom - bottom, 0_lu);
  }

  bool ColumnFlow::OverflowWithClonedSpace(LayoutUnit offset, LayoutUnit height) noexcept
  {
    if (IsRestarting())
    {
      return false;
    }
    if (_position._hasOverflowed)
    {
      return true;
    }
    auto columnTop = _position._columnTop;
    auto columnBottom = NextColumnTop(columnTop);
    if (columnBottom == columnTop || offset + height <= columnBottom || offset > columnBottom)
    {
      return false;
    }
    RecordShortage(offset + height - columnBottom);
    AddOverflow(columnTop, offset + height);
    return true;
  }

  LayoutUnit ColumnFlow::RoomAfterOverflow(LayoutUnit offset) const noexcept
  {
    return _position._hasOverflowed && offset == NextColumnTop(_position._columnTop)
             ? _position._roomAfterOverflow
             : 0_lu;
  }

  LayoutUnit ColumnFlow::Place(LayoutUnit offset, LayoutUnit height, BreakAppeal appeal) noexcept
  {
    for (;;)
    {
      auto placed = TryPlace(offset, height, appeal);
      if (placed == offset)
      {
        return offset;
      }
      offset = placed;
    }
  }

  LayoutUnit ColumnFlow::Fill(LayoutUnit top, LayoutUnit bottom, bool isWhole, LayoutUnit spaceBelow) noexcept
  {
    if (IsRestarting() || bottom <= top)
    {
      return bottom;
    }
    auto offset = Continue(top);
    bottom += offset - top;
    auto columnTop = ColumnTopFor(offset);
    auto startsColumn = offset == columnTop && columnTop > _position._columnTop;
    if (ColumnBottomFrom(columnTop) == columnTop)
    {
      if (columnTop > _position._columnTop)
      {
        EnterColumn(columnTop, 0_lu);
      }
      _position._isColumnEmpty = false;
      if (!_avoidedBreaks.empty())
      {
        _position._minimumHeight = std::max(_position._minimumHeight, bottom - _position._unbrokenTop);
      }
      else
      {
        _position._unbrokenTop = bottom;
      }
      ReachTo(bottom);
      return bottom;
    }

    auto columnEnd = startsColumn ? columnTop : ColumnBottomFrom(columnTop);
    if (bottom > columnEnd)
    {
      // What's cloned at the column's end can leave it none of the column.
      auto hasNoRoom = !_clones.empty() && offset >= columnEnd;
      // Right at the start of a box, it's that box's break point that counts.
      auto isAtBreakPoint = (startsColumn || hasNoRoom) && _breakPoints.size() > _position._firstBreakPoint
                            && _breakPoints.back().Offset == offset;
      if (FindsBetterBreak(isAtBreakPoint ? BreakAppeal::LastResort : BreakAppeal::Allowed,
                           bottom - columnEnd, startsColumn || hasNoRoom ? Maybe<LayoutUnit>(offset) : null))
      {
        return bottom;
      }
    }
    if (startsColumn)
    {
      EnterColumn(columnTop, 0_lu);
    }
    ExtendFirstRun(offset, bottom + spaceBelow, isWhole ? BreakAppeal::LastResort : BreakAppeal::Allowed);
    if (_avoidedBreaks.empty())
    {
      EndFirstRun();
    }
    if (!_clones.empty() && bottom > ColumnBottomFrom(_position._columnTop))
    {
      // It's cut by what's cloned at the end of each column and the start of the next.
      auto height = bottom - offset;
      for (offset = std::max(offset, ColumnStart(_position._columnTop));;)
      {
        auto room = std::max(ColumnBottomFrom(_position._columnTop) - offset, 0_lu);
        if (height <= room)
        {
          break;
        }
        height -= room;
        offset = EnterColumn(NextColumnTop(_position._columnTop), null);
        RecordShortage(height + spaceBelow);
      }
      _position._isColumnEmpty = false;
      _position._hasLine = true;
      ReachTo(offset + height);
      return offset + height;
    }
    // Reaching down to a column's end doesn't take it to the next.
    columnTop = ColumnTopFor(bottom);
    if (columnTop == bottom && columnTop > _position._columnTop)
    {
      columnTop = ColumnTopFor(columnTop - LayoutUnit::FromRawValue(1));
    }
    if (columnTop > _position._columnTop)
    {
      EnterColumn(columnTop, null);
      RecordShortage(bottom + spaceBelow - columnTop);
    }
    _position._isColumnEmpty = false;
    _position._hasLine = true;
    ReachTo(bottom);
    return bottom;
  }

  LayoutUnit ColumnFlow::Continue(LayoutUnit offset) const noexcept
  {
    return _position._hasOverflowed && !IsRestarting() ? NextColumnTop(_position._columnTop) : offset;
  }

  LayoutUnit ColumnFlow::ReturnTo(LayoutUnit offset) noexcept
  {
    const auto &set = CurrentSet();
    if (IsRestarting())
    {
      return offset;
    }
    offset = std::max(offset, set.FlowTop);
    if (!set.ColumnAt(offset).Height)
    {
      return offset;
    }
    // What overflows the box isn't in what holds that, nor does what comes next have the flow break in it.
    while (!_overflows.empty() && _overflows.back().ColumnBottom >= offset)
    {
      _overflows.pop_back();
    }
    while (!_breakPoints.empty() && _breakPoints.back().Offset > offset)
    {
      _breakPoints.pop_back();
    }
    auto columnTop = ColumnTopAt(set, offset);
    if (columnTop == offset && columnTop > set.FlowTop)
    {
      columnTop = ColumnTopBefore(set, columnTop);
    }
    EnterColumn(columnTop, null);
    _position._isColumnEmpty = false;
    while (_position._firstBreakPoint && _breakPoints[_position._firstBreakPoint - 1].Offset > columnTop)
    {
      --_position._firstBreakPoint;
    }
    return offset;
  }

  void ColumnFlow::ClipSince(const Position &start, LayoutUnit bottom) noexcept
  {
    if (IsRestarting() || start._set != _position._set)
    {
      return;
    }
    const auto &set = CurrentSet();
    auto columnTop = set.FlowTop;
    if (bottom > set.FlowTop)
    {
      columnTop = ColumnTopAt(set, bottom - LayoutUnit::FromRawValue(1));
    }
    _position._lowestBottom = std::min(_position._lowestBottom, std::max(start._lowestBottom, bottom));
    _position._lowestFloatBottom =
      std::min(_position._lowestFloatBottom, std::max(start._lowestFloatBottom, bottom));
    _position._lastColumnTop = std::min(_position._lastColumnTop, std::max(start._lastColumnTop, columnTop));
    auto &runs = _balances[_position._set].Runs;
    while (runs.size() > start._runCount && runs.back().Bottom > bottom)
    {
      runs.pop_back();
    }
  }

  Maybe<LayoutUnit> ColumnFlow::ForceBreak(LayoutUnit offset) noexcept
  {
    if (IsRestarting() || _position._isColumnEmpty)
    {
      return null;
    }
    offset = Continue(offset);
    auto columnHeight = CurrentSet().ColumnAt(ColumnTopFor(offset)).Height;
    if (!columnHeight)
    {
      offset = std::max(offset, _position._lowestBottom);
    }
    _balances[_position._set].Runs.push_back({offset});
    if (!columnHeight)
    {
      _position._unbrokenTop = offset;
      return EnterColumnAfterForcedBreak(offset);
    }
    // What came before may have filled its column.
    auto columnTop = ColumnTopFor(offset);
    auto endsColumn = offset == columnTop && columnTop > _position._columnTop;
    return EnterColumnAfterForcedBreak(endsColumn ? columnTop : NextColumnTop(columnTop));
  }

  LayoutUnit ColumnFlow::EndOfMargin(LayoutUnit top, LayoutUnit bottom) const noexcept
  {
    auto columnHeight = CurrentSet().ColumnAt(ColumnTopFor(top)).Height;
    if (IsRestarting() || bottom <= top || !columnHeight)
    {
      return bottom;
    }
    auto columnTop = ColumnTopFor(top);
    auto isAfterUnforcedBreak =
      columnTop > _position._columnTop || (_position._isColumnEmpty && !_position._isAfterForcedBreak);
    return top == ColumnStart(columnTop) && isAfterUnforcedBreak
             ? top
             : std::min(bottom, ColumnBottomFrom(columnTop));
  }

  bool ColumnFlow::StartsColumn(LayoutUnit offset) const noexcept
  {
    const auto &set = _sets[SetAt(offset)];
    return HasColumnHeightAt(offset) && offset > set.FlowTop
           && ColumnStart(ColumnTopAt(set, offset)) == offset;
  }

  LayoutUnit ColumnFlow::EndOfColumnAt(LayoutUnit offset) const noexcept
  {
    const auto &set = CurrentSet();
    auto column = set.ColumnAt(offset);
    return column.Height ? ColumnBottomFrom(column.FlowTop) : LayoutUnit::Max();
  }

  LayoutUnit ColumnFlow::NextColumnTopAt(LayoutUnit offset) const noexcept
  {
    return NextColumnTop(ColumnTopAt(CurrentSet(), offset));
  }

  LayoutUnit ColumnFlow::StartOfColumnAfter(LayoutUnit offset) const noexcept
  {
    auto column = CurrentSet().ColumnAt(offset);
    return column.Height ? ColumnStart(column.FlowTop + column.Height) : LayoutUnit::Max();
  }

  bool ColumnFlow::IsAtColumnTop(LayoutUnit offset) const noexcept
  {
    const auto &set = CurrentSet();
    auto column = set.ColumnAt(offset);
    return column.Height && ColumnStart(column.FlowTop) == offset;
  }

  ColumnFlow::Column ColumnFlow::CurrentColumn() const noexcept
  {
    return {_position._set, CurrentSet().ColumnAt(_position._columnTop).Index};
  }

  void ColumnFlow::BeginAvoidingBreaks() noexcept
  {
    _avoidedBreaks.push_back(_breakPoints.size());
  }

  Maybe<ColumnFlow::Confinement> ColumnFlow::BeginConfinement(bool isConfined) noexcept
  {
    auto outer = _confinement;
    if (isConfined)
    {
      _confinement = Confinement {_breakPoints.size(), ColumnBottomFrom(_position._columnTop)};
    }
    return outer;
  }

  bool ColumnFlow::IsConfined() const noexcept
  {
    return _confinement && _confinement->ColumnBottom == ColumnBottomFrom(_position._columnTop);
  }

  void ColumnFlow::EndAvoidingBreaks() noexcept
  {
    for (auto &breakPoint : _breakPoints | std::views::drop(_avoidedBreaks.back()))
    {
      breakPoint.Appeal = std::min(breakPoint.Appeal, BreakAppeal::Avoided);
    }
    _avoidedBreaks.pop_back();
  }

  ColumnFlow::FloatStart ColumnFlow::BeginFloat(LayoutUnit offset) noexcept
  {
    krys_debug_assert(!IsRestarting());
    auto start = FloatStart {};
    start._position = CurrentPosition();
    start._top = offset;
    start._breaks = std::exchange(_breaks, {});

    const auto &set = CurrentSet();
    if (set.ColumnHeight || !set.FullRows.empty())
    {
      // It may start further down than what's around it has got to, below other floats.
      auto columnTop = ColumnTopFor(offset);
      if (offset == columnTop && columnTop > _position._columnTop)
      {
        columnTop = ColumnTopBefore(set, columnTop);
      }
      _position._columnTop = columnTop;
      _position._isColumnEmpty = _position._isColumnEmpty && offset <= ColumnStart(_position._columnTop);
    }
    _position._hasOverflowed = false;
    _position._hasFloat = false;
    _position._unbrokenTop = offset;
    _position._lowestBottom = set.FlowTop;
    _position._lowestFloatBottom = set.FlowTop;
    _position._floatBreaks = 0;
    _position._brokenFloatBottom = set.FlowTop;
    _position._earlierFloatBreaks = 0;
    _position._lastColumnTop = set.FlowTop;
    _position._firstRunBottom = null;
    _position._roomBefore = 0_lu;
    _position._nextBreakPoint = 0;
    _position._firstBreakPoint = _breakPoints.size();
    _position._minimumHeight = 0_lu;
    _position._shortage = null;
    _position._hasPoorBreak = false;
    return start;
  }

  ColumnFlow::FloatExtent ColumnFlow::EndFloat(FloatStart start) noexcept
  {
    EndFirstRun();
    auto extent = FloatExtent {};
    extent._bottom = std::max(_position._lowestBottom, _position._lowestFloatBottom);
    extent._top = start._top;
    extent._lastColumnTop = _position._lastColumnTop;
    extent._forcedBreaks = _balances[_position._set].Runs.size() - start._position._runCount
                           + _position._earlierFloatBreaks + _position._floatBreaks;
    extent._minimumHeight = _position._minimumHeight;
    extent._shortage = _position._shortage;
    extent._hasPoorBreak = _position._hasPoorBreak;
    GoBackKeepingOutOfFlows(start._position);
    _breaks = krys::move(start._breaks);
    return extent;
  }

  size_t ColumnFlow::SetAt(LayoutUnit offset) const noexcept
  {
    auto index = _position._set;
    while (index && offset < _sets[index].FlowTop)
    {
      --index;
    }
    return index;
  }

  size_t ColumnFlow::SetIndexFor(LayoutUnit offset) const noexcept
  {
    auto index = _position._set;
    while (index < _lastOutOfFlowSet && offset >= _sets[index + 1].FlowTop)
    {
      ++index;
    }
    return index;
  }

  bool ColumnFlow::IsFirstLineOfLaterColumn(LayoutUnit offset) const noexcept
  {
    if (!HasColumnHeightAt(offset))
    {
      return false;
    }
    auto columnTop = ColumnTopFor(offset);
    return columnTop > CurrentSet().FlowTop && (columnTop > _position._columnTop || !_position._hasLine);
  }

  bool ColumnFlow::HasColumnHeightAt(LayoutUnit offset) const noexcept
  {
    return _sets[SetAt(offset)].ColumnAt(offset).Height > 0;
  }

  bool ColumnFlow::IsBalancingAt(LayoutUnit offset) const noexcept
  {
    auto index = SetAt(offset);
    return index == _position._set && _balances[index].IsNeeded;
  }

  ColumnFlow::FloatStart ColumnFlow::BeginOutOfFlow(LayoutUnit offset) noexcept
  {
    auto start = BeginFloat(offset);
    start._set = SetAt(offset);
    start._lastOutOfFlowSet = std::exchange(_lastOutOfFlowSet, std::max(_lastOutOfFlowSet, _position._set));
    start._runCount = _balances[start._set].Runs.size();
    start._avoidedBreaks = std::exchange(_avoidedBreaks, {});
    // What's cloned takes no room from it, as in Chrome.
    start._clones = std::exchange(_clones, {});
    _position._set = start._set;
    // It stays where it is, as if it came first in its column.
    _position._columnTop = ColumnTopAt(_sets[start._set], offset);
    _position._isColumnEmpty = true;
    _position._isAfterForcedBreak = true;
    return start;
  }

  LayoutUnit ColumnFlow::Stay(LayoutUnit offset, LayoutUnit height) noexcept
  {
    _position._isColumnEmpty = false;
    AddBreakPoint(offset, BreakAppeal::LastResort);
    auto bottom = ColumnBottomFrom(_position._columnTop);
    if (bottom == _position._columnTop)
    {
      ReachTo(offset + height);
      return offset;
    }
    ReachTo(std::min(offset + height, bottom));
    if (offset + height > bottom)
    {
      _overflows.push_back({bottom, offset + height});
      _position._hasOverflowed = true;
    }
    return offset;
  }

  void ColumnFlow::EndOutOfFlow(FloatStart start) noexcept
  {
    EndFirstRun();
    auto outOfFlow =
      OutOfFlow {_position._set, std::max(_position._lowestBottom, _position._lowestFloatBottom),
                 _position._minimumHeight, _position._shortage, start._set == start._position._set};
    _lastOutOfFlowSet = start._lastOutOfFlowSet;
    _balances[start._set].Runs.resize(start._runCount);
    GoBackKeepingOutOfFlows(start._position);
    _breaks = krys::move(start._breaks);
    _avoidedBreaks = krys::move(start._avoidedBreaks);
    _clones = krys::move(start._clones);
    _outOfFlows.push_back(outOfFlow);
  }

  void ColumnFlow::TakeFloat(const FloatExtent &extent) noexcept
  {
    if (IsRestarting())
    {
      return;
    }
    _position._hasFloat |= extent._bottom > _position._columnTop;
    _position._lowestFloatBottom = std::max(_position._lowestFloatBottom, extent._bottom);
    _position._minimumHeight = std::max(_position._minimumHeight, extent._minimumHeight);
    RecordShortage(extent._shortage.value_or(0_lu));
    _position._hasPoorBreak |= extent._hasPoorBreak;
    if (extent._forcedBreaks)
    {
      if (extent._top >= _position._brokenFloatBottom)
      {
        _position._earlierFloatBreaks += std::exchange(_position._floatBreaks, 0);
      }
      _position._floatBreaks = std::max(_position._floatBreaks, extent._forcedBreaks);
      _position._brokenFloatBottom = std::max(_position._brokenFloatBottom, extent._bottom);
    }
    if (ColumnBottomFrom(_position._columnTop) > _position._columnTop && !_avoidedBreaks.empty()
        && extent._lastColumnTop > _position._columnTop)
    {
      // At the column's end, the flow breaks by itself.
      (void)FindsBetterBreak(BreakAppeal::Allowed, 0_lu, ColumnBottomFrom(_position._columnTop));
    }
  }

  ColumnFlow::Position ColumnFlow::CurrentPosition() const noexcept
  {
    auto position = _position;
    position._breakPointCount = _breakPoints.size();
    position._overflowCount = _overflows.size();
    position._outOfFlowCount = _outOfFlows.size();
    position._runCount = _balances[_position._set].Runs.size();
    return position;
  }

  void ColumnFlow::GoBackTo(const Position &position) noexcept
  {
    _position = position;
    _breakPoints.resize(position._breakPointCount);
    _overflows.resize(position._overflowCount);
    _outOfFlows.resize(position._outOfFlowCount);
    _balances[position._set].Runs.resize(position._runCount);
  }

  void ColumnFlow::GoBackKeepingOutOfFlows(const Position &position) noexcept
  {
    auto outOfFlows = _outOfFlows;
    GoBackTo(position);
    _outOfFlows = krys::move(outOfFlows);
  }

  void ColumnFlow::RestoreBreaks(List<Break> breaks) noexcept
  {
    _breaks = krys::move(breaks);
  }

  LayoutUnit ColumnFlow::OverflowSince(const Position &position) const noexcept
  {
    auto total = 0_lu;
    for (const auto &overflow : _overflows | std::views::drop(position._overflowCount))
    {
      total += overflow.Bottom - overflow.ColumnBottom;
    }
    return total;
  }

  LayoutUnit ColumnFlow::OffsetLessOverflowSince(const Position &position, LayoutUnit offset) const noexcept
  {
    for (const auto &overflow : _overflows | std::views::drop(position._overflowCount))
    {
      if (offset > overflow.ColumnBottom)
      {
        offset = std::max(overflow.ColumnBottom, offset - (overflow.Bottom - overflow.ColumnBottom));
      }
    }
    return offset;
  }

  LayoutUnit ColumnFlow::OverflowBelow(const Position &position, LayoutUnit offset) const noexcept
  {
    for (const auto &overflow : _overflows | std::views::drop(position._overflowCount))
    {
      if (offset < overflow.Bottom)
      {
        return offset > ColumnTopBefore(CurrentSet(), overflow.ColumnBottom) ? overflow.Bottom - offset
                                                                             : 0_lu;
      }
      offset -= overflow.Bottom - overflow.ColumnBottom;
    }
    return 0_lu;
  }

  LayoutUnit ColumnFlow::ColumnTopAt(const Set &set, LayoutUnit offset) noexcept
  {
    return set.ColumnAt(offset).FlowTop;
  }

  LayoutUnit ColumnFlow::ColumnTopBefore(const Set &set, LayoutUnit columnTop) noexcept
  {
    return ColumnTopAt(set, columnTop - LayoutUnit::FromRawValue(1));
  }

  LayoutUnit ColumnFlow::NextColumnTop(LayoutUnit columnTop) const noexcept
  {
    auto index = SetIndexFor(columnTop);
    auto next = columnTop + _sets[index].ColumnAt(columnTop).Height;
    return index < _lastOutOfFlowSet ? std::min(next, _sets[index + 1].FlowTop) : next;
  }

  LayoutUnit ColumnFlow::ColumnBottomFrom(LayoutUnit columnTop) const noexcept
  {
    auto bottom = NextColumnTop(columnTop);
    if (_clones.empty() || bottom == columnTop)
    {
      return bottom;
    }
    for (const auto &clone : _clones)
    {
      if (!clone.End || columnTop < clone.End->ColumnTop)
      {
        bottom -= clone.Below;
      }
    }
    // There's always some room, so that the flow gets on.
    return std::min(std::max(bottom, FirstContentTop(columnTop) + 1_lu), NextColumnTop(columnTop));
  }

  LayoutUnit ColumnFlow::FirstContentTop(LayoutUnit columnTop) const noexcept
  {
    auto top = ColumnStart(columnTop);
    for (const auto &clone : _clones)
    {
      top += clone.FirstColumnTop == columnTop ? clone.Above : 0_lu;
    }
    return top;
  }

  LayoutUnit ColumnFlow::ColumnStart(LayoutUnit columnTop) const noexcept
  {
    auto start = columnTop;
    auto cloned = 0_lu;
    for (const auto &clone : _clones)
    {
      if (clone.FirstColumnTop < columnTop && (!clone.End || columnTop <= clone.End->ColumnTop))
      {
        cloned += clone.Above;
      }
      for (const auto &skip : clone.Skips)
      {
        start = skip.ColumnTop == columnTop ? std::max(start, columnTop + skip.Height) : start;
      }
    }
    if (!cloned)
    {
      return start;
    }
    return std::min(start + cloned, std::max(NextColumnTop(columnTop) - 1_lu, start));
  }

  void ColumnFlow::BeginClone(LayoutUnit above, LayoutUnit below, LayoutUnit top, Maybe<LayoutUnit> height,
                              bool isHeightWhole) noexcept
  {
    // A height that's for the whole box has what's cloned in it.
    auto end = height && isHeightWhole ? Maybe<LayoutUnit>(EndOfHeight(top, *height)) : null;
    _clones.push_back({_position._columnTop, above, below});
    if (height && !end)
    {
      end = EndOfHeight(top, *height);
    }
    if (end && CurrentSet().ColumnAt(top).Height)
    {
      auto lastColumnTop =
        *end > top ? ColumnTopAt(CurrentSet(), *end - LayoutUnit::FromRawValue(1)) : _position._columnTop;
      _clones.back().End = CloneEnd {*end, lastColumnTop};
    }
  }

  void ColumnFlow::BeginSkipping(List<Skip> skips) noexcept
  {
    _clones.push_back(
      {.FirstColumnTop = _position._columnTop, .Above = {}, .Below = {}, .Skips = krys::move(skips)});
  }

  Maybe<LayoutUnit> ColumnFlow::EndOfLastClone() const noexcept
  {
    return _clones.empty() || !_clones.back().End ? null : Maybe<LayoutUnit>(_clones.back().End->Offset);
  }

  void ColumnFlow::EndClones(size_t count) noexcept
  {
    _clones.resize(std::min(count, _clones.size()));
  }

  LayoutUnit ColumnFlow::HeightBetween(LayoutUnit top, LayoutUnit bottom) const noexcept
  {
    if (_clones.empty() || bottom <= top || !CurrentSet().ColumnAt(top).Height)
    {
      return bottom - top;
    }
    auto height = 0_lu;
    auto columnTop = ColumnTopAt(CurrentSet(), top);
    for (auto next = NextColumnTop(columnTop); bottom > next; next = NextColumnTop(columnTop))
    {
      height += std::max(ColumnBottomFrom(columnTop) - top, 0_lu);
      columnTop = next;
      top = ColumnStart(columnTop);
    }
    return height + std::max(bottom - top, 0_lu);
  }

  LayoutUnit ColumnFlow::EndOfHeight(LayoutUnit top, LayoutUnit height) const noexcept
  {
    if (_clones.empty() || height <= 0 || !CurrentSet().ColumnAt(top).Height)
    {
      return top + height;
    }
    auto columnTop = ColumnTopAt(CurrentSet(), top);
    for (;;)
    {
      auto room = std::max(ColumnBottomFrom(columnTop) - top, 0_lu);
      if (height <= room)
      {
        return top + height;
      }
      height -= room;
      columnTop = NextColumnTop(columnTop);
      top = ColumnStart(columnTop);
    }
  }

  bool ColumnFlow::IsInLastRow() const noexcept
  {
    const auto &set = CurrentSet();
    return set.ColumnAt(_position._columnTop).Index >= set.ColumnsBeforeLastRow();
  }

  LayoutUnit ColumnFlow::ColumnTopFor(LayoutUnit offset) const noexcept
  {
    return std::max(ColumnTopAt(_sets[SetIndexFor(offset)], offset), _position._columnTop);
  }

  LayoutUnit ColumnFlow::EnterColumn(LayoutUnit top, Maybe<LayoutUnit> roomBefore) noexcept
  {
    EndFirstRun();
    _position._set = SetIndexFor(top);
    _position._columnTop = top;
    top = ColumnStart(top);
    _position._unbrokenTop = top;
    _position._isColumnEmpty = true;
    _position._isAfterForcedBreak = false;
    _position._hasFloat = false;
    _position._hasLine = false;
    _position._hasOverflowed = false;
    _position._roomAfterOverflow = 0_lu;
    _position._firstRunBottom = roomBefore ? Maybe<LayoutUnit>(top) : null;
    _position._roomBefore = roomBefore.value_or(0_lu);
    _position._firstBreakPoint = _breakPoints.size();
    return top;
  }

  LayoutUnit ColumnFlow::EnterColumnAfterForcedBreak(LayoutUnit top) noexcept
  {
    top = EnterColumn(top, null);
    _position._isAfterForcedBreak = true;
    return top;
  }

  void ColumnFlow::ReachTo(LayoutUnit bottom) noexcept
  {
    _position._lowestBottom = std::max(_position._lowestBottom, bottom);
    _position._lastColumnTop = std::max(_position._lastColumnTop, _position._columnTop);
  }

  void ColumnFlow::AddBreakPoint(LayoutUnit offset, BreakAppeal appeal) noexcept
  {
    _breakPoints.push_back({_position._nextBreakPoint++, offset, appeal});
  }

  bool ColumnFlow::FindsBetterBreak(BreakAppeal appeal, LayoutUnit shortage,
                                    Maybe<LayoutUnit> offset) noexcept
  {
    const BreakPoint *better = nullptr;
    auto avoidedBreaks = _avoidedBreaks.size();
    // What comes first in a box that ends in this column doesn't take that along to the next.
    auto first = std::max(_position._firstBreakPoint, appeal == BreakAppeal::LastResort && IsConfined()
                                                        ? _confinement->FirstBreakPoint
                                                        : size_t {0});
    for (auto index = _breakPoints.size(); index-- > first;)
    {
      // Next to a break point outside a box that avoids breaks, the best one in it is avoided.
      for (; avoidedBreaks && index < _avoidedBreaks[avoidedBreaks - 1]; --avoidedBreaks)
      {
        appeal = std::min(appeal, BreakAppeal::Avoided);
      }
      // It may have broken there already, for something in a box that ends before that anyway.
      if (const auto &breakPoint = _breakPoints[index];
          breakPoint.Appeal > appeal && !std::ranges::contains(_breaks, breakPoint.Index, &Break::Index))
      {
        appeal = breakPoint.Appeal;
        better = offset && breakPoint.Offset >= *offset ? nullptr : &breakPoint;
      }
    }
    if (avoidedBreaks)
    {
      appeal = std::min(appeal, BreakAppeal::Avoided);
    }
    if (!better)
    {
      RecordBreak(appeal);
      return false;
    }
    _position._restart = better->Index;
    std::erase_if(_breaks, [&](const Break &found) { return found.Index >= better->Index; });
    _breaks.push_back({better->Index, better->Offset, appeal, shortage});
    return true;
  }

  void ColumnFlow::RecordBreak(BreakAppeal appeal) noexcept
  {
    if (appeal < BreakAppeal::Allowed)
    {
      const auto &set = CurrentSet();
      _position._hasPoorBreak |= IsInLastRow();
      _position._isFirstRowPoor |= set.ColumnAt(_position._columnTop).Index < set.ColumnsPerRow;
    }
  }

  void ColumnFlow::RecordShortage(LayoutUnit shortage) noexcept
  {
    if (shortage > 0 && IsInLastRow())
    {
      _position._shortage = std::min(shortage, _position._shortage.value_or(shortage));
    }
  }

  void ColumnFlow::ExtendFirstRun(LayoutUnit offset, LayoutUnit bottom, BreakAppeal appeal) noexcept
  {
    if (appeal == BreakAppeal::Allowed && _avoidedBreaks.empty()
        && offset > ColumnStart(_position._columnTop))
    {
      EndFirstRun();
    }
    else if (_position._firstRunBottom)
    {
      _position._firstRunBottom = std::max(*_position._firstRunBottom, bottom);
    }
  }

  void ColumnFlow::EndFirstRun() noexcept
  {
    if (_position._firstRunBottom)
    {
      RecordShortage(*_position._firstRunBottom - ColumnStart(_position._columnTop) - _position._roomBefore);
      _position._firstRunBottom = null;
    }
  }

  void ColumnFlow::EndSet(LayoutUnit bottom) noexcept
  {
    EndFirstRun();
    auto &set = _sets[_position._set];
    set.FlowBottom = bottom;
    set.LastColumnTop = _position._lastColumnTop;
    auto &balance = _balances[_position._set];
    balance.IsFirstRowPoor = _position._isFirstRowPoor;
    if (!set.ColumnHeight)
    {
      balance.MinimumHeight = _position._minimumHeight;
    }
    balance.Shortage = _position._shortage;
    balance.HasPoorBreak = _position._hasPoorBreak;
    balance.FloatBreaks = _position._earlierFloatBreaks + _position._floatBreaks;
    // What comes after the last forced break is a run too, if only an empty one.
    if (balance.Runs.empty() || !_position._isColumnEmpty || bottom > balance.Runs.back().Bottom)
    {
      balance.Runs.push_back({bottom});
    }
  }

  size_t ColumnFlow::MostColumns(const Set &set, const Balance &balance) const noexcept
  {
    auto before = set.ColumnsBeforeLastRow();
    auto lastRowTop = set.ColumnByIndex(before).FlowTop;
    auto runs = static_cast<size_t>(std::ranges::count_if(balance.Runs, [&](const Run &run)
                                                          { return run.Bottom > lastRowTop || !before; }));
    if (runs + balance.FloatBreaks <= _columnCount)
    {
      return before + _columnCount;
    }
    // Forced breaks take more columns than there are, however high those are.
    return balance.FloatBreaks ? before + runs + balance.FloatBreaks : std::numeric_limits<size_t>::max();
  }

  LayoutUnit ColumnFlow::FirstBalancedHeight(const Set &set, const Balance &balance) const noexcept
  {
    // Those that end in the rows before are done with.
    auto rowTop = set.ColumnByIndex(set.ColumnsBeforeLastRow()).FlowTop;
    List<Run> runs;
    for (const auto &run : balance.Runs)
    {
      if (run.Bottom > rowTop || set.FullRows.empty())
      {
        runs.push_back({run.Bottom});
      }
    }
    if (runs.empty())
    {
      return 1_lu;
    }
    for (auto breaks = runs.size();; ++breaks)
    {
      auto tallest = 0_lu;
      auto *tallestRun = &runs.front();
      auto top = rowTop;
      for (auto &run : runs)
      {
        // Its columns take a whole number of layout units each, rounded up.
        auto columns = static_cast<int32>(run.ImplicitBreaks) + 1;
        auto height = LayoutUnit::FromRawValue(((run.Bottom - top).RawValue() + columns - 1) / columns);
        if (height > tallest)
        {
          tallest = height;
          tallestRun = &run;
        }
        top = run.Bottom;
      }
      if (breaks >= std::max<size_t>(_columnCount, runs.size() + balance.FloatBreaks))
      {
        return std::max(tallest, balance.MinimumHeight);
      }
      ++tallestRun->ImplicitBreaks;
    }
  }
}
