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
      return 1;
    }
    auto columnHeight = ColumnHeight.RawValue();
    auto full = (std::max(FlowBottom - FlowTop, 0_lu).RawValue() + columnHeight - 1) / columnHeight;
    return static_cast<uint32>(std::max(full, (LastColumnTop - FlowTop).RawValue() / columnHeight + 1));
  }

  ColumnFlow::ColumnFlow(uint32 columnCount, size_t setCount, LayoutUnit availableHeight,
                         Maybe<LayoutUnit> maximumHeight, bool isBalanced) noexcept
      : _columnCount(columnCount), _availableHeight(availableHeight), _maximumHeight(maximumHeight),
        _isBalanced(isBalanced), _sets(setCount), _balances(setCount)
  {
    for (size_t index = 0; index < setCount; ++index)
    {
      PlaceSet(index, 0_lu);
    }
  }

  void ColumnFlow::BeginPass() noexcept
  {
    for (size_t index = 0; index < _sets.size(); ++index)
    {
      auto &set = _sets[index];
      auto &balance = _balances[index];
      // The columns before a spanner are balanced whatever `column-fill` says.
      // @see https://drafts.csswg.org/css-multicol-1/#cf
      balance.IsNeeded = _isBalanced || !_availableHeight || index + 1 < _sets.size();
      if (!balance.IsNeeded)
      {
        set.ColumnHeight = std::min(ColumnHeightBelow(set.Top, _availableHeight), balance.MaximumHeight);
      }
      balance.MinimumHeight = 0_lu;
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
  }

  bool ColumnFlow::EndPass() noexcept
  {
    auto hasChanged = false;
    for (size_t index = 0; index < _sets.size(); ++index)
    {
      auto &set = _sets[index];
      auto &balance = _balances[index];
      auto height = set.ColumnHeight;
      if (balance.IsNeeded && _isFirstPass)
      {
        height = FirstBalancedHeight(set, balance);
      }
      else if (balance.IsNeeded && (balance.HasPoorBreak || set.ColumnCount() > MostColumns(balance)))
      {
        height += balance.Shortage.value_or(0_lu);
      }
      height = std::min(height, balance.MaximumHeight);
      hasChanged |= height != set.ColumnHeight;
      set.ColumnHeight = height;
    }
    _isFirstPass = false;
    return hasChanged;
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
    _sets[index].Top = top;
    auto height = _availableHeight ? _availableHeight : MaximumColumnHeight;
    _balances[index].MaximumHeight =
      ColumnHeightBelow(top, std::min(height, _maximumHeight.value_or(height)));
  }

  LayoutUnit ColumnFlow::TryPlace(LayoutUnit offset, LayoutUnit height, BreakAppeal appeal,
                                  Maybe<BreakAppeal> appealInColumnBefore) noexcept
  {
    if (IsRestarting())
    {
      return offset;
    }
    auto columnHeight = CurrentSet().ColumnHeight;
    if (!columnHeight)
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
        _position._minimumHeight =
          std::max(_position._minimumHeight, offset + height - _position._unbrokenTop);
      }
      ReachTo(offset + height);
      return offset;
    }
    if (auto next = Continue(offset); next != offset)
    {
      return next;
    }

    auto columnTop = ColumnTopFor(offset);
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
        if (FindsBetterBreak(appeal, offset))
        {
          return offset;
        }
      }
      EnterColumn(columnTop, 0_lu);
    }

    if (offset > columnTop)
    {
      auto known = std::ranges::lower_bound(_breaks, _position._nextBreakPoint, {}, &Break::Index);
      if (known != _breaks.end() && known->Index == _position._nextBreakPoint && known->Offset == offset)
      {
        RecordBreak(known->Appeal);
        AddBreakPoint(offset, appeal);
        return EnterColumn(columnTop + columnHeight, columnTop + columnHeight - offset);
      }
    }
    else
    {
      // Nothing comes before it in its column, so it stays there, even if it's higher than that.
      _position._isColumnEmpty = false;
      ExtendFirstRun(offset, offset + height, appeal);
      ReachTo(std::min(offset + height, columnTop + columnHeight));
      if (auto shortage = offset + height - (columnTop + columnHeight); shortage > 0)
      {
        RecordShortage(shortage);
        _overflows.push_back({columnTop + columnHeight, offset + height});
        _position._hasOverflowed = true;
      }
      return offset;
    }

    // With only a margin above it, after a forced break, it's no good to break again.
    if (std::exchange(_position._isColumnEmpty, false) && !_position._hasFloat)
    {
      appeal = BreakAppeal::LastResort;
    }
    if (offset + height > columnTop + columnHeight)
    {
      return FindsBetterBreak(appeal)
               ? offset
               : EnterColumn(columnTop + columnHeight, columnTop + columnHeight - offset);
    }
    ExtendFirstRun(offset, offset + height, appealInColumnBefore.value_or(appeal));
    ReachTo(offset + height);
    AddBreakPoint(offset, appeal);
    return offset;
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
    auto columnHeight = CurrentSet().ColumnHeight;
    if (!columnHeight)
    {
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

    auto columnTop = ColumnTopFor(offset);
    auto startsColumn = offset == columnTop && columnTop > _position._columnTop;
    auto columnEnd = startsColumn ? columnTop : columnTop + columnHeight;
    if (bottom > columnEnd)
    {
      // Right at the start of a box, it's that box's break point that counts.
      auto isAtBreakPoint = startsColumn && _breakPoints.size() > _position._firstBreakPoint
                            && _breakPoints.back().Offset == offset;
      if (FindsBetterBreak(isAtBreakPoint ? BreakAppeal::LastResort : BreakAppeal::Allowed,
                           startsColumn ? Maybe<LayoutUnit>(offset) : null))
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
    // Reaching down to a column's end doesn't take it to the next.
    columnTop = ColumnTopFor(bottom);
    if (columnTop == bottom && columnTop > _position._columnTop)
    {
      columnTop -= columnHeight;
    }
    if (columnTop > _position._columnTop)
    {
      EnterColumn(columnTop, null);
      RecordShortage(bottom + spaceBelow - columnTop);
    }
    _position._isColumnEmpty = false;
    ReachTo(bottom);
    return bottom;
  }

  LayoutUnit ColumnFlow::Continue(LayoutUnit offset) const noexcept
  {
    return _position._hasOverflowed && !IsRestarting() ? _position._columnTop + CurrentSet().ColumnHeight
                                                       : offset;
  }

  LayoutUnit ColumnFlow::ReturnTo(LayoutUnit offset) noexcept
  {
    const auto &set = CurrentSet();
    if (IsRestarting())
    {
      return offset;
    }
    offset = std::max(offset, set.FlowTop);
    if (!set.ColumnHeight)
    {
      return offset;
    }
    // What comes next can't have the flow break in what overflows the box.
    while (!_breakPoints.empty() && _breakPoints.back().Offset > offset)
    {
      _breakPoints.pop_back();
    }
    auto columnTop = ColumnTopAt(set, offset);
    if (columnTop == offset && columnTop > set.FlowTop)
    {
      columnTop -= set.ColumnHeight;
    }
    EnterColumn(columnTop, null);
    _position._isColumnEmpty = false;
    while (_position._firstBreakPoint && _breakPoints[_position._firstBreakPoint - 1].Offset > columnTop)
    {
      --_position._firstBreakPoint;
    }
    return offset;
  }

  Maybe<LayoutUnit> ColumnFlow::ForceBreak(LayoutUnit offset) noexcept
  {
    if (IsRestarting() || _position._isColumnEmpty)
    {
      return null;
    }
    offset = Continue(offset);
    auto columnHeight = CurrentSet().ColumnHeight;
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
    return EnterColumnAfterForcedBreak(endsColumn ? columnTop : columnTop + columnHeight);
  }

  LayoutUnit ColumnFlow::EndOfMargin(LayoutUnit top, LayoutUnit bottom) const noexcept
  {
    auto columnHeight = CurrentSet().ColumnHeight;
    if (IsRestarting() || bottom <= top || !columnHeight)
    {
      return bottom;
    }
    auto columnTop = ColumnTopFor(top);
    auto isAfterUnforcedBreak =
      columnTop > _position._columnTop || (_position._isColumnEmpty && !_position._isAfterForcedBreak);
    return top == columnTop && isAfterUnforcedBreak ? top : std::min(bottom, columnTop + columnHeight);
  }

  bool ColumnFlow::StartsColumn(LayoutUnit offset) const noexcept
  {
    const auto &set = _sets[SetAt(offset)];
    return set.ColumnHeight && offset > set.FlowTop && ColumnTopAt(set, offset) == offset;
  }

  LayoutUnit ColumnFlow::EndOfColumnAt(LayoutUnit offset) const noexcept
  {
    const auto &set = CurrentSet();
    return set.ColumnHeight ? ColumnTopAt(set, offset) + set.ColumnHeight : LayoutUnit::Max();
  }

  bool ColumnFlow::IsAtColumnTop(LayoutUnit offset) const noexcept
  {
    const auto &set = CurrentSet();
    return set.ColumnHeight && ColumnTopAt(set, offset) == offset;
  }

  ColumnFlow::Column ColumnFlow::CurrentColumn() const noexcept
  {
    const auto &set = CurrentSet();
    auto above = _position._columnTop - set.FlowTop;
    return {_position._set,
            set.ColumnHeight ? static_cast<uint32>(above.RawValue() / set.ColumnHeight.RawValue()) : 0};
  }

  void ColumnFlow::BeginAvoidingBreaks() noexcept
  {
    _avoidedBreaks.push_back(_breakPoints.size());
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
    if (set.ColumnHeight)
    {
      // It may start further down than what's around it has got to, below other floats.
      auto columnTop = ColumnTopFor(offset);
      if (offset == columnTop && columnTop > _position._columnTop)
      {
        columnTop -= set.ColumnHeight;
      }
      _position._columnTop = columnTop;
      _position._isColumnEmpty = _position._isColumnEmpty && offset <= _position._columnTop;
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
    GoBackTo(start._position);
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

  bool ColumnFlow::HasColumnHeightAt(LayoutUnit offset) const noexcept
  {
    return _sets[SetAt(offset)].ColumnHeight > 0;
  }

  ColumnFlow::FloatStart ColumnFlow::BeginOutOfFlow(LayoutUnit offset) noexcept
  {
    auto start = BeginFloat(offset);
    start._set = SetAt(offset);
    start._runCount = _balances[start._set].Runs.size();
    start._avoidedBreaks = std::exchange(_avoidedBreaks, {});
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
    auto bottom = _position._columnTop + CurrentSet().ColumnHeight;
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
    _balances[start._set].Runs.resize(start._runCount);
    GoBackTo(start._position);
    _breaks = krys::move(start._breaks);
    _avoidedBreaks = krys::move(start._avoidedBreaks);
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
    if (CurrentSet().ColumnHeight && !_avoidedBreaks.empty() && extent._lastColumnTop > _position._columnTop)
    {
      // At the column's end, the flow breaks by itself.
      (void)FindsBetterBreak(BreakAppeal::Allowed, _position._columnTop + CurrentSet().ColumnHeight);
    }
  }

  ColumnFlow::Position ColumnFlow::CurrentPosition() const noexcept
  {
    auto position = _position;
    position._breakPointCount = _breakPoints.size();
    position._overflowCount = _overflows.size();
    position._runCount = _balances[_position._set].Runs.size();
    return position;
  }

  void ColumnFlow::GoBackTo(const Position &position) noexcept
  {
    _position = position;
    _breakPoints.resize(position._breakPointCount);
    _overflows.resize(position._overflowCount);
    _balances[position._set].Runs.resize(position._runCount);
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
        return offset > overflow.ColumnBottom - CurrentSet().ColumnHeight ? overflow.Bottom - offset : 0_lu;
      }
      offset -= overflow.Bottom - overflow.ColumnBottom;
    }
    return 0_lu;
  }

  LayoutUnit ColumnFlow::ColumnTopAt(const Set &set, LayoutUnit offset) noexcept
  {
    auto above = std::max(0_lu, offset - set.FlowTop);
    return set.FlowTop + set.ColumnHeight * (above.RawValue() / set.ColumnHeight.RawValue());
  }

  LayoutUnit ColumnFlow::ColumnTopFor(LayoutUnit offset) const noexcept
  {
    return std::max(ColumnTopAt(CurrentSet(), offset), _position._columnTop);
  }

  LayoutUnit ColumnFlow::EnterColumn(LayoutUnit top, Maybe<LayoutUnit> roomBefore) noexcept
  {
    EndFirstRun();
    _position._columnTop = top;
    _position._isColumnEmpty = true;
    _position._isAfterForcedBreak = false;
    _position._hasFloat = false;
    _position._hasOverflowed = false;
    _position._firstRunBottom = roomBefore ? Maybe<LayoutUnit>(top) : null;
    _position._roomBefore = roomBefore.value_or(0_lu);
    _position._firstBreakPoint = _breakPoints.size();
    return top;
  }

  LayoutUnit ColumnFlow::EnterColumnAfterForcedBreak(LayoutUnit top) noexcept
  {
    EnterColumn(top, null);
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

  bool ColumnFlow::FindsBetterBreak(BreakAppeal appeal, Maybe<LayoutUnit> offset) noexcept
  {
    const BreakPoint *better = nullptr;
    auto avoidedBreaks = _avoidedBreaks.size();
    for (auto index = _breakPoints.size(); index-- > _position._firstBreakPoint;)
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
    _breaks.push_back({better->Index, better->Offset, appeal});
    return true;
  }

  void ColumnFlow::RecordBreak(BreakAppeal appeal) noexcept
  {
    _position._hasPoorBreak |= appeal < BreakAppeal::Allowed;
  }

  void ColumnFlow::RecordShortage(LayoutUnit shortage) noexcept
  {
    if (shortage > 0)
    {
      _position._shortage = std::min(shortage, _position._shortage.value_or(shortage));
    }
  }

  void ColumnFlow::ExtendFirstRun(LayoutUnit offset, LayoutUnit bottom, BreakAppeal appeal) noexcept
  {
    if (appeal == BreakAppeal::Allowed && _avoidedBreaks.empty() && offset > _position._columnTop)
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
      RecordShortage(*_position._firstRunBottom - _position._columnTop - _position._roomBefore);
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
    balance.MinimumHeight = _position._minimumHeight;
    balance.Shortage = _position._shortage;
    balance.HasPoorBreak = _position._hasPoorBreak;
    balance.FloatBreaks = _position._earlierFloatBreaks + _position._floatBreaks;
    // What comes after the last forced break is a run too, if only an empty one.
    if (balance.Runs.empty() || !_position._isColumnEmpty || bottom > balance.Runs.back().Bottom)
    {
      balance.Runs.push_back({bottom});
    }
  }

  size_t ColumnFlow::MostColumns(const Balance &balance) const noexcept
  {
    if (balance.Runs.size() + balance.FloatBreaks <= _columnCount)
    {
      return _columnCount;
    }
    // Forced breaks take more columns than there are, however high those are.
    return balance.FloatBreaks ? balance.Runs.size() + balance.FloatBreaks
                               : std::numeric_limits<size_t>::max();
  }

  LayoutUnit ColumnFlow::FirstBalancedHeight(const Set &set, Balance &balance) const noexcept
  {
    auto &runs = balance.Runs;
    for (auto breaks = runs.size();; ++breaks)
    {
      auto tallest = 0_lu;
      auto *tallestRun = &runs.front();
      auto top = set.FlowTop;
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
