#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Columns/ColumnFlow.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"

namespace krys::web::layout
{
  class Box;

  /// @brief Which columns the last layout of a multi-column container's flow put what's in it in, which where
  /// it is doesn't always tell: the end of a column is the start of the next.
  struct ColumnPlacements
  {
    /// @brief The baselines something has, from the flow's start: those of its first and last lines, and the
    /// one it has as an inline block's content.
    struct Baselines
    {
      Maybe<LayoutUnit> First;
      Maybe<LayoutUnit> Last;
      Maybe<LayoutUnit> Inline;
    };

    /// @brief A block in the flow.
    struct Block
    {
      /// @brief How high its top border and padding are in each of its columns, if it clones them.
      Maybe<LayoutUnit> ClonedAbove {};

      /// @brief What it leaves to floats in its columns after the first.
      List<ColumnFlow::Skip> Skips {};

      /// @brief Where its border box starts and ends, relative positioning aside, from the flow's start.
      LayoutUnit Top;
      LayoutUnit Bottom;

      ColumnFlow::Column First;
      ColumnFlow::Column Last;

      /// @brief Whether nothing of its own comes before its content, so that it starts in the next column
      /// with that if it's at the end of one.
      bool StartsWithContent {false};

      /// @brief How much higher it is than what it takes of the flow, for what overflows its column in it.
      LayoutUnit Overflow;

      /// @brief Where it ends, if that's before a spanner that its content goes on after.
      Maybe<LayoutUnit> EndBeforeSpanner {};

      /// @brief How far relative positioning moves it.
      LayoutSize RelativeOffset;

      /// @brief How far each column after its first moves it across, for a float that has others beside it
      /// there.
      List<LayoutUnit> Shifts;

      /// @brief Its baselines, if its content isn't in the flow.
      Baselines ContentBaselines;
    };

    /// @brief A line of a block container in the flow.
    struct Line
    {
      /// @brief Its column, unless it has no content, or a block inside an inline box.
      Maybe<ColumnFlow::Column> Column;
      const Box *HeldBlock {nullptr};

      Baselines ContentBaselines;
    };

    HashMap<const Box *, Block> Blocks;

    /// @brief The lines of each block container with inline content.
    HashMap<const Box *, List<Line>> Lines;

    /// @brief Where the content before the spanner that each column set comes after ends in the flow, for
    /// what they're both in.
    List<LayoutUnit> ContentBottoms;
  };

  /// @brief Makes the fragments that a multi-column container's columns have of the boxes in its flow, from
  /// those it was laid out in as a single column: each box's are as high as what its columns have of it, and
  /// hold what they have of its content.
  /// @see https://drafts.csswg.org/css-break-3/#box-splitting
  class ColumnFragmentBuilder
  {
    KRYS_NON_COPY_MOVABLE(ColumnFragmentBuilder);

  public:
    /// @brief Whether a box is never broken.
    using MonolithicTest = Func<bool(const Box &)>;

    /// @brief The scrollable overflow of a fragment of a broken box.
    using ScrollableOverflowOf = Func<LayoutRect(const BoxFragment &)>;

  private:
    /// @brief One of the container's columns.
    struct Column
    {
      size_t Set {0};

      /// @brief The part of the flow it has room for.
      LayoutUnit FlowTop;
      LayoutUnit FlowBottom;

      /// @brief How far it moves what's at its top, from the flow's start in the first column.
      LayoutSize Offset;
    };

    /// @brief What a column has of a box, from the column's top.
    struct Piece
    {
      size_t Column {0};

      /// @brief Where it is, relative positioning aside.
      LayoutUnit Top;
      LayoutUnit Bottom;

      BoxFragment Fragment;
    };

    /// @brief What a column has of a box's content, from the column's top.
    struct Content
    {
      SharedList<BoxFragment> Children;
      SharedList<LineFragment> Lines;

      /// @brief How far down what's in flow reaches.
      LayoutUnit Bottom;
    };

    const ColumnFlow &_flow;
    const ColumnPlacements &_placements;
    LayoutUnit _contentTop;
    LayoutUnit _columnStep;
    MonolithicTest _isMonolithic;
    ScrollableOverflowOf _scrollableOverflowOf;

    List<Column> _columns;

    /// @brief Which of them each set's first is.
    List<size_t> _firstColumns;

  public:
    /// @brief One for a container whose content box starts @p contentTop down its border box, and each of
    /// whose columns is @p columnStep to the right of the one before.
    ColumnFragmentBuilder(const ColumnFlow &flow, const ColumnPlacements &placements, LayoutUnit contentTop,
                          LayoutUnit columnStep, MonolithicTest isMonolithic,
                          ScrollableOverflowOf scrollableOverflowOf) noexcept;

    /// @brief Puts what's in @p multicol, the container's fragment, in its columns, with @p spanners, those
    /// before each of its column sets, between them.
    void Build(BoxFragment &multicol, List<Maybe<BoxFragment>> spanners) noexcept;

    /// @brief The baselines of the container's columns, from its border box's top: the highest first one, and
    /// the lowest others.
    /// @see https://drafts.csswg.org/css-align-3/#baseline-export
    KRYS_NODISCARD ColumnPlacements::Baselines ColumnBaselines() noexcept;

  private:
    /// @brief Adds the column at @p index of the set at @p setIndex.
    void AddColumn(size_t setIndex, uint32 index) noexcept;

    KRYS_NODISCARD size_t IndexOf(ColumnFlow::Column column) noexcept;

    /// @brief The column that something at @p offset in the flow starts in.
    KRYS_NODISCARD size_t ColumnAt(LayoutUnit offset) noexcept;

    /// @brief The column that something down to @p offset in the flow ends in, which starts in @p first.
    KRYS_NODISCARD size_t ColumnEndingAt(LayoutUnit offset, size_t first) noexcept;

    /// @brief Whether @p fragment has absolutely positioned boxes in it that the flow has placed.
    KRYS_NODISCARD bool HasBrokenOutOfFlowBox(const BoxFragment &fragment) const noexcept;

    KRYS_NODISCARD const ColumnPlacements::Block *FindBlock(const Box &box) const noexcept;

    /// @brief The column that @p box, placed as @p block, has its first fragment in.
    KRYS_NODISCARD size_t FirstColumnOf(const Box &box, const ColumnPlacements::Block &block) noexcept;

    /// @brief The column that @p box's content starts in, if there's any in the flow.
    KRYS_NODISCARD Maybe<size_t> FirstColumnOfContent(const Box &box) noexcept;

    /// @brief What a box with cloned decorations has above and below what's in it in each column, up to the
    /// last that it's in: there, what overflows it goes over what's below.
    struct ClonedSpace
    {
      LayoutUnit Above;
      LayoutUnit Below;
      size_t LastColumn {0};

      /// @brief What's left to floats in each column.
      List<ColumnFlow::Skip> Skips {};
    };

    /// @brief What each column has of @p fragment, laid out in a box whose top is at @p containerTop in the
    /// flow and which starts in the column @p firstColumn, or all of it in @p onlyColumn if that's given.
    KRYS_NODISCARD List<Piece> Break(BoxFragment fragment, LayoutUnit containerTop, size_t firstColumn,
                                     Maybe<size_t> onlyColumn = null,
                                     const List<ClonedSpace> &around = {}) noexcept;

    /// @brief What each column from @p firstWithContent on has of @p children and @p lines, the content of
    /// @p box, whose top is at @p top in the flow. That's the column @p box starts in, and becomes an earlier
    /// one if something absolutely positioned starts there. If @p isPinned it's all in that, but for what's
    /// absolutely positioned.
    KRYS_NODISCARD List<Content> BreakContent(const Box &box, SharedList<BoxFragment> children,
                                              SharedList<LineFragment> lines, LayoutUnit top,
                                              size_t &firstWithContent, bool isPinned = false,
                                              const List<ClonedSpace> &within = {}) noexcept;
  };
}
