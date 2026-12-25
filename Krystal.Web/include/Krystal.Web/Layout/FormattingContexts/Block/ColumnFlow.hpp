#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Null.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"

#include <algorithm>
#include <compare>

namespace krys::web::layout
{
  /// @brief How well a place in a flow suits an unforced break, from the worst up.
  /// @see https://drafts.csswg.org/css-break-3/#unforced-breaks
  enum class BreakAppeal : uint8
  {
    /// @brief It isn't a break point, as between a box's padding and its first line, and does only when
    /// there's no other.
    LastResort,

    /// @brief `break-before`, `break-after` or `break-inside` avoids a break there.
    Avoided,

    /// @brief A break there leaves fewer lines before or after it than `orphans` or `widows` asks for.
    TooFewLines,

    Allowed,
  };

  consteval BreakAppeal MaxEnumValue(BreakAppeal) noexcept
  {
    return BreakAppeal::Allowed;
  }

  /// @brief The flow of a multi-column container, whose layout finds where it breaks into columns, and
  /// balancing how high they are, over as many layouts as that takes. Offsets in it are from its start, as if
  /// it were a single column: what goes to the next column moves down to where that one starts.
  ///
  /// What can't break comes to it in order, each with how well it breaks before it. Once something doesn't
  /// fit in what's left of its column, the flow breaks at the best place there has been in that column, the
  /// last of them if several are. When that's before something that has come already, the flow restarts from
  /// there: what comes next doesn't count until layout has gone back to before it.
  /// @see https://drafts.csswg.org/css-multicol-1/#cf
  /// @see https://drafts.csswg.org/css-break-3/#unforced-breaks
  class ColumnFlow
  {
  public:
    /// @brief One of its columns: which of its set's it is.
    struct Column
    {
      size_t Set {0};
      uint32 Index {0};

      KRYS_NODISCARD friend constexpr auto operator<=>(const Column &, const Column &) noexcept = default;
    };

    /// @brief Columns beside each other, as high as each other.
    struct Row
    {
      /// @brief Where they start, from the top of the container's content box.
      LayoutUnit Top;

      LayoutUnit ColumnHeight;
    };

    /// @brief Where a column is.
    struct ColumnPlace
    {
      /// @brief Which of its set's it is.
      uint32 Index {0};

      /// @brief The part of the flow it shows.
      LayoutUnit FlowTop;

      LayoutUnit Height;

      /// @brief Where its row starts, from the top of the container's content box.
      LayoutUnit RowTop;
    };

    /// @brief The columns between two spanners, or before the first or after the last: a row of them, or
    /// several if the container is itself in columns, one in each of those.
    /// @see https://drafts.csswg.org/css-multicol-1/#pagination-and-overflow-outside-multicol
    struct Set
    {
      /// @brief The rows before the last, whose columns are all taken.
      List<Row> FullRows {};

      uint32 ColumnsPerRow {1};

      /// @brief Where the columns of its last row start, from the top of the container's content box.
      LayoutUnit Top;

      /// @brief The part of the flow it shows.
      LayoutUnit FlowTop;

      LayoutUnit FlowBottom;

      /// @brief Its last row's columns' height, or 0 while balancing hasn't found one.
      LayoutUnit ColumnHeight;

      /// @brief Where the last of its columns that anything came to starts in the flow.
      LayoutUnit LastColumnTop;

      /// @brief How many columns it has, with those that only absolutely positioned boxes go on in.
      uint32 LaidOutColumnCount {0};

      /// @brief How many columns it takes to show its part of the flow.
      KRYS_NODISCARD uint32 ColumnCount() const noexcept;

      /// @brief How many of them are in the rows before the last.
      KRYS_NODISCARD uint32 ColumnsBeforeLastRow() const noexcept
      {
        return ColumnsPerRow * static_cast<uint32>(FullRows.size());
      }

      /// @brief The column that @p offset in the flow is in.
      KRYS_NODISCARD ColumnPlace ColumnAt(LayoutUnit offset) const noexcept;

      KRYS_NODISCARD ColumnPlace ColumnByIndex(uint32 index) const noexcept;
    };

    /// @brief Where the content box of a box with a height ends, and the column that's in starts.
    struct CloneEnd
    {
      LayoutUnit Offset;
      LayoutUnit ColumnTop;
    };

    /// @brief How much of a column a box can't have where it goes on in it, for the floats there.
    struct Skip
    {
      LayoutUnit ColumnTop;
      LayoutUnit Height;
    };

    /// @brief What a box with `box-decoration-break: clone` has above and below its content in each column,
    /// from the one it starts in, where only what's below is yet to come, to the one it ends in, if it has a
    /// height: what overflows it goes over what's below it there.
    struct Clone
    {
      LayoutUnit FirstColumnTop;
      LayoutUnit Above;
      LayoutUnit Below;
      Maybe<CloneEnd> End {};

      /// @brief Or for a box that floats in later columns are in the way of, what it leaves them, which isn't
      /// its own.
      List<Skip> Skips {};
    };

    /// @brief A box that ends in the column it starts in: where the break points in it start, and where that
    /// column ends.
    struct Confinement
    {
      size_t FirstBreakPoint {0};
      LayoutUnit ColumnBottom;
    };

    using RoomBelow = Func<Maybe<LayoutUnit>(LayoutUnit)>;

    /// @brief A place where the flow has been found to break, before something that had come already.
    struct Break
    {
      /// @brief Which of the flow's break points it is.
      size_t Index {0};

      LayoutUnit Offset;

      /// @brief How well it does.
      BreakAppeal Appeal {BreakAppeal::Allowed};

      /// @brief How much higher the column would have had to be for the flow not to break there.
      LayoutUnit Shortage {};
    };

  private:
    /// @brief The part of the flow up to a forced break, and how many unforced ones balancing takes for
    /// granted in it.
    struct Run
    {
      LayoutUnit Bottom;
      uint32 ImplicitBreaks {0};
    };

    /// @brief What balancing goes by to find a set's column height.
    struct Balance
    {
      bool IsNeeded {true};
      LayoutUnit MaximumHeight;

      /// @brief Whether that's for want of room in the column its container is in, rather than by the
      /// container's height, so that it can have another row in the next.
      bool IsLimitedByRoom {false};

      /// @brief Whether something in its first row broke where it shouldn't.
      bool IsFirstRowPoor {false};

      /// @brief The highest content with no good place to break in it.
      LayoutUnit MinimumHeight;

      /// @brief The least that a column would have had to be higher by to hold something it didn't, and
      /// whether something broke where it shouldn't for want of that.
      Maybe<LayoutUnit> Shortage {};
      bool HasPoorBreak {false};

      List<Run> Runs {};

      /// @brief How many forced breaks in floats come on top of those between the runs.
      size_t FloatBreaks {0};
    };

    struct BreakPoint
    {
      size_t Index {0};
      LayoutUnit Offset;
      BreakAppeal Appeal {BreakAppeal::Allowed};
    };

    /// @brief Something higher than its column, so that what comes after it goes to the next.
    struct Overflow
    {
      LayoutUnit ColumnBottom;
      LayoutUnit Bottom;
    };

    /// @brief How far down an absolutely positioned box in a set's columns reaches, and what balancing those
    /// needs to know of it, as in `Balance`.
    struct OutOfFlow
    {
      size_t Set {0};
      LayoutUnit Bottom;
      LayoutUnit MinimumHeight;
      Maybe<LayoutUnit> Shortage {};

      /// @brief Whether its containing block starts and ends in the set. If not, balancing doesn't count it.
      bool IsWithinSet {true};
    };

  public:
    /// @brief How far the flow has got, for going back there.
    class Position
    {
      friend ColumnFlow;

    private:
      size_t _set {0};

      /// @brief Where the column it has got to starts.
      LayoutUnit _columnTop;

      /// @brief Whether nothing has come to that column yet.
      bool _isColumnEmpty {true};

      /// @brief Whether a float has come to it, or goes on into it, whatever else has.
      bool _hasFloat {false};

      /// @brief Whether that column comes after a forced break, or is its set's first, so that what comes
      /// first in it keeps the margin above it.
      bool _isAfterForcedBreak {true};

      /// @brief Whether a line has come to it, or something with a height but no lines.
      bool _hasLine {false};

      /// @brief Whether what came last is higher than that column.
      bool _hasOverflowed {false};

      /// @brief How much of the column is left below that, where cloned decorations took the room for it.
      LayoutUnit _roomAfterOverflow;

      /// @brief How far down what has come to its set reaches, which may be further than where the flow goes
      /// on, and where the last column that anything came to starts.
      LayoutUnit _lowestBottom;
      LayoutUnit _lastColumnTop;

      /// @brief How far down the floats that have come to its set reach.
      LayoutUnit _lowestFloatBottom;

      /// @brief The most forced breaks in one of the last floats beside each other that have any, how far
      /// down those reach, and how many come in the ones above them.
      size_t _floatBreaks {0};
      LayoutUnit _brokenFloatBottom;
      size_t _earlierFloatBreaks {0};

      /// @brief Where what has nowhere good to break so far started, while the columns have no height.
      LayoutUnit _unbrokenTop;

      /// @brief How far down what comes first in that column reaches with what has to come with it, until
      /// something doesn't, and how much of that the column before had room for. None after a forced break.
      Maybe<LayoutUnit> _firstRunBottom {};
      LayoutUnit _roomBefore;

      /// @brief Which of the flow's break points the next is, and where those in that column start in its
      /// list of them.
      size_t _nextBreakPoint {0};
      size_t _firstBreakPoint {0};

      size_t _breakPointCount {0};
      size_t _overflowCount {0};
      size_t _outOfFlowCount {0};
      size_t _runCount {0};
      LayoutUnit _minimumHeight;
      Maybe<LayoutUnit> _shortage {};
      bool _hasPoorBreak {false};
      bool _isFirstRowPoor {false};

      /// @brief The break point the flow restarts from, if it does.
      Maybe<size_t> _restart {};
    };

    /// @brief What the flow of a float's content has to do with that of what's around it: how far it reaches,
    /// and what balancing needs to know of it.
    class FloatExtent
    {
      friend ColumnFlow;

    private:
      LayoutUnit _top;
      LayoutUnit _bottom;
      LayoutUnit _lastColumnTop;
      size_t _forcedBreaks {0};
      LayoutUnit _minimumHeight;
      Maybe<LayoutUnit> _shortage {};
      bool _hasPoorBreak {false};
    };

    /// @brief Where the flow was before a float, for going on beside it.
    class FloatStart
    {
      friend ColumnFlow;

    private:
      Position _position;
      LayoutUnit _top;
      List<Break> _breaks;

      /// @brief The set an absolutely positioned box is in, how many runs that had, and the boxes avoiding
      /// breaks around it.
      size_t _set {0};
      size_t _runCount {0};
      size_t _lastOutOfFlowSet {0};
      List<size_t> _avoidedBreaks;
      List<Clone> _clones;
    };

  private:
    uint32 _columnCount;
    LayoutUnit _availableHeight;
    Maybe<LayoutUnit> _maximumHeight;
    bool _isBalanced;
    RoomBelow _roomBelow;

    List<Set> _sets;
    List<Balance> _balances;

    Position _position;
    List<BreakPoint> _breakPoints;

    /// @brief Where the break points in each box being laid out that avoids breaks start in those.
    List<size_t> _avoidedBreaks;
    List<Break> _breaks;
    List<Overflow> _overflows;
    List<OutOfFlow> _outOfFlows;

    /// @brief The last set that an absolutely positioned box being laid out can go on in, past spanners: the
    /// one its containing block ends in.
    size_t _lastOutOfFlowSet {0};

    /// @brief The boxes with cloned decorations being laid out, from the outermost.
    List<Clone> _clones;

    /// @brief The innermost box being laid out that ends in the column it starts in, whatever is in it.
    Maybe<Confinement> _confinement {};

  public:
    /// @brief The flow of a container with @p columnCount columns, in @p setCount sets, in a content box
    /// @p availableHeight high, if that's definite (or 0), and @p maximumHeight at most, which are balanced
    /// if @p isBalanced.
    /// @param roomBelow How much room there is below an offset in the content box in the column the container
    /// is in, if it's in one.
    ColumnFlow(uint32 columnCount, size_t setCount, LayoutUnit availableHeight,
               Maybe<LayoutUnit> maximumHeight, bool isBalanced, RoomBelow roomBelow = {}) noexcept;

    KRYS_NODISCARD Span<const Set> Sets() const noexcept
    {
      return _sets;
    }

    /// @brief Gets ready to lay the flow out from its start.
    void BeginPass() noexcept;

    /// @brief Finds each set's column height from the layout just done; whether one changed, so that the
    /// flow has to be laid out again.
    KRYS_NODISCARD bool EndPass() noexcept;

    /// @brief Starts the set at @p index with what comes next, ending the one before it: at @p offset, or
    /// below what has come if that reaches further down. Returns where it starts.
    KRYS_NODISCARD LayoutUnit BeginSet(size_t index, LayoutUnit offset) noexcept;

    /// @brief Ends the last set at @p offset, or below what has come if that reaches further down.
    void EndFlow(LayoutUnit offset) noexcept;

    /// @brief Puts the columns of the set at @p index at @p top, from the top of the content box: they have
    /// the height below it.
    void PlaceSet(size_t index, LayoutUnit top) noexcept;

    /// @brief How high the last row of the set at @p index is: its columns, or if they fill what room there
    /// is, rather than the container's height, what's in them.
    KRYS_NODISCARD LayoutUnit LastRowHeight(size_t index) const noexcept;

    /// @brief How high the first column of the set at @p index would have to be for what comes first in it,
    /// if that overflows it.
    KRYS_NODISCARD Maybe<LayoutUnit> NeededByFirstColumn(size_t index) const noexcept;

    /// @brief Takes something @p height high that can't break, at @p offset, with @p appeal to a break before
    /// it, if that's where it goes. Returns where it goes: if that's elsewhere, it's yet to be taken, and may
    /// be another height there.
    /// @param appealInColumnBefore The appeal to that break if what's above it in its column were in the
    /// column before, when that's not the same.
    /// @param lessRoomBefore How much lower what's in the column so far would be in the column before.
    KRYS_NODISCARD LayoutUnit TryPlace(LayoutUnit offset, LayoutUnit height, BreakAppeal appeal,
                                       Maybe<BreakAppeal> appealInColumnBefore = null,
                                       LayoutUnit lessRoomBefore = {}) noexcept;

    /// @brief Has what comes next, in flows parallel to each other, go from @p offset to the next column, for
    /// want of the room that @p shortOfRoom says, with @p appeal; or has the flow restart. Returns where it
    /// goes.
    KRYS_NODISCARD LayoutUnit LeaveColumn(LayoutUnit offset, BreakAppeal appeal,
                                          const FloatExtent &shortOfRoom) noexcept;

    /// @brief Whether there's a better place to break in the column so far than one that `break-before` or
    /// `break-after` avoids.
    KRYS_NODISCARD bool HasBreakBetterThanAvoided() const noexcept;

    /// @brief Takes something as TryPlace does that's @p height high wherever it goes. Returns where it goes.
    KRYS_NODISCARD LayoutUnit Place(LayoutUnit offset, LayoutUnit height, BreakAppeal appeal) noexcept;

    /// @brief Takes the part of a box from @p top to @p bottom with nothing in it, which can break anywhere:
    /// all there is in it if @p isWhole, with @p spaceBelow for its bottom border and padding. Returns where
    /// it ends.
    KRYS_NODISCARD LayoutUnit Fill(LayoutUnit top, LayoutUnit bottom, bool isWhole = false,
                                   LayoutUnit spaceBelow = 0_lu) noexcept;

    /// @brief Where the flow goes on after what has come to it, which reaches down to @p offset: there, or in
    /// the next column if it overflows its own.
    KRYS_NODISCARD LayoutUnit Continue(LayoutUnit offset) const noexcept;

    /// @brief Has what's cloned below a box's content, which ends at @p offset, overflow the column if
    /// there's no room for its @p height, as the next column would have it too. Returns whether it's below
    /// what overflows the column.
    bool OverflowWithClonedSpace(LayoutUnit offset, LayoutUnit height) noexcept;

    /// @brief How much of the column is left below what came last, where that takes all of it, up to
    /// @p offset, for having overflowed what cloned decorations leave of it.
    KRYS_NODISCARD LayoutUnit RoomAfterOverflow(LayoutUnit offset) const noexcept;

    /// @brief Goes on from @p offset, above how far what came last reaches: the end of a box that its content
    /// overflows. Returns where that is, which isn't before the set it's in.
    KRYS_NODISCARD LayoutUnit ReturnTo(LayoutUnit offset) noexcept;

    /// @brief Has what has come since @p start, in a box that clips its overflow and ends at @p bottom, not
    /// count below that.
    void ClipSince(const Position &start, LayoutUnit bottom) noexcept;

    /// @brief Breaks the flow after what has come to it, which reaches down to @p offset. Returns where it
    /// goes on, or null if nothing has come since the last forced break, or the start of the set.
    KRYS_NODISCARD Maybe<LayoutUnit> ForceBreak(LayoutUnit offset) noexcept;

    /// @brief Where a margin from @p top to @p bottom ends: at the top of the next column if it reaches that,
    /// and at its own top after an unforced break.
    /// @see https://drafts.csswg.org/css-break-3/#break-margins
    KRYS_NODISCARD LayoutUnit EndOfMargin(LayoutUnit top, LayoutUnit bottom) const noexcept;

    /// @brief Whether a column starts at @p offset, the first of its set aside.
    KRYS_NODISCARD bool StartsColumn(LayoutUnit offset) const noexcept;

    /// @brief Where the column that starts at @p offset, or has it further down, ends.
    KRYS_NODISCARD LayoutUnit EndOfColumnAt(LayoutUnit offset) const noexcept;

    /// @brief How far down what has come to its set reaches, with what overflows it and floats.
    KRYS_NODISCARD LayoutUnit LowestBottom() const noexcept
    {
      return std::max(_position._lowestBottom, _position._lowestFloatBottom);
    }

    /// @brief The top of the column after the one that @p offset is in, whatever is skipped or cloned there.
    KRYS_NODISCARD LayoutUnit NextColumnTopAt(LayoutUnit offset) const noexcept;

    /// @brief Where the content of the column after the one at @p offset starts.
    KRYS_NODISCARD LayoutUnit StartOfColumnAfter(LayoutUnit offset) const noexcept;

    /// @brief Whether a line at @p offset is the first in its column, below borders and padding at most, and
    /// that isn't the first of its set.
    KRYS_NODISCARD bool IsFirstLineOfLaterColumn(LayoutUnit offset) const noexcept;

    /// @brief Notes that a line has come to the column.
    void TakeLine() noexcept
    {
      _position._hasLine = true;
    }

    /// @brief Which column set the flow has got to.
    KRYS_NODISCARD size_t CurrentSetIndex() const noexcept
    {
      return _position._set;
    }

    /// @brief Whether a column starts at @p offset, even the first of its set.
    KRYS_NODISCARD bool IsAtColumnTop(LayoutUnit offset) const noexcept;

    /// @brief The column that it has got to, which what came last is in, or ends in.
    KRYS_NODISCARD Column CurrentColumn() const noexcept;

    /// @brief Starts the content of a box, at @p top, that has @p above over it and @p below under it in each
    /// of its columns, and is @p height high if that's given: with what's cloned if @p isHeightWhole.
    /// @see https://drafts.csswg.org/css-break-3/#break-decoration
    void BeginClone(LayoutUnit above, LayoutUnit below, LayoutUnit top, Maybe<LayoutUnit> height,
                    bool isHeightWhole) noexcept;

    /// @brief Starts a box that leaves @p skips to floats, until its clone ends.
    void BeginSkipping(List<Skip> skips) noexcept;

    /// @brief Where the content box of the last such box to start ends, if it has a height.
    KRYS_NODISCARD Maybe<LayoutUnit> EndOfLastClone() const noexcept;

    /// @brief Ends the last such boxes to start, but for the first @p count.
    void EndClones(size_t count) noexcept;

    KRYS_NODISCARD size_t CloneCount() const noexcept
    {
      return _clones.size();
    }

    /// @brief How high what's in the flow from @p top to @p bottom is, without what's cloned between.
    KRYS_NODISCARD LayoutUnit HeightBetween(LayoutUnit top, LayoutUnit bottom) const noexcept;

    /// @brief Where something @p height high from @p top on ends in the flow, with what's cloned between.
    KRYS_NODISCARD LayoutUnit EndOfHeight(LayoutUnit top, LayoutUnit height) const noexcept;

    /// @brief Starts a box with `break-inside: avoid`, whose content comes next: next to what's outside it,
    /// its break points are ones to avoid.
    void BeginAvoidingBreaks() noexcept;

    /// @brief Ends the last such box to start.
    void EndAvoidingBreaks() noexcept;

    /// @brief Starts the content of a box, which has the flow break nowhere before that if @p isConfined:
    /// the box ends in the column it starts in. Returns what to give `EndConfinement`.
    KRYS_NODISCARD Maybe<Confinement> BeginConfinement(bool isConfined) noexcept;

    /// @brief Whether what comes next is in a box that ends in the column the flow has got to.
    KRYS_NODISCARD bool IsConfined() const noexcept;

    void EndConfinement(Maybe<Confinement> outer) noexcept
    {
      _confinement = outer;
    }

    /// @brief Starts the flow of a float's content, from the top of its margin box at @p offset: a flow
    /// parallel to the one around it, that breaks by itself.
    /// @see https://drafts.csswg.org/css-break-3/#parallel-flows
    KRYS_NODISCARD FloatStart BeginFloat(LayoutUnit offset) noexcept;

    /// @brief Ends the float started at @p start, and goes on from there with what's around it, which it's
    /// yet to be taken into.
    KRYS_NODISCARD FloatExtent EndFloat(FloatStart start) noexcept;

    /// @brief Whether the columns have a height yet at @p offset; while they're first balanced, they haven't.
    KRYS_NODISCARD bool HasColumnHeightAt(LayoutUnit offset) const noexcept;

    /// @brief Whether the columns at @p offset are being balanced.
    KRYS_NODISCARD bool IsBalancingAt(LayoutUnit offset) const noexcept;

    /// @brief Starts the flow of an absolutely positioned box's content at @p offset, which may be in a
    /// column before the one the flow has got to. Nothing that comes to it matters to the flow around it.
    KRYS_NODISCARD FloatStart BeginOutOfFlow(LayoutUnit offset) noexcept;

    /// @brief Puts what an absolutely positioned box starts with, @p height high, at @p offset, even if it
    /// overflows its column there.
    LayoutUnit Stay(LayoutUnit offset, LayoutUnit height) noexcept;

    /// @brief Goes back to the flow around an absolutely positioned box, to @p start.
    void EndOutOfFlow(FloatStart start) noexcept;

    /// @brief Takes how much higher the column would have had to be for something in the float that reached
    /// as far as @p extent, which is laid out again further down.
    void TakeShortage(const FloatExtent &extent) noexcept
    {
      RecordShortage(extent._shortage.value_or(0_lu));
    }

    /// @brief Takes into account that something parallel to what's around it overflows a column, which ends
    /// at
    /// @p columnBottom, by @p overflow.
    void TakeOverflow(LayoutUnit columnBottom, LayoutUnit overflow) noexcept
    {
      _overflows.push_back({columnBottom, columnBottom + overflow});
    }

    /// @brief Takes a float reaching as far as @p extent into account. If it goes on to a later column than
    /// what's around it, that's a break in each box that both are in, which may avoid it.
    void TakeFloat(const FloatExtent &extent) noexcept;

    KRYS_NODISCARD Position CurrentPosition() const noexcept;

    /// @brief Forgets what has come since @p position, but for the breaks found.
    void GoBackTo(const Position &position) noexcept;

    KRYS_NODISCARD bool IsRestarting() const noexcept
    {
      return _position._restart.has_value();
    }

    /// @brief Whether it restarts from something that came after @p position.
    KRYS_NODISCARD bool RestartsAfter(const Position &position) const noexcept
    {
      return _position._restart && *_position._restart >= position._nextBreakPoint;
    }

    KRYS_NODISCARD const List<Break> &Breaks() const noexcept
    {
      return _breaks;
    }

    /// @brief Puts back the breaks found so far to @p breaks, as before a layout that doesn't count.
    void RestoreBreaks(List<Break> breaks) noexcept;

    /// @brief How much higher what has come since @p position is than what it takes of the flow, for what
    /// overflowed its column in it.
    KRYS_NODISCARD LayoutUnit OverflowSince(const Position &position) const noexcept;

    /// @brief Where something that reaches down to @p offset, counting all of what has overflowed its column
    /// since @p position, reaches in the flow.
    KRYS_NODISCARD LayoutUnit OffsetLessOverflowSince(const Position &position,
                                                      LayoutUnit offset) const noexcept;

    /// @brief How much further down its column something that has overflowed it since @p position reaches
    /// than
    /// @p offset, counting all of what has, or 0.
    KRYS_NODISCARD LayoutUnit OverflowBelow(const Position &position, LayoutUnit offset) const noexcept;

  private:
    KRYS_NODISCARD const Set &CurrentSet() const noexcept
    {
      return _sets[_position._set];
    }

    /// @brief Which set @p offset, in what's being laid out, is in: the one the flow has got to, or for an
    /// absolutely positioned box, one after it.
    KRYS_NODISCARD size_t SetIndexFor(LayoutUnit offset) const noexcept;

    /// @brief The top of the column of @p set that @p offset is in.
    KRYS_NODISCARD static LayoutUnit ColumnTopAt(const Set &set, LayoutUnit offset) noexcept;

    /// @brief The top of the column of @p set before the one that starts at @p columnTop.
    KRYS_NODISCARD static LayoutUnit ColumnTopBefore(const Set &set, LayoutUnit columnTop) noexcept;

    /// @brief The top of the column of the current set after the one that starts at @p columnTop.
    KRYS_NODISCARD LayoutUnit NextColumnTop(LayoutUnit columnTop) const noexcept;

    /// @brief Where content starts in the column of the current set that starts at @p columnTop.
    KRYS_NODISCARD LayoutUnit ColumnStart(LayoutUnit columnTop) const noexcept;

    /// @brief Where content starts in the column of the current set that starts at @p columnTop, below what
    /// boxes that start at its top clone above theirs too.
    KRYS_NODISCARD LayoutUnit FirstContentTop(LayoutUnit columnTop) const noexcept;

    /// @brief Where the room for content ends in the column of the current set that starts at @p columnTop.
    KRYS_NODISCARD LayoutUnit ColumnBottomFrom(LayoutUnit columnTop) const noexcept;

    /// @brief Whether the column it has got to is in its set's last row, which balancing goes by.
    KRYS_NODISCARD bool IsInLastRow() const noexcept;

    /// @brief How high the columns of the last row of the set at @p index may be, and whether that's for want
    /// of room.
    void LimitLastRow(size_t index) noexcept;

    /// @brief Goes on to another row of the set at @p index, in the next column of what its container is in.
    void AddRow(size_t index) noexcept;

    /// @brief The top of the column that something at @p offset comes to: no column before the current one.
    KRYS_NODISCARD LayoutUnit ColumnTopFor(LayoutUnit offset) const noexcept;

    /// @brief Goes on to the column starting at @p top, for something that the one before had @p roomBefore
    /// for, or for whatever's next if that's null; returns @p top.
    LayoutUnit EnterColumn(LayoutUnit top, Maybe<LayoutUnit> roomBefore) noexcept;

    /// @brief The last set that starts at @p offset or above it.
    KRYS_NODISCARD size_t SetAt(LayoutUnit offset) const noexcept;

    /// @brief Goes on to the column starting at @p top after a forced break, or the start of a set.
    LayoutUnit EnterColumnAfterForcedBreak(LayoutUnit top) noexcept;

    /// @brief Notes that something reaches down to @p bottom.
    void ReachTo(LayoutUnit bottom) noexcept;

    /// @brief Notes that something in the column that starts at @p columnTop overflows it, down to @p bottom.
    void AddOverflow(LayoutUnit columnTop, LayoutUnit bottom) noexcept;

    void AddBreakPoint(LayoutUnit offset, BreakAppeal appeal) noexcept;

    /// @brief Restarts the flow from the last of the current column's best break points, if they're better
    /// than a break with @p appeal before what comes next; or else has it break there. If that's at
    /// @p offset, the break points there are the same break. Returns whether it restarts.
    KRYS_NODISCARD bool FindsBetterBreak(BreakAppeal appeal, LayoutUnit shortage,
                                         Maybe<LayoutUnit> offset = null) noexcept;

    /// @brief Notes that the flow breaks with @p appeal.
    void RecordBreak(BreakAppeal appeal) noexcept;

    void RecordShortage(LayoutUnit shortage) noexcept;

    /// @brief Adds something reaching down to @p bottom to what comes first in its column, if there'd be no
    /// good place to break before it in the column before, or else ends that.
    void ExtendFirstRun(LayoutUnit offset, LayoutUnit bottom, BreakAppeal appeal) noexcept;

    void EndFirstRun() noexcept;

    /// @brief Ends the current set at @p bottom, keeping what balancing goes by for it.
    void EndSet(LayoutUnit bottom) noexcept;

    /// @brief `GoBackTo` from something in a parallel flow, which has the absolutely positioned boxes in it
    /// still count.
    void GoBackKeepingOutOfFlows(const Position &position) noexcept;

    /// @brief The most columns that balancing leaves a set with, rather than making them higher.
    KRYS_NODISCARD size_t MostColumns(const Set &set, const Balance &balance) const noexcept;

    /// @brief The height to try first for the columns of the last row of @p set: what its tallest run needs,
    /// after sharing the breaks that forced ones leave over.
    KRYS_NODISCARD LayoutUnit FirstBalancedHeight(const Set &set, const Balance &balance) const noexcept;
  };
}
