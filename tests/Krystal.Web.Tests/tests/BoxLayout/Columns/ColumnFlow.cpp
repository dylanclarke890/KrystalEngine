#include "Krystal.Web/BoxLayout/Columns/ColumnFlow.hpp"

#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include <initializer_list>
#include <utility>

namespace krys::web::layout::tests
{
  namespace
  {
    /// @brief The flow of a container with two columns 50 pixels high, filled one after the other, about to
    /// be laid out.
    KRYS_NODISCARD ColumnFlow FilledColumns()
    {
      ColumnFlow flow(2, 1, 50_lu, null, false);
      flow.BeginPass();
      return flow;
    }

    /// @brief The flow of a container with @p columnCount balanced columns, about to be laid out.
    KRYS_NODISCARD ColumnFlow BalancedColumns(uint32 columnCount, Maybe<LayoutUnit> maximumHeight = null)
    {
      ColumnFlow flow(columnCount, 1, 0_lu, maximumHeight, true);
      flow.BeginPass();
      return flow;
    }

    /// @brief Lays out lines 20 pixels high with nothing between them in @p flow until its columns are
    /// balanced; returns how high they are after each layout.
    KRYS_NODISCARD List<LayoutUnit> BalanceLines(ColumnFlow &flow, uint32 lineCount)
    {
      List<LayoutUnit> heights;
      for (auto isAgain = true; isAgain;)
      {
        flow.BeginPass();
        auto bottom = 0_lu;
        for (uint32 index = 0; index < lineCount; ++index)
        {
          bottom = flow.Place(bottom, 20_lu, index ? BreakAppeal::Allowed : BreakAppeal::LastResort) + 20_lu;
        }
        flow.EndFlow(bottom);
        isAgain = flow.EndPass();
        heights.push_back(flow.Sets().front().ColumnHeight);
      }
      return heights;
    }
  }

  TEST_CASE("ColumnFlow: what doesn't fit in a column goes to the next",
            "[Layout][ColumnFlow][css-multicol-1:cf]")
  {
    auto flow = FilledColumns();
    CHECK(flow.TryPlace(0_lu, 20_lu, BreakAppeal::LastResort) == 0_lu);
    CHECK(flow.TryPlace(20_lu, 20_lu, BreakAppeal::Allowed) == 20_lu);
    // It's yet to be placed there, where it may be another height.
    CHECK(flow.TryPlace(40_lu, 20_lu, BreakAppeal::Allowed) == 50_lu);
    CHECK(flow.TryPlace(50_lu, 30_lu, BreakAppeal::Allowed) == 50_lu);
    CHECK(flow.Place(80_lu, 30_lu, BreakAppeal::Allowed) == 100_lu);
    CHECK_FALSE(flow.IsRestarting());
    CHECK(flow.StartsColumn(50_lu));
    CHECK(flow.StartsColumn(100_lu));
    CHECK_FALSE(flow.StartsColumn(0_lu));
    CHECK_FALSE(flow.StartsColumn(80_lu));
    flow.EndFlow(130_lu);
    CHECK(flow.Sets().front().ColumnCount() == 3);
    CHECK_FALSE(flow.EndPass());
  }

  TEST_CASE("ColumnFlow: the flow breaks at the best break point in the column",
            "[Layout][ColumnFlow][css-break-3:unforced-breaks]")
  {
    using enum BreakAppeal;

    struct Case
    {
      /// @brief The appeals of break points 10 pixels apart, from 10 pixels down, and of what doesn't fit.
      std::initializer_list<BreakAppeal> Before;
      BreakAppeal Last;

      /// @brief Where it's to break, or nothing if it's right before what doesn't fit.
      Maybe<LayoutUnit> Expected;
    };

    for (const auto &[before, last, expected] : std::initializer_list<Case> {
           {{Allowed, Allowed, Allowed}, Allowed, null},
           {{Allowed, Allowed, TooFewLines}, TooFewLines, 20_lu},
           {{Allowed, TooFewLines, Avoided}, LastResort, 10_lu},
           {{TooFewLines, Avoided, LastResort}, Avoided, 10_lu},
           {{LastResort, Avoided, LastResort}, LastResort, 20_lu},
           {{LastResort, Avoided, Avoided}, Avoided, null},
           {{LastResort, LastResort, LastResort}, LastResort, null},
         })
    {
      auto flow = FilledColumns();
      List<ColumnFlow::Position> positions;
      CHECK(flow.Place(0_lu, 10_lu, LastResort) == 0_lu);
      auto offset = 10_lu;
      for (auto appeal : before)
      {
        positions.push_back(flow.CurrentPosition());
        CHECK(flow.Place(offset, 10_lu, appeal) == offset);
        offset += 10_lu;
      }
      auto placed = flow.Place(offset, 20_lu, last);
      CHECK(flow.IsRestarting() == expected.has_value());
      if (!expected)
      {
        CHECK(placed == 50_lu);
        continue;
      }
      // It restarts from what comes after the position right before that one, and no later.
      auto index = static_cast<size_t>(((*expected).ToInt() - 10) / 10);
      CHECK(flow.RestartsAfter(positions[index]));
      CHECK((index + 1 == positions.size() || !flow.RestartsAfter(positions[index + 1])));
      flow.GoBackTo(positions[index]);
      CHECK_FALSE(flow.IsRestarting());
      CHECK(flow.Place(*expected, 10_lu, *(before.begin() + index)) == 50_lu);
      CHECK(flow.Place(60_lu, 10_lu, TooFewLines) == 60_lu);
      CHECK_FALSE(flow.IsRestarting());
    }
  }

  TEST_CASE("ColumnFlow: only break points in the current column count",
            "[Layout][ColumnFlow][css-break-3:unforced-breaks]")
  {
    auto flow = FilledColumns();
    CHECK(flow.Place(0_lu, 20_lu, BreakAppeal::LastResort) == 0_lu);
    CHECK(flow.Place(20_lu, 20_lu, BreakAppeal::Allowed) == 20_lu);
    CHECK(flow.Place(40_lu, 20_lu, BreakAppeal::Allowed) == 50_lu);
    // Nor does what's at the column's top, as breaking before that gets nowhere.
    CHECK(flow.Place(70_lu, 40_lu, BreakAppeal::Avoided) == 100_lu);
    CHECK_FALSE(flow.IsRestarting());
  }

  TEST_CASE("ColumnFlow: nothing counts while the flow restarts", "[Layout][ColumnFlow]")
  {
    auto flow = FilledColumns();
    CHECK(flow.Place(0_lu, 20_lu, BreakAppeal::LastResort) == 0_lu);
    auto position = flow.CurrentPosition();
    CHECK(flow.Place(20_lu, 20_lu, BreakAppeal::Allowed) == 20_lu);
    CHECK(flow.Place(40_lu, 20_lu, BreakAppeal::LastResort) == 40_lu);
    REQUIRE(flow.RestartsAfter(position));
    auto restarting = flow.CurrentPosition();
    CHECK_FALSE(flow.RestartsAfter(restarting));
    CHECK(flow.Place(60_lu, 70_lu, BreakAppeal::Allowed) == 60_lu);
    CHECK(flow.Fill(130_lu, 200_lu) == 200_lu);
    CHECK(flow.Continue(200_lu) == 200_lu);
    CHECK(flow.EndOfMargin(200_lu, 300_lu) == 300_lu);
    CHECK(flow.ReturnTo(20_lu) == 20_lu);
    CHECK_FALSE(flow.ForceBreak(200_lu));
    flow.GoBackTo(restarting);
    CHECK(flow.RestartsAfter(position));
    CHECK(flow.Breaks().size() == 1);
    CHECK(flow.Breaks().front().Offset == 20_lu);
    // Breaks found in a layout that doesn't count are taken back.
    flow.GoBackTo(position);
    flow.RestoreBreaks({});
    CHECK(flow.Place(20_lu, 20_lu, BreakAppeal::Allowed) == 20_lu);
  }

  TEST_CASE("ColumnFlow: breaks found earlier stay until one before them is",
            "[Layout][ColumnFlow][css-break-3:unforced-breaks]")
  {
    auto flow = FilledColumns();
    auto start = flow.CurrentPosition();
    auto layOut = [&](LayoutUnit lastHeight)
    {
      auto bottom = 0_lu;
      auto place = [&](LayoutUnit height, BreakAppeal appeal)
      {
        bottom = flow.Place(bottom, height, appeal);
        auto top = bottom;
        bottom += height;
        return top;
      };
      (void)place(20_lu, BreakAppeal::LastResort);
      (void)place(20_lu, BreakAppeal::Allowed);
      auto first = place(20_lu, BreakAppeal::Avoided);
      (void)place(10_lu, BreakAppeal::Allowed);
      auto second = place(lastHeight, BreakAppeal::Avoided);
      return std::pair {first, second};
    };
    (void)layOut(20_lu);
    REQUIRE(flow.RestartsAfter(start));
    flow.GoBackTo(start);
    CHECK(flow.Breaks().size() == 1);
    // The first break is taken; then a second is found, in the next column.
    (void)layOut(20_lu);
    REQUIRE(flow.RestartsAfter(start));
    CHECK(flow.Breaks().size() == 2);
    flow.GoBackTo(start);
    CHECK(layOut(20_lu) == std::pair {70_lu, 110_lu});
    CHECK_FALSE(flow.IsRestarting());
  }

  TEST_CASE("ColumnFlow: something higher than a column starts one and overflows it",
            "[Layout][ColumnFlow][css-break-3:monolithic]")
  {
    auto flow = FilledColumns();
    auto start = flow.CurrentPosition();
    CHECK(flow.Place(0_lu, 10_lu, BreakAppeal::LastResort) == 0_lu);
    CHECK(flow.Place(10_lu, 70_lu, BreakAppeal::Allowed) == 50_lu);
    // What comes after it goes on in the next column, wherever it is.
    CHECK(flow.Continue(120_lu) == 100_lu);
    CHECK(flow.OverflowSince(start) == 20_lu);
    CHECK(flow.OffsetLessOverflowSince(start, 80_lu) == 80_lu);
    CHECK(flow.OffsetLessOverflowSince(start, 110_lu) == 100_lu);
    CHECK(flow.OffsetLessOverflowSince(start, 130_lu) == 110_lu);
    auto after = flow.CurrentPosition();
    CHECK(flow.OverflowSince(after) == 0_lu);
    CHECK(flow.Place(120_lu, 10_lu, BreakAppeal::LastResort) == 100_lu);
    CHECK(flow.Continue(110_lu) == 110_lu);
    CHECK_FALSE(flow.IsRestarting());
  }

  TEST_CASE("ColumnFlow: how far something higher than its column reaches past what it's in",
            "[Layout][ColumnFlow][css-break-3:box-splitting]")
  {
    // Offsets count all of the height of what's before them.
    auto flow = FilledColumns();
    auto start = flow.CurrentPosition();
    CHECK(flow.Place(0_lu, 70_lu, BreakAppeal::LastResort) == 0_lu);
    CHECK(flow.OverflowBelow(start, 30_lu) == 40_lu);
    CHECK(flow.OverflowBelow(start, 60_lu) == 10_lu);
    CHECK(flow.OverflowBelow(start, 70_lu) == 0_lu);
    CHECK(flow.OverflowBelow(flow.CurrentPosition(), 30_lu) == 0_lu);
    CHECK(flow.Place(50_lu, 80_lu, BreakAppeal::Allowed) == 50_lu);
    CHECK(flow.OverflowBelow(start, 60_lu) == 10_lu);
    CHECK(flow.OverflowBelow(start, 100_lu) == 50_lu);
    CHECK(flow.OverflowBelow(start, 160_lu) == 0_lu);
    // Not in the columns before its own.
    flow = FilledColumns();
    CHECK(flow.Place(0_lu, 20_lu, BreakAppeal::LastResort) == 0_lu);
    CHECK(flow.Place(20_lu, 70_lu, BreakAppeal::Allowed) == 50_lu);
    CHECK(flow.OverflowBelow(start, 40_lu) == 0_lu);
    CHECK(flow.OverflowBelow(start, 60_lu) == 60_lu);
  }

  TEST_CASE("ColumnFlow: the column that what came last is in", "[Layout][ColumnFlow]")
  {
    using Column = ColumnFlow::Column;
    auto flow = FilledColumns();
    CHECK(flow.CurrentColumn() == Column {0, 0});
    CHECK(flow.Place(0_lu, 50_lu, BreakAppeal::LastResort) == 0_lu);
    CHECK(flow.CurrentColumn() == Column {0, 0});
    // Something with no height fits at the end of it, and what has one starts the next at the same offset.
    CHECK(flow.Place(50_lu, 0_lu, BreakAppeal::Allowed) == 50_lu);
    CHECK(flow.CurrentColumn() == Column {0, 0});
    CHECK(flow.Place(50_lu, 70_lu, BreakAppeal::Allowed) == 50_lu);
    CHECK(flow.CurrentColumn() == Column {0, 1});
    // But not after something higher than it.
    CHECK(flow.Place(120_lu, 0_lu, BreakAppeal::Allowed) == 100_lu);
    CHECK(flow.CurrentColumn() == Column {0, 2});
    CHECK(flow.Fill(100_lu, 230_lu) == 230_lu);
    CHECK(flow.CurrentColumn() == Column {0, 4});
    CHECK(flow.ReturnTo(110_lu) == 110_lu);
    CHECK(flow.CurrentColumn() == Column {0, 2});
    // The columns before a spanner are balanced, so everything is in one until they have a height.
    flow = ColumnFlow(2, 2, 50_lu, null, false);
    flow.BeginPass();
    CHECK(flow.Place(0_lu, 120_lu, BreakAppeal::LastResort) == 0_lu);
    CHECK(flow.CurrentColumn() == Column {0, 0});
    CHECK(flow.BeginSet(1, 120_lu) == 120_lu);
    CHECK(flow.CurrentColumn() == Column {1, 0});
    CHECK(flow.Place(120_lu, 40_lu, BreakAppeal::LastResort) == 120_lu);
    CHECK(flow.Place(160_lu, 20_lu, BreakAppeal::Allowed) == 170_lu);
    CHECK(flow.CurrentColumn() == Column {1, 1});
    CHECK(Column {1, 0} > Column {0, 4});
  }

  TEST_CASE("ColumnFlow: empty boxes after forced breaks have columns",
            "[Layout][ColumnFlow][css-break-3:forced-breaks]")
  {
    // Their runs leave fewer columns to share the others over.
    auto flow = BalancedColumns(3);
    auto layOut = [&]
    {
      CHECK(flow.Place(0_lu, 20_lu, BreakAppeal::LastResort) == 0_lu);
      CHECK(flow.Place(20_lu, 20_lu, BreakAppeal::Allowed) == 20_lu);
      auto next = flow.ForceBreak(40_lu);
      REQUIRE(next);
      CHECK(flow.Place(*next, 0_lu, BreakAppeal::Allowed) == *next);
      auto last = flow.ForceBreak(*next);
      REQUIRE(last);
      CHECK(flow.Place(*last, 0_lu, BreakAppeal::Allowed) == *last);
      flow.EndFlow(*last);
      return flow.EndPass();
    };
    CHECK(layOut());
    CHECK(flow.Sets().front().ColumnHeight == 40_lu);
    flow.BeginPass();
    CHECK_FALSE(layOut());
    CHECK(flow.Sets().front().ColumnCount() == 3);
  }

  TEST_CASE("ColumnFlow: a break where a column ends comes by itself",
            "[Layout][ColumnFlow][css-break-3:unforced-breaks]")
  {
    auto flow = FilledColumns();
    CHECK(flow.Place(0_lu, 30_lu, BreakAppeal::LastResort) == 0_lu);
    auto position = flow.CurrentPosition();
    CHECK(flow.Place(30_lu, 20_lu, BreakAppeal::Allowed) == 30_lu);
    SECTION("unless there's a better one")
    {
      CHECK(flow.Place(50_lu, 20_lu, BreakAppeal::Avoided) == 50_lu);
      CHECK(flow.RestartsAfter(position));
      flow.GoBackTo(position);
      CHECK(flow.Place(30_lu, 20_lu, BreakAppeal::Allowed) == 50_lu);
      CHECK(flow.Place(70_lu, 20_lu, BreakAppeal::Avoided) == 70_lu);
    }
    SECTION("the best of those there")
    {
      // A box with no border or padding, and the first line in it.
      CHECK(flow.Place(50_lu, 0_lu, BreakAppeal::Allowed) == 50_lu);
      CHECK(flow.Place(50_lu, 20_lu, BreakAppeal::LastResort) == 50_lu);
      CHECK_FALSE(flow.IsRestarting());
    }
    SECTION("not before something with no height")
    {
      // @see https://drafts.csswg.org/css-break-3/#best-breaks
      CHECK(flow.Place(50_lu, 0_lu, BreakAppeal::Avoided) == 50_lu);
      CHECK_FALSE(flow.IsRestarting());
      flow.EndFlow(50_lu);
      CHECK(flow.Sets().front().ColumnCount() == 1);
    }
  }

  TEST_CASE("ColumnFlow: what can break anywhere does", "[Layout][ColumnFlow][css-break-3:possible-breaks]")
  {
    auto flow = FilledColumns();
    auto start = flow.CurrentPosition();
    CHECK(flow.Place(0_lu, 10_lu, BreakAppeal::LastResort) == 0_lu);
    SECTION("over columns")
    {
      CHECK(flow.Fill(10_lu, 130_lu) == 130_lu);
      CHECK(flow.Place(130_lu, 10_lu, BreakAppeal::LastResort) == 130_lu);
      CHECK(flow.Place(140_lu, 20_lu, BreakAppeal::Allowed) == 150_lu);
      CHECK_FALSE(flow.IsRestarting());
    }
    SECTION("to a column's end")
    {
      CHECK(flow.Fill(10_lu, 50_lu) == 50_lu);
      CHECK(flow.Place(50_lu, 0_lu, BreakAppeal::Allowed) == 50_lu);
      CHECK(flow.ForceBreak(50_lu) == 50_lu);
    }
    SECTION("nothing")
    {
      CHECK(flow.Fill(10_lu, 10_lu) == 10_lu);
      CHECK(flow.Fill(10_lu, 5_lu) == 5_lu);
      CHECK(flow.Place(10_lu, 50_lu, BreakAppeal::Allowed) == 50_lu);
    }
    SECTION("after something too high")
    {
      CHECK(flow.Place(10_lu, 60_lu, BreakAppeal::Allowed) == 50_lu);
      CHECK(flow.Fill(110_lu, 130_lu) == 120_lu);
    }
    SECTION("but not right at the start of a box with something above it")
    {
      // A box with a top border that fills the column, then the empty box in it.
      auto position = flow.CurrentPosition();
      CHECK(flow.Place(10_lu, 40_lu, BreakAppeal::Allowed) == 10_lu);
      CHECK(flow.Place(50_lu, 0_lu, BreakAppeal::LastResort) == 50_lu);
      (void)flow.Fill(50_lu, 70_lu);
      CHECK(flow.RestartsAfter(position));
      CHECK(flow.Breaks().front().Offset == 10_lu);
    }
    SECTION("nor in a box that avoids breaks, if there's a better place")
    {
      auto position = flow.CurrentPosition();
      CHECK(flow.Place(10_lu, 0_lu, BreakAppeal::Allowed) == 10_lu);
      flow.BeginAvoidingBreaks();
      (void)flow.Fill(10_lu, 60_lu);
      flow.EndAvoidingBreaks();
      REQUIRE(flow.RestartsAfter(position));
      flow.GoBackTo(position);
      CHECK(flow.Place(10_lu, 0_lu, BreakAppeal::Allowed) == 50_lu);
      flow.BeginAvoidingBreaks();
      CHECK(flow.Fill(50_lu, 170_lu) == 170_lu);
      flow.EndAvoidingBreaks();
      CHECK_FALSE(flow.RestartsAfter(start));
    }
  }

  TEST_CASE("ColumnFlow: break points in a box that avoids breaks",
            "[Layout][ColumnFlow][css-break-3:break-within]")
  {
    auto flow = FilledColumns();
    CHECK(flow.Place(0_lu, 10_lu, BreakAppeal::LastResort) == 0_lu);
    auto beforeBox = flow.CurrentPosition();
    CHECK(flow.Place(10_lu, 0_lu, BreakAppeal::TooFewLines) == 10_lu);
    auto inBox = flow.CurrentPosition();
    SECTION("aren't as good as one before it")
    {
      flow.BeginAvoidingBreaks();
      CHECK(flow.Place(10_lu, 20_lu, BreakAppeal::LastResort) == 10_lu);
      CHECK(flow.Place(30_lu, 10_lu, BreakAppeal::Allowed) == 30_lu);
      (void)flow.Place(40_lu, 20_lu, BreakAppeal::Allowed);
      CHECK(flow.RestartsAfter(beforeBox));
      CHECK_FALSE(flow.RestartsAfter(inBox));
      flow.EndAvoidingBreaks();
    }
    SECTION("aren't as good as one before it to what comes after it either")
    {
      flow.BeginAvoidingBreaks();
      CHECK(flow.Place(10_lu, 20_lu, BreakAppeal::LastResort) == 10_lu);
      CHECK(flow.Place(30_lu, 10_lu, BreakAppeal::Allowed) == 30_lu);
      flow.EndAvoidingBreaks();
      (void)flow.Place(40_lu, 20_lu, BreakAppeal::Avoided);
      CHECK(flow.RestartsAfter(beforeBox));
      CHECK_FALSE(flow.RestartsAfter(inBox));
    }
    SECTION("are as good as ever next to each other")
    {
      // The box is at the top of a column, so it has to break.
      CHECK(flow.Fill(10_lu, 60_lu) == 60_lu);
      flow.BeginAvoidingBreaks();
      CHECK(flow.Place(60_lu, 10_lu, BreakAppeal::Allowed) == 60_lu);
      auto position = flow.CurrentPosition();
      CHECK(flow.Place(70_lu, 10_lu, BreakAppeal::Allowed) == 70_lu);
      CHECK(flow.Place(80_lu, 10_lu, BreakAppeal::Avoided) == 80_lu);
      flow.BeginAvoidingBreaks();
      CHECK(flow.Place(90_lu, 5_lu, BreakAppeal::Allowed) == 90_lu);
      (void)flow.Place(95_lu, 10_lu, BreakAppeal::Allowed);
      flow.EndAvoidingBreaks();
      flow.EndAvoidingBreaks();
      REQUIRE(flow.RestartsAfter(position));
      CHECK(flow.Breaks().front().Offset == 70_lu);
    }
  }

  TEST_CASE("ColumnFlow: forced breaks", "[Layout][ColumnFlow][css-break-3:forced-breaks]")
  {
    auto flow = FilledColumns();
    SECTION("start the next column, unless nothing's come since the last")
    {
      CHECK_FALSE(flow.ForceBreak(0_lu));
      CHECK(flow.Place(0_lu, 10_lu, BreakAppeal::LastResort) == 0_lu);
      CHECK(flow.ForceBreak(10_lu) == 50_lu);
      CHECK_FALSE(flow.ForceBreak(50_lu));
      CHECK(flow.Place(50_lu, 0_lu, BreakAppeal::Allowed) == 50_lu);
      CHECK(flow.ForceBreak(50_lu) == 100_lu);
      CHECK(flow.Place(100_lu, 50_lu, BreakAppeal::Allowed) == 100_lu);
      CHECK(flow.ForceBreak(150_lu) == 150_lu);
    }
    SECTION("come after something too high too")
    {
      CHECK(flow.Place(0_lu, 60_lu, BreakAppeal::LastResort) == 0_lu);
      CHECK(flow.ForceBreak(60_lu) == 50_lu);
    }
    SECTION("aren't repeated for the margin after them")
    {
      // What's below it would fit without it, but not with it: it breaks where it can instead.
      CHECK(flow.Place(0_lu, 10_lu, BreakAppeal::LastResort) == 0_lu);
      CHECK(flow.ForceBreak(10_lu) == 50_lu);
      CHECK(flow.Place(60_lu, 0_lu, BreakAppeal::Allowed) == 60_lu);
      CHECK(flow.Place(60_lu, 20_lu, BreakAppeal::LastResort) == 60_lu);
      CHECK(flow.Place(80_lu, 30_lu, BreakAppeal::Avoided) == 100_lu);
      CHECK_FALSE(flow.IsRestarting());
    }
  }

  TEST_CASE("ColumnFlow: margins end with their column", "[Layout][ColumnFlow][css-break-3:break-margins]")
  {
    auto flow = FilledColumns();
    // The first margin stays, but only as far as its column.
    CHECK(flow.EndOfMargin(0_lu, 10_lu) == 10_lu);
    CHECK(flow.EndOfMargin(0_lu, 70_lu) == 50_lu);
    CHECK(flow.Place(10_lu, 20_lu, BreakAppeal::LastResort) == 10_lu);
    CHECK(flow.EndOfMargin(30_lu, 40_lu) == 40_lu);
    CHECK(flow.EndOfMargin(30_lu, 60_lu) == 50_lu);
    CHECK(flow.EndOfMargin(30_lu, 20_lu) == 20_lu);
    // After an unforced break, none is left.
    CHECK(flow.Place(30_lu, 20_lu, BreakAppeal::Allowed) == 30_lu);
    CHECK(flow.EndOfMargin(50_lu, 60_lu) == 50_lu);
    CHECK(flow.TryPlace(50_lu, 20_lu, BreakAppeal::Allowed) == 50_lu);
    CHECK(flow.TryPlace(70_lu, 40_lu, BreakAppeal::Allowed) == 100_lu);
    CHECK(flow.EndOfMargin(100_lu, 110_lu) == 100_lu);
    CHECK(flow.Place(100_lu, 20_lu, BreakAppeal::Allowed) == 100_lu);
    CHECK(flow.EndOfMargin(120_lu, 130_lu) == 130_lu);
    // After a forced break, all of it is.
    CHECK(flow.ForceBreak(120_lu) == 150_lu);
    CHECK(flow.EndOfMargin(150_lu, 160_lu) == 160_lu);
  }

  TEST_CASE("ColumnFlow: what comes after a box its content overflows is right below the box",
            "[Layout][ColumnFlow][css-break-3:parallel-flows]")
  {
    auto flow = FilledColumns();
    CHECK(flow.Place(0_lu, 20_lu, BreakAppeal::LastResort) == 0_lu);
    auto position = flow.CurrentPosition();
    CHECK(flow.Place(20_lu, 10_lu, BreakAppeal::Allowed) == 20_lu);
    CHECK(flow.Place(30_lu, 10_lu, BreakAppeal::Allowed) == 30_lu);
    CHECK(flow.Place(40_lu, 60_lu, BreakAppeal::Allowed) == 50_lu);
    SECTION("in the column that ends in")
    {
      CHECK(flow.ReturnTo(25_lu) == 25_lu);
      CHECK(flow.Continue(25_lu) == 25_lu);
      CHECK(flow.Place(25_lu, 20_lu, BreakAppeal::Avoided) == 25_lu);
      // The break points in what overflows it don't count for that.
      (void)flow.Place(45_lu, 20_lu, BreakAppeal::Avoided);
      REQUIRE(flow.RestartsAfter(position));
      CHECK(flow.Breaks().front().Offset == 20_lu);
    }
    SECTION("at the end of that")
    {
      CHECK(flow.ReturnTo(50_lu) == 50_lu);
      CHECK(flow.EndOfMargin(50_lu, 60_lu) == 50_lu);
      CHECK(flow.Place(50_lu, 20_lu, BreakAppeal::Allowed) == 50_lu);
    }
  }

  TEST_CASE("ColumnFlow: balanced columns are as high as their content needs",
            "[Layout][ColumnFlow][css-multicol-1:cf]")
  {
    SECTION("evenly")
    {
      auto flow = BalancedColumns(2);
      CHECK(BalanceLines(flow, 6) == List<LayoutUnit> {60_lu, 60_lu});
      CHECK(flow.Sets().front().ColumnCount() == 2);
    }
    SECTION("or higher by the least that doesn't fit")
    {
      auto flow = BalancedColumns(3);
      CHECK(BalanceLines(flow, 7) == List<LayoutUnit> {LayoutUnit::FromFloatCeil(140.f / 3), 60_lu, 60_lu});
    }
    SECTION("up to a limit")
    {
      auto flow = BalancedColumns(2, 50_lu);
      CHECK(BalanceLines(flow, 6) == List<LayoutUnit> {50_lu, 50_lu});
      CHECK(flow.Sets().front().ColumnCount() == 3);
    }
    SECTION("or while something breaks where it shouldn't")
    {
      // A box that can break anywhere and one that shouldn't come apart from it.
      auto flow = BalancedColumns(3);
      List<LayoutUnit> heights;
      for (auto isAgain = true; isAgain;)
      {
        flow.BeginPass();
        flow.EndFlow(flow.Place(flow.Fill(0_lu, 40_lu), 20_lu, BreakAppeal::Avoided) + 20_lu);
        isAgain = flow.EndPass();
        heights.push_back(flow.Sets().front().ColumnHeight);
      }
      CHECK(heights == List<LayoutUnit> {20_lu, 40_lu, 60_lu, 60_lu});
    }
    SECTION("counting forced breaks")
    {
      // Two short runs and a long one, which has the breaks left over.
      auto flow = BalancedColumns(4);
      auto offset = flow.Place(0_lu, 10_lu, BreakAppeal::LastResort) + 10_lu;
      CHECK(flow.ForceBreak(offset) == 10_lu);
      offset = flow.Fill(10_lu, 100_lu);
      CHECK(flow.ForceBreak(offset) == 100_lu);
      flow.EndFlow(flow.Fill(100_lu, 110_lu));
      CHECK(flow.EndPass());
      CHECK(flow.Sets().front().ColumnHeight == 45_lu);
    }
    SECTION("with more forced breaks than columns")
    {
      auto flow = BalancedColumns(2);
      for (auto isAgain : {true, false})
      {
        flow.BeginPass();
        auto bottom = 0_lu;
        for (auto height : {10_lu, 20_lu, 40_lu})
        {
          bottom = flow.ForceBreak(bottom).value_or(bottom);
          bottom = flow.Place(bottom, height, BreakAppeal::Allowed) + height;
        }
        flow.EndFlow(bottom);
        CHECK(flow.EndPass() == isAgain);
        CHECK(flow.Sets().front().ColumnHeight == 40_lu);
      }
      CHECK(flow.Sets().front().ColumnCount() == 3);
    }
  }

  TEST_CASE("ColumnFlow: balanced columns are as high as what shouldn't break",
            "[Layout][ColumnFlow][css-multicol-1:cf]")
  {
    auto flow = BalancedColumns(3);
    CHECK(flow.Place(0_lu, 10_lu, BreakAppeal::LastResort) == 0_lu);
    SECTION("between places that avoid it")
    {
      CHECK(flow.Place(10_lu, 10_lu, BreakAppeal::Allowed) == 10_lu);
      CHECK(flow.Place(20_lu, 20_lu, BreakAppeal::Avoided) == 20_lu);
      CHECK(flow.Place(40_lu, 10_lu, BreakAppeal::TooFewLines) == 40_lu);
      flow.EndFlow(50_lu);
      CHECK(flow.EndPass());
      CHECK(flow.Sets().front().ColumnHeight == 40_lu);
    }
    SECTION("in a box that avoids it")
    {
      CHECK(flow.Place(10_lu, 0_lu, BreakAppeal::Allowed) == 10_lu);
      flow.BeginAvoidingBreaks();
      CHECK(flow.Place(10_lu, 10_lu, BreakAppeal::Allowed) == 10_lu);
      CHECK(flow.Fill(20_lu, 45_lu) == 45_lu);
      flow.EndAvoidingBreaks();
      flow.EndFlow(45_lu);
      CHECK(flow.EndPass());
      CHECK(flow.Sets().front().ColumnHeight == 35_lu);
    }
    SECTION("with the margin above what's first, even if that has no height")
    {
      auto empty = BalancedColumns(3);
      CHECK(empty.Place(30_lu, 0_lu, BreakAppeal::LastResort) == 30_lu);
      // Not the one above what's next.
      CHECK(empty.Place(80_lu, 0_lu, BreakAppeal::Allowed) == 80_lu);
      empty.EndFlow(80_lu);
      CHECK(empty.EndPass());
      CHECK(empty.Sets().front().ColumnHeight == 30_lu);
    }
    SECTION("but not what can break anywhere")
    {
      CHECK(flow.Fill(10_lu, 50_lu) == 50_lu);
      CHECK(flow.Place(50_lu, 10_lu, BreakAppeal::LastResort) == 50_lu);
      flow.EndFlow(60_lu);
      CHECK(flow.EndPass());
      CHECK(flow.Sets().front().ColumnHeight == 20_lu);
    }
  }

  TEST_CASE("ColumnFlow: what has to come together makes columns higher together",
            "[Layout][ColumnFlow][css-multicol-1:cf]")
  {
    // Balanced to 20 pixels. A box with a top border fills the third column after two are full, with the line
    // that has to be next to that: the columns have to be higher by both.
    auto flow = BalancedColumns(2);
    CHECK(flow.Fill(0_lu, 40_lu) == 40_lu);
    flow.EndFlow(40_lu);
    REQUIRE(flow.EndPass());
    REQUIRE(flow.Sets().front().ColumnHeight == 20_lu);
    flow.BeginPass();
    CHECK(flow.Fill(0_lu, 40_lu) == 40_lu);
    CHECK(flow.Place(40_lu, 3_lu, BreakAppeal::Allowed) == 40_lu);
    CHECK(flow.Place(43_lu, 10_lu, BreakAppeal::LastResort) == 43_lu);
    CHECK(flow.Place(53_lu, 5_lu, BreakAppeal::Allowed) == 53_lu);
    flow.EndFlow(58_lu);
    CHECK(flow.EndPass());
    CHECK(flow.Sets().front().ColumnHeight == 33_lu);
  }

  TEST_CASE("ColumnFlow: what could go back to the column before without what comes after it",
            "[Layout][ColumnFlow][css-multicol-1:cf][css-break-3:widows-orphans]")
  {
    auto height = [](Maybe<BreakAppeal> appealInColumnBefore)
    {
      auto flow = BalancedColumns(2);
      CHECK(flow.Place(0_lu, 100_lu, BreakAppeal::LastResort) == 0_lu);
      flow.EndFlow(100_lu);
      (void)flow.EndPass();
      flow.BeginPass();
      CHECK(flow.Place(0_lu, 90_lu, BreakAppeal::LastResort) == 0_lu);
      CHECK(flow.Place(90_lu, 20_lu, BreakAppeal::Allowed) == 100_lu);
      CHECK(flow.TryPlace(120_lu, 20_lu, BreakAppeal::TooFewLines, appealInColumnBefore) == 120_lu);
      CHECK(flow.Place(140_lu, 90_lu, BreakAppeal::Allowed) == 200_lu);
      flow.EndFlow(290_lu);
      CHECK(flow.EndPass());
      return flow.Sets().front().ColumnHeight;
    };
    // Its column can break before what comes after it in neither, or could in the one before.
    CHECK(height(null) == 130_lu);
    CHECK(height(BreakAppeal::Allowed) == 110_lu);
  }

  TEST_CASE("ColumnFlow: columns before and after spanners",
            "[Layout][ColumnFlow][css-multicol-1:column-span]")
  {
    // The ones before a spanner are balanced, and the last ones fill what's left of the height.
    ColumnFlow flow(2, 2, 100_lu, null, false);
    for (auto isAgain : {true, false})
    {
      flow.BeginPass();
      CHECK(flow.BeginSet(0, 0_lu) == 0_lu);
      CHECK(flow.Fill(0_lu, 40_lu) == 40_lu);
      CHECK(flow.BeginSet(1, 40_lu) == 40_lu);
      CHECK_FALSE(flow.StartsColumn(40_lu));
      CHECK(flow.EndOfMargin(40_lu, 45_lu) == 45_lu);
      CHECK(flow.Fill(40_lu, 200_lu) == 200_lu);
      flow.EndFlow(200_lu);
      flow.PlaceSet(1, 30_lu);
      CHECK(flow.EndPass() == isAgain);
      CHECK(flow.Sets()[0].FlowBottom == 40_lu);
      CHECK(flow.Sets()[0].ColumnHeight == 20_lu);
      CHECK(flow.Sets()[0].ColumnCount() == 2);
      CHECK(flow.Sets()[1].FlowTop == 40_lu);
      CHECK(flow.Sets()[1].ColumnHeight == 70_lu);
      CHECK(flow.Sets()[1].ColumnCount() == 3);
    }
    CHECK(flow.StartsColumn(20_lu));
    CHECK(flow.StartsColumn(110_lu));
  }

  TEST_CASE("ColumnFlow: what overflows a box has columns too",
            "[Layout][ColumnFlow][css-break-3:parallel-flows]")
  {
    SECTION("as many as it reaches")
    {
      auto flow = FilledColumns();
      CHECK(flow.Fill(0_lu, 120_lu) == 120_lu);
      CHECK(flow.ReturnTo(20_lu) == 20_lu);
      CHECK(flow.Place(20_lu, 20_lu, BreakAppeal::Allowed) == 20_lu);
      flow.EndFlow(40_lu);
      CHECK(flow.Sets().front().ColumnCount() == 3);
    }
    SECTION("but none for what's only too high for its own")
    {
      auto flow = FilledColumns();
      CHECK(flow.Place(0_lu, 120_lu, BreakAppeal::LastResort) == 0_lu);
      CHECK(flow.ReturnTo(20_lu) == 20_lu);
      flow.EndFlow(20_lu);
      CHECK(flow.Sets().front().ColumnCount() == 1);
    }
    SECTION("which are balanced with the rest")
    {
      // A box 20 pixels high with 80 pixels of lines in it.
      auto flow = BalancedColumns(2);
      for (auto isAgain = true; isAgain; isAgain = flow.EndPass())
      {
        flow.BeginPass();
        auto bottom = 0_lu;
        for (auto index = 0; index < 4; ++index)
        {
          bottom = flow.Place(bottom, 20_lu, BreakAppeal::Allowed) + 20_lu;
        }
        CHECK(flow.ReturnTo(20_lu) == 20_lu);
        flow.EndFlow(20_lu);
      }
      CHECK(flow.Sets().front().ColumnHeight == 40_lu);
    }
    SECTION("before a forced break")
    {
      auto flow = BalancedColumns(2);
      for (auto isAgain = true; isAgain; isAgain = flow.EndPass())
      {
        flow.BeginPass();
        CHECK(flow.Fill(0_lu, 80_lu) == 80_lu);
        auto next = flow.ForceBreak(flow.ReturnTo(20_lu));
        REQUIRE(next);
        flow.EndFlow(flow.Place(*next, 30_lu, BreakAppeal::Allowed) + 30_lu);
      }
      CHECK(flow.Sets().front().ColumnHeight == 80_lu);
    }
    SECTION("and before a spanner")
    {
      ColumnFlow flow(2, 2, 0_lu, null, true);
      for (auto isAgain = true; isAgain; isAgain = flow.EndPass())
      {
        flow.BeginPass();
        CHECK(flow.BeginSet(0, 0_lu) == 0_lu);
        CHECK(flow.Fill(0_lu, 80_lu) == 80_lu);
        CHECK(flow.BeginSet(1, flow.ReturnTo(20_lu)) == 80_lu);
        // Nothing goes on before the set, even while its columns have no height.
        CHECK(flow.Place(80_lu, 10_lu, BreakAppeal::Allowed) == 80_lu);
        CHECK(flow.ReturnTo(20_lu) == 80_lu);
        flow.EndFlow(80_lu);
      }
      CHECK(flow.Sets()[0].ColumnHeight == 40_lu);
      CHECK(flow.Sets()[0].FlowBottom == 80_lu);
      CHECK(flow.Sets()[1].ColumnHeight == 10_lu);
      CHECK(flow.Sets()[1].FlowBottom == 90_lu);
    }
  }

  TEST_CASE("ColumnFlow: floats have a flow of their own", "[Layout][ColumnFlow][css-break-3:parallel-flows]")
  {
    ColumnFlow flow(2, 1, 100_lu, null, false);
    flow.BeginPass();
    CHECK(flow.BeginSet(0, 0_lu) == 0_lu);
    CHECK(flow.Place(0_lu, 60_lu, BreakAppeal::LastResort) == 0_lu);
    // What doesn't fit in it goes to the next column, and what's around it stays.
    auto start = flow.BeginFloat(60_lu);
    CHECK(flow.Place(60_lu, 50_lu, BreakAppeal::Allowed) == 100_lu);
    CHECK(flow.CurrentColumn() == ColumnFlow::Column {0, 1});
    auto extent = flow.EndFloat(krys::move(start));
    CHECK(flow.CurrentColumn() == ColumnFlow::Column {0, 0});
    flow.TakeFloat(extent);
    CHECK_FALSE(flow.IsRestarting());
    CHECK(flow.Place(60_lu, 40_lu, BreakAppeal::Allowed) == 60_lu);
    // The flow ends below it.
    flow.EndFlow(100_lu);
    CHECK(flow.Sets()[0].FlowBottom == 150_lu);
    CHECK(flow.Sets()[0].ColumnCount() == 2);
  }

  TEST_CASE("ColumnFlow: a float that goes on from a box that avoids breaks breaks it",
            "[Layout][ColumnFlow][css-break-3:break-within]")
  {
    // It takes the box with it, unless the flow breaks right before that by itself.
    auto [top, restarts] = GENERATE(table<int32, bool>({{40, true}, {100, false}}));
    CAPTURE(top);
    auto offset = LayoutUnit(top);
    ColumnFlow flow(2, 1, 100_lu, null, false);
    flow.BeginPass();
    CHECK(flow.BeginSet(0, 0_lu) == 0_lu);
    CHECK(flow.Place(0_lu, offset, BreakAppeal::LastResort) == 0_lu);
    CHECK(flow.Place(offset, 0_lu, BreakAppeal::Allowed) == offset);
    flow.BeginAvoidingBreaks();
    auto start = flow.BeginFloat(offset);
    CHECK(flow.Place(offset, 80_lu, BreakAppeal::Allowed) == 100_lu);
    flow.TakeFloat(flow.EndFloat(krys::move(start)));
    CHECK(flow.IsRestarting() == restarts);
    flow.EndAvoidingBreaks();
  }

  TEST_CASE("ColumnFlow: forced breaks in floats leave no use in balancing",
            "[Layout][ColumnFlow][css-multicol-1:cf]")
  {
    // Two in floats below each other, or one there and one around them, make a column too many already.
    auto isBelow = GENERATE(true, false);
    CAPTURE(isBelow);
    ColumnFlow flow(2, 1, 0_lu, null, true);
    auto passes = 0;
    for (auto isAgain = true; isAgain; isAgain = flow.EndPass())
    {
      REQUIRE(++passes < 10);
      flow.BeginPass();
      auto offset = flow.Place(flow.BeginSet(0, 0_lu), 20_lu, BreakAppeal::LastResort) + 20_lu;
      for (auto count = isBelow ? 2 : 1; count--;)
      {
        auto start = flow.BeginFloat(offset);
        auto end = flow.Place(offset, 20_lu, BreakAppeal::Allowed) + 20_lu;
        offset = flow.Place(*flow.ForceBreak(end), 20_lu, BreakAppeal::Allowed) + 20_lu;
        flow.TakeFloat(flow.EndFloat(krys::move(start)));
        offset = flow.Continue(offset);
      }
      if (!isBelow)
      {
        offset = flow.Fill(offset, offset + 10_lu, true);
        offset = flow.ForceBreak(offset).value_or(offset);
        offset = flow.Place(offset, 20_lu, BreakAppeal::Allowed) + 20_lu;
      }
      flow.EndFlow(offset);
    }
    CHECK(flow.Sets()[0].ColumnHeight <= 60_lu);
    CHECK(flow.Sets()[0].ColumnCount() == 3);
  }

  TEST_CASE("ColumnFlow: what's at the top of a column", "[Layout][ColumnFlow]")
  {
    ColumnFlow flow(2, 1, 100_lu, null, false);
    flow.BeginPass();
    CHECK(flow.BeginSet(0, 0_lu) == 0_lu);
    CHECK(flow.IsAtColumnTop(0_lu));
    CHECK_FALSE(flow.IsAtColumnTop(40_lu));
    CHECK(flow.IsAtColumnTop(100_lu));
    CHECK(flow.EndOfColumnAt(40_lu) == 100_lu);
  }

  TEST_CASE("ColumnFlow: absolutely positioned boxes leave the flow as it was",
            "[Layout][ColumnFlow][css-break-3:parallel-flows]")
  {
    ColumnFlow flow(2, 1, 100_lu, null, false);
    flow.BeginPass();
    CHECK(flow.BeginSet(0, 0_lu) == 0_lu);
    CHECK(flow.Place(0_lu, 100_lu, BreakAppeal::LastResort) == 0_lu);
    CHECK(flow.Place(100_lu, 30_lu, BreakAppeal::Allowed) == 100_lu);
    CHECK(flow.HasColumnHeightAt(130_lu));
    flow.BeginAvoidingBreaks();
    // One can start in a column before, and stays at its place there, even if it overflows that.
    auto start = flow.BeginOutOfFlow(80_lu);
    CHECK(flow.CurrentColumn() == ColumnFlow::Column {0, 0});
    CHECK(flow.Stay(80_lu, 30_lu) == 80_lu);
    CHECK(flow.CurrentColumn() == ColumnFlow::Column {0, 0});
    flow.EndOutOfFlow(krys::move(start));
    start = flow.BeginOutOfFlow(80_lu);
    CHECK(flow.Stay(80_lu, 10_lu) == 80_lu);
    CHECK(flow.ForceBreak(90_lu) == 100_lu);
    CHECK(flow.Place(100_lu, 90_lu, BreakAppeal::Allowed) == 100_lu);
    CHECK(flow.Place(190_lu, 30_lu, BreakAppeal::Allowed) == 200_lu);
    CHECK_FALSE(flow.IsRestarting());
    flow.EndOutOfFlow(krys::move(start));
    CHECK(flow.CurrentColumn() == ColumnFlow::Column {0, 1});
    flow.EndAvoidingBreaks();
    flow.EndFlow(130_lu);
    CHECK(flow.Sets()[0].ColumnCount() == 2);
  }

  TEST_CASE("ColumnFlow: rows of columns in another's",
            "[Layout][ColumnFlow][css-multicol-1:pagination-and-overflow-outside-multicol]")
  {
    // The outer columns are 100 high, and it starts 60 down one.
    ColumnFlow flow(2, 1, 0_lu, null, true,
                    [](LayoutUnit top) -> Maybe<LayoutUnit> { return top < 40_lu ? 40_lu - top : 100_lu; });
    auto passes = 0;
    for (auto isAgain = true; isAgain; isAgain = flow.EndPass())
    {
      REQUIRE(++passes < 20);
      flow.BeginPass();
      auto offset = flow.BeginSet(0, 0_lu);
      for (auto line = 0; line < 8; ++line)
      {
        offset = flow.Place(offset, 20_lu, line ? BreakAppeal::Allowed : BreakAppeal::LastResort) + 20_lu;
      }
      flow.EndFlow(offset);
      flow.PlaceSet(0, 0_lu);
    }
    const auto &set = flow.Sets()[0];
    REQUIRE(set.FullRows.size() == 1);
    CHECK(set.FullRows[0].Top == 0_lu);
    CHECK(set.FullRows[0].ColumnHeight == 40_lu);
    CHECK(set.Top == 40_lu);
    CHECK(set.ColumnHeight == 40_lu);
    CHECK(set.ColumnCount() == 4);
    CHECK(set.ColumnsBeforeLastRow() == 2);
    CHECK(set.ColumnAt(85_lu).Index == 2);
    CHECK(set.ColumnAt(85_lu).FlowTop == 80_lu);
    CHECK(set.ColumnAt(85_lu).RowTop == 40_lu);
    CHECK(set.ColumnByIndex(1).FlowTop == 40_lu);
    CHECK(set.ColumnByIndex(3).FlowTop == 120_lu);
  }
}
