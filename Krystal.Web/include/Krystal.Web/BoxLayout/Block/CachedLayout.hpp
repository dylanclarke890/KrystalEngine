#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Block/BlockFlow.hpp"
#include "Krystal.Web/BoxLayout/Block/BoxSizing.hpp"
#include "Krystal.Web/BoxLayout/Block/LayoutConstraints.hpp"
#include "Krystal.Web/BoxLayout/Grid/GridPlacement.hpp"
#include "Krystal.Web/BoxLayout/Table/TableGrid.hpp"
#include "Krystal.Web/CSS/Display/Computed/Display.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web::layout
{
  /// @brief What decides where the cells of a table's row are in it, besides its size and how they came
  /// out.
  struct CachedTableRow
  {
    SmallList<LayoutUnit, 8> ColumnPositions;
    /// @brief How many columns each of its cells says it spans.
    SmallList<size_t, 8> ColumnSpans;
    LayoutUnit Spacing;
    LayoutUnit Baseline;
    bool IsLeftToRight {true};

    KRYS_NODISCARD bool operator==(const CachedTableRow &) const noexcept = default;
  };

  /// @brief One that's shared by what's kept of its row, which most boxes aren't.
  struct SharedTableRow : RefCounted<SharedTableRow>
  {
    CachedTableRow Row;

    explicit SharedTableRow(CachedTableRow row) noexcept : Row(krys::move(row))
    {
    }

    KRYS_NODISCARD static RefPtr<const SharedTableRow> Create(CachedTableRow row) noexcept
    {
      return AdoptRef(*new SharedTableRow(krys::move(row)));
    }
  };

  /// @brief How a block in a flow, or a row in a table, or a flex or grid item came out in a containing
  /// block so wide, with no floats beside it or let out of it: a `LaidOutBlockBox`, but for its fragment,
  /// which is where the layout put it.
  struct CachedBlock
  {
    LayoutUnit ContainingBlockWidth;
    LayoutSize Size;
    BlockLayoutEdges Margin;
    AdjoiningMargins TopMargins;
    AdjoiningMargins BottomMargins;
    bool CollapsesThrough {false};
    Maybe<LayoutUnit> Baseline;
    Maybe<LayoutUnit> FirstBaseline;
    LayoutUnit ContentHeight;
    Maybe<LayoutUnit> LastBaseline;
    BoxFragment *Fragment {nullptr};

    /// @brief Which layout's fragments that's one of, by `BoxTree::KeepFragments`.
    uint64 FragmentsId {0};

    /// @brief What a row's cells were placed by, if it's one.
    RefPtr<const SharedTableRow> Row {};

    /// @brief Whether an item came out as StretchedItem has it, rather than LaidOutItem.
    bool IsStretchedItem {false};

    /// @brief Whether there were floats above it, which ended before it did anything: it's as it would be
    /// without them, as long as nothing in it starts further up than it does.
    bool HasFloatsAbove {false};

    /// @brief Whether it was laid out since `LayoutPlaces` last noted where everything was.
    bool IsNew {true};
  };

  /// @brief What's kept on a box of how it was laid out, until something in it changes: nothing around it
  /// decides that but what's here with it.
  struct CachedLayout
  {
    using TableRow = CachedTableRow;
    using Block = CachedBlock;

    /// @brief How a flex or grid item, a table cell or a float came out with what it was given, in a
    /// container of that kind.
    struct Item
    {
      LayoutConstraints Constraints;
      css::computed::Display ContainerDisplay;
      LaidOutBlockBox LaidOut;
    };

    /// @brief How the item last came out with its height left to its content. A cell that was only measured
    /// may not have what's in it.
    UniquePtr<Item> LaidOutItem;

    /// @brief How it last came out with a height it was given other than that, as when it's stretched.
    UniquePtr<Item> StretchedItem;

    /// @brief How narrow and how wide the item's content can be, and with what height, if that may change
    /// them.
    Maybe<IntrinsicWidths> ContentWidths;
    Maybe<LayoutUnit> ContentWidthsHeight;

    /// @brief How narrow and how wide a table's cell asks its column to be, within the limits it's given, and
    /// the width it's given.
    struct CellWidths
    {
      IntrinsicWidths Content;
      LayoutUnit BorderAndPadding;
      TableCellWidth Specified;

      friend bool operator==(const CellWidths &, const CellWidths &) noexcept = default;
    };

    /// @brief What a cell with anything in it asks for, where that's up to it alone.
    Maybe<CellWidths> AskedCellWidths;

    /// @brief Where the item is in a grid or flex container whose rows are each as high as their highest
    /// item: a flex container's lines, or in a column, each item.
    struct RowPlace
    {
      uint32 Row {0};
      /// @brief Its grid area, from the start of the container's content box in each axis. In a flex
      /// container, its row there, but from its border box's left edge, and as wide as it's laid out.
      LayoutRect Area;
    };

    Maybe<RowPlace> PlaceInRow;

    /// @brief The item's edges in a containing block so wide, or however wide it is if none depend on that,
    /// in a flow with that writing mode.
    struct ItemEdges
    {
      Maybe<LayoutUnit> ContainingBlockWidth;
      WritingMode FlowWritingMode;
      BlockLayoutBoxEdges Edges;
    };

    /// @brief The last two that were asked for: containers ask in no width and in their own, which come to
    /// the same for most.
    SmallList<ItemEdges, 1> Edges;

    /// @brief What's in a `<math>` as it's laid out in any width that has room for it.
    struct Formula
    {
      LayoutUnit Width;
      LayoutUnit Height;
      /// @brief Where it was, and its baseline from there.
      LayoutPoint Origin;
      Maybe<LayoutUnit> Baseline;
      SharedList<BoxFragment> Children;
    };

    UniquePtr<Formula> LaidOutFormula;

    /// @brief Whether nothing in a `<math>` goes by how wide or high that is, once it's been asked.
    Maybe<bool> IsFormulaOfAnySize;

    /// @brief Where a grid's items are in it.
    UniquePtr<GridPlacement> Placement;

    /// @brief What `BoxLayout::WidthsMayDependOnHeight` found of what's in the item.
    Maybe<bool> ContentWidthsMayDependOnHeight;

    /// @brief How the block came out in the last layout, until it's taken for this one, and in this one.
    Maybe<Block> LastBlock;
    Maybe<Block> ThisBlock;

    /// @brief The same of a block that something in has been updated in since: its margins and where it is
    /// are as they were, but what's in it isn't what a layout would take. `BoxTree::LastBlockOf` finds it.
    UniquePtr<Block> UpdatedBlock;

    /// @brief Whether this layout took the last one's.
    bool IsTaken {false};

    /// @brief Whether this layout has only had one of the item's that was kept, without laying it out.
    bool IsItemTaken {false};

    /// @brief Whether the margins of what's in the item were recorded as it was laid out.
    bool AreMarginsRecorded {false};

    /// @brief The last layout's fragment of the box, or one with those of what's in it, while the next is
    /// made.
    UniquePtr<BoxFragment> OwnedFragment;
  };
}
