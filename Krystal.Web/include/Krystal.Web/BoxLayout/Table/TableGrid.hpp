#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Block/BlockFlow.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"

#include <cstddef>

namespace krys::web::layout
{
  /// @brief A cell's place in its row group's grid of slots, in the table's effective columns (each
  /// spanning the columns between two places where a cell ends, as the render tree's do).
  /// @see https://html.spec.whatwg.org/multipage/tables.html#forming-a-table
  struct TableGridCell
  {
    const ElementBox *Box {nullptr};

    /// @brief The row it starts in, in its row group.
    size_t Row {0};

    size_t RowSpan {1};

    /// @brief The effective column it starts in, and how many it spans.
    size_t Column {0};

    size_t ColumnSpan {1};

    /// @brief How many columns its `colspan` spans.
    size_t ColSpanAttribute {1};

    /// @brief The column it starts in, counting each column rather than effective ones.
    size_t RealColumn {0};
  };

  /// @brief A column or column group, in the order the render tree walks them: each column group, then its
  /// columns.
  struct TableGridColumn
  {
    const ElementBox *Box {nullptr};

    /// @brief The column group a column is in.
    const ElementBox *Group {nullptr};

    /// @brief Whether it's a column group, and if so whether it has columns, which stand for it.
    bool IsGroup {false};

    bool IsGroupWithColumns {false};

    /// @brief How many columns it spans, from its `span`.
    size_t Span {1};

    /// @brief Whether boxes come before and after it in its parent.
    bool HasPreviousSibling {false};

    bool HasNextSibling {false};
  };

  struct TableGridRowGroup
  {
    const ElementBox *RowGroup {nullptr};
    List<const ElementBox *> Rows;

    /// @brief Its cells in tree order.
    List<TableGridCell> Cells;

    /// @brief The first cell placed in each slot, by row and effective column.
    List<List<Maybe<size_t>>> Slots;
  };

  struct TableGrid
  {
    /// @brief The row groups in the order they're laid out: the first header group, the body groups, then
    /// the first footer group.
    List<TableGridRowGroup> RowGroups;

    /// @brief How many effective columns it has.
    size_t ColumnCount {0};

    /// @brief Where each effective column ends, in columns.
    List<size_t> ColumnEnds;

    /// @brief Its columns and column groups.
    List<TableGridColumn> Columns;

    /// @brief Its captions, in tree order.
    List<const ElementBox *> Captions;

    /// @brief Its first body row group, neither the header nor the footer, if it has one.
    Maybe<size_t> FirstBody;
  };

  /// @brief How many columns and rows @p cell spans, from its `colspan` (or MathML's `columnspan`) and
  /// `rowspan`.
  KRYS_NODISCARD Pair<size_t, size_t> TableCellSpans(const BoxTree &tree, const ElementBox &cell) noexcept;

  /// @brief Places a table's cells in its row groups' slots as HTML's table model does: each after the
  /// slots in its row that cells from rows above take, its rows spanned ending with its row group (all of
  /// the rest of it for `rowspan=0`).
  /// @see https://html.spec.whatwg.org/multipage/tables.html#algorithm-for-processing-rows
  KRYS_NODISCARD TableGrid BuildTableGrid(const BoxTree &tree, const ElementBox &table) noexcept;

  /// @brief The column or column group with no columns that column @p column (counting each column) is in,
  /// and whether it's at its start or end, as the render tree finds it.
  struct TableColumnPosition
  {
    size_t Index {0};
    bool IsStart {false};
    bool IsEnd {false};
  };

  KRYS_NODISCARD Maybe<TableColumnPosition> TableColumnAt(const TableGrid &grid, size_t column) noexcept;

  /// @brief The effective column that column @p column is in.
  KRYS_NODISCARD size_t TableEffectiveColumnOf(const TableGrid &grid, size_t column) noexcept;

  /// @brief How many columns the effective column @p column spans.
  KRYS_NODISCARD size_t TableEffectiveColumnSpan(const TableGrid &grid, size_t column) noexcept;

  enum class TableColumnWidthType : uint8
  {
    Auto,
    Fixed,
    Percent,
  };

  /// @brief The width a cell or column asks for: a fixed width (its used value) or a percentage, or auto.
  struct TableCellWidth
  {
    TableColumnWidthType Type {TableColumnWidthType::Auto};
    float Value {0};
    bool IsCalculated {false};

    friend bool operator==(const TableCellWidth &, const TableCellWidth &) noexcept = default;
  };

  /// @brief The width @p box, a cell's or column's, asks for along its table's inline axis, within its
  /// fixed minimum and maximum widths, or for a percentage, its maximum percentage.
  /// @see https://drafts.csswg.org/css-tables-3/#outer-max-content
  /// @see https://drafts.csswg.org/css-tables-3/#percentage-contribution
  KRYS_NODISCARD TableCellWidth TableWidthOf(const Box &box) noexcept;

  /// @brief The width @p cell asks for, as the render tree takes it: its own, or if that's auto, its
  /// columns', whose fixed widths are its border box's (@p borderAndPadding being its borders and padding).
  KRYS_NODISCARD TableCellWidth TableCellSpecifiedWidth(const TableGrid &grid, const TableGridCell &cell,
                                                        LayoutUnit borderAndPadding) noexcept;

  /// @brief What an automatic table layout knows of a column: its cells' minimum and maximum widths, the
  /// width they ask for, and the width it gets.
  /// @see https://www.w3.org/TR/CSS2/tables.html#auto-table-layout
  struct TableColumnLayout
  {
    /// @brief What the cells that span only it need and ask for.
    float CellMinimum {0};
    float CellMaximum {0};
    TableColumnWidthType CellType {TableColumnWidthType::Auto};

    /// @brief A fixed width's border box width, or a percentage.
    float CellWidth {0};

    /// @brief The same, once the cells spanning it and others have their share.
    float Minimum {0};
    float Maximum {0};
    TableColumnWidthType Type {TableColumnWidthType::Auto};
    float Width {0};

    /// @brief Whether none of its cells has content, borders, padding or a background.
    bool EmptyCellsOnly {true};

    float Computed {0};
  };

  /// @brief A table's widths: its columns', and its own minimum and maximum border box widths.
  struct TableWidths
  {
    List<TableColumnLayout> Columns;
    IntrinsicWidths Widths;

    /// @brief Its borders, padding and border spacing across.
    LayoutUnit BordersPaddingAndSpacing;

    /// @brief The width its percentage columns would make it.
    LayoutUnit ScaledWidth;

    bool HasPercent {false};
  };

  /// @brief A table's horizontal and vertical border spacing.
  KRYS_NODISCARD LayoutSize TableBorderSpacing(const css::ComputedStyle &style) noexcept;

  /// @brief The height a table row asks for, as the render tree takes it: its own, or the largest of its
  /// single-row cells' fixed heights or percentages, a percentage winning over a fixed height.
  struct TableRowHeight
  {
    Maybe<float> Fixed;
    Maybe<float> Percent;

    KRYS_NODISCARD bool IsAuto() const noexcept
    {
      return !Fixed && !Percent;
    }
  };

  KRYS_NODISCARD TableRowHeight TableRowSpecifiedHeight(const ElementBox &row,
                                                        const List<const ElementBox *> &cells) noexcept;

  /// @brief Gives a row group's rows @p extra height as the render tree does: rows with percentages first,
  /// up to their share of the row group's new height, then rows with auto heights equally, then all the
  /// rows in proportion to their heights. @p rowPositions are where each row starts, and the last where
  /// they end.
  void DistributeExtraTableRowHeight(List<LayoutUnit> &rowPositions, const List<TableRowHeight> &rowHeights,
                                     LayoutUnit extra, bool hasNextSibling) noexcept;

  /// @brief Whether @p cell hides its backgrounds and borders for `empty-cells: hide`, in the separated
  /// borders model: it has no boxes but white space that collapses away, as the render tree has no
  /// renderers for it.
  /// @see https://www.w3.org/TR/CSS2/tables.html#empty-cells
  KRYS_NODISCARD bool TableCellHidesEmptyCell(const ElementBox &cell, bool collapsed) noexcept;

  /// @brief The index of the first cell that starts in each row of @p rowGroup, whose cells are in the order
  /// of their rows, and then how many cells it has.
  KRYS_NODISCARD List<size_t> TableRowStarts(const TableGridRowGroup &rowGroup) noexcept;

  /// @brief Moves everything in @p fragment down by @p offset.
  void MoveTableCellContent(BoxFragment &fragment, LayoutUnit offset) noexcept;
}
