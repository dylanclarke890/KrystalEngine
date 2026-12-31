#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Web/BoxLayout/Grid/GridArea.hpp"
#include <algorithm>

namespace krys::web::layout
{
  class ElementBox;

  /// @brief A grid's cells and the items occupying them, as placement fills them in.
  class GridCells
  {
  private:
    using Cell = SmallList<const ElementBox *, 1>;

    List<List<Cell>> _cells;
    uint32 _columnCount {0};
    HashMap<const ElementBox *, GridArea> _areas;

  public:
    uint32 ExplicitRowStart {0};
    uint32 ExplicitColumnStart {0};
    /// @brief In a subgrid's subgridded axes, how many tracks its areas are clamped to, or else 0.
    uint32 MaxRows {0};
    uint32 MaxColumns {0};

    /// @brief @p area clamped to the subgridded axes' tracks.
    void Clamp(GridArea &area) const noexcept
    {
      if (MaxRows && !area.Rows.IsIndefinite())
      {
        area.Rows.Clamp(static_cast<int>(MaxRows));
      }
      if (MaxColumns && !area.Columns.IsIndefinite())
      {
        area.Columns.Clamp(static_cast<int>(MaxColumns));
      }
    }

    KRYS_NODISCARD uint32 NumTracks(css::GridTrackSizingDirection direction) const noexcept
    {
      return direction == css::GridTrackSizingDirection::Rows ? static_cast<uint32>(_cells.size())
                                                              : _columnCount;
    }

    KRYS_NODISCARD uint32 ExplicitGridStart(css::GridTrackSizingDirection direction) const noexcept
    {
      return direction == css::GridTrackSizingDirection::Rows ? ExplicitRowStart : ExplicitColumnStart;
    }

    KRYS_NODISCARD bool HasGridItems() const noexcept
    {
      return !_areas.empty();
    }

    void EnsureGridSize(uint32 rows, uint32 columns) noexcept
    {
      if (columns > _columnCount)
      {
        _columnCount = columns;
        for (auto &row : _cells)
        {
          row.resize(columns);
        }
      }
      if (rows > _cells.size())
      {
        _cells.resize(rows, List<Cell>(_columnCount));
      }
    }

    KRYS_NODISCARD Span<const ElementBox *const> ItemsIn(uint32 row, uint32 column) const noexcept
    {
      const auto &cell = _cells[row][column];
      return {cell.data(), cell.size()};
    }

    GridArea Insert(const ElementBox &item, GridArea area) noexcept
    {
      Clamp(area);
      EnsureGridSize(area.Rows.EndLine(), area.Columns.EndLine());
      for (auto row : area.Rows)
      {
        for (auto column : area.Columns)
        {
          _cells[row][column].push_back(&item);
        }
      }
      _areas.insert_or_assign(&item, area);
      return area;
    }

    KRYS_NODISCARD GridArea Area(const ElementBox &item) const noexcept
    {
      return _areas.at(&item);
    }

    void SetArea(const ElementBox &item, const GridArea &area) noexcept
    {
      _areas.insert_or_assign(&item, area);
    }
  };

  /// @brief Where a grid's items are, which is up to them and its style, and how many times its tracks repeat
  /// to fill it.
  struct GridPlacement
  {
    /// @brief The items, in their order.
    List<const ElementBox *> Items;

    GridCells Cells;

    uint32 AutoRepeatRows {0};
    uint32 AutoRepeatColumns {0};

    /// @brief Those of the repeated tracks that `auto-fit` collapses.
    List<uint32> EmptyRows;
    List<uint32> EmptyColumns;
  };
}
