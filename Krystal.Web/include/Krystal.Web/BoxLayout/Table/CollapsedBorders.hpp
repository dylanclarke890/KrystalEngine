#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Block/BoxSizing.hpp"
#include "Krystal.Web/BoxLayout/Block/FlowCoordinates.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Table/TableGrid.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Rendering/Tables/CollapsedBorder.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

#include <cstddef>

namespace krys::web::layout
{
  enum class TableBorderSide : uint8
  {
    Top,
    Right,
    Bottom,
    Left,
  };

  KRYS_NODISCARD const css::computed::BorderSide &TableBorderSideOf(const css::ComputedStyle &style,
                                                                    TableBorderSide side) noexcept;

  /// @brief The border @p box has on @p side, competing in a border conflict as a box of @p precedence.
  KRYS_NODISCARD CollapsedBorder TableCollapsedBorderOf(const ElementBox &box, TableBorderSide side,
                                                        BorderPrecedence precedence) noexcept;

  /// @brief Whether @p first loses a border conflict to @p second: `hidden` wins, `none` loses, then the
  /// wider border, then the style earlier in `double`, `solid`, `dashed`, `dotted`, `ridge`, `outset`,
  /// `groove`, `inset`, then the box nearer the cell.
  /// @see https://www.w3.org/TR/CSS2/tables.html#border-conflict-resolution
  KRYS_NODISCARD bool CollapsedBorderLoses(const CollapsedBorder &first,
                                           const CollapsedBorder &second) noexcept;

  /// @brief The border that wins between @p first and @p second (@p first on a tie), or none if it's
  /// `hidden`.
  KRYS_NODISCARD CollapsedBorder ChooseCollapsedBorder(const CollapsedBorder &first,
                                                       const CollapsedBorder &second) noexcept;

  /// @brief The borders that win at a cell's sides in the collapsing border model.
  struct TableCellCollapsedBorders
  {
    CollapsedBorder Top;
    CollapsedBorder Right;
    CollapsedBorder Bottom;
    CollapsedBorder Left;

    /// @brief The part of each inside the cell, which its border box takes.
    BlockLayoutEdges Border;
  };

  /// @brief A table's borders in the collapsing border model.
  struct TableCollapsedBorders
  {
    /// @brief Each row group's cells' borders, in tree order.
    List<List<TableCellCollapsedBorders>> Cells;

    /// @brief The part of the borders at the table's sides inside it, which its border box takes.
    BlockLayoutEdges TableBorder;
  };

  /// @brief The borders that win at each cell's sides in @p table's collapsing border model, and how much
  /// of them the cells and the table take, as the render tree resolves them: each competing with its
  /// neighbouring cell's, then its row's and row group's and the table's at the table's sides. Nothing if
  /// @p table's borders are separate.
  /// @see https://www.w3.org/TR/CSS2/tables.html#collapsing-borders
  KRYS_NODISCARD Maybe<TableCollapsedBorders> ResolveTableCollapsedBorders(const ElementBox &table,
                                                                           const TableGrid &grid) noexcept;

  /// @brief A table's margins, borders and padding; in the collapsing border model, the parts of the
  /// collapsed borders inside it and no padding.
  KRYS_NODISCARD BlockLayoutBoxEdges TableBoxEdges(const Box &table, LayoutUnit containingBlockWidth,
                                                   const Maybe<TableCollapsedBorders> &collapsed) noexcept;

  /// @brief A table cell's margins, borders and padding; in the collapsing border model, its borders are
  /// its parts of the collapsed ones.
  KRYS_NODISCARD BlockLayoutBoxEdges TableCellBoxEdges(const ElementBox &cell,
                                                       LayoutUnit containingBlockWidth,
                                                       const Maybe<TableCollapsedBorders> &collapsed,
                                                       size_t group, size_t index) noexcept;

  /// @brief Adds the lines a table paints for @p borders, the collapsed borders of a cell whose border box
  /// is @p rect in the table, that are @p border (ignoring colour), as the render tree does: centred on
  /// the grid lines, the larger half outside at the physical right and bottom, which the table's writing
  /// mode @p writingMode puts on the cell's logical sides.
  void AddCollapsedBorderLines(List<CollapsedBorderLine> &lines, const TableCellCollapsedBorders &borders,
                               const LayoutRect &rect, const CollapsedBorder &border, WritingMode writingMode,
                               float deviceScaleFactor) noexcept;
}
