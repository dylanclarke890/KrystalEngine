#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/BoxLayout/Block/BlockFlow.hpp"
#include "Krystal.Web/BoxLayout/Block/BlockLayoutState.hpp"
#include "Krystal.Web/BoxLayout/Block/BoxSizing.hpp"
#include "Krystal.Web/BoxLayout/Block/CachedLayout.hpp"
#include "Krystal.Web/BoxLayout/Block/FlowCoordinates.hpp"
#include "Krystal.Web/BoxLayout/Block/LayoutConstraints.hpp"
#include "Krystal.Web/BoxLayout/Block/ReplacedSizing.hpp"
#include "Krystal.Web/BoxLayout/Columns/ColumnFlow.hpp"
#include "Krystal.Web/BoxLayout/Columns/ColumnFragments.hpp"
#include "Krystal.Web/BoxLayout/Columns/ColumnLines.hpp"
#include "Krystal.Web/BoxLayout/Floats/FloatingContext.hpp"
#include "Krystal.Web/BoxLayout/Floats/PlacedFloats.hpp"
#include "Krystal.Web/BoxLayout/FormattingContext.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Grid/GridTrackSizer.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineContentCache.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineFormattingContext.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineFormattingUtils.hpp"
#include "Krystal.Web/BoxLayout/LayoutState.hpp"
#include "Krystal.Web/BoxLayout/Math/MathLayout.hpp"
#include "Krystal.Web/BoxLayout/Positioned/GridOutOfFlowArea.hpp"
#include "Krystal.Web/BoxLayout/Table/CollapsedBorder.hpp"
#include "Krystal.Web/BoxLayout/Table/CollapsedBorders.hpp"
#include "Krystal.Web/BoxLayout/Table/TableGrid.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxGeometry.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Align/Used/ContentAlignment.hpp"
#include "Krystal.Web/CSS/Align/Used/SelfAlignment.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLLegendElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTableCellElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTableColElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTableElement.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

#include <algorithm>
#include <array>
#include <utility>

namespace krys::web::layout
{
  /// @brief Lays out block boxes in normal flow, and the floats among them, recording each box's geometry
  /// in a `LayoutState` as the inline formatting context and the float placement read it.
  class BoxLayout
  {
    KRYS_NON_COPY_MOVABLE(BoxLayout);

  private:
    const BoxTree &_tree;

    UniquePtr<LayoutState> _layoutState;

    /// @brief The floats and atomic inline-level boxes in inline content that the inline formatting
    /// context had laid out, for their fragments once it places them.
    HashMap<const Box *, LaidOutBlockBox> _inlineContentLayouts;
    /// @brief Those that aren't being filled, as what's in inline content may have its own.
    List<InlineLayoutLists> _spareInlineLists;

    /// @brief The lines of a block with only text in it, as they came out in columns that are still being
    /// balanced: laid out so wide again, they only go elsewhere.
    struct LinesInColumns
    {
      struct Line
      {
        LayoutUnit Height;
        bool HasContent {true};
      };

      LayoutUnit Left;
      LayoutUnit Width;
      inline_display::Content Content;
      List<Line> Lines;
    };

    /// @brief Those of the blocks in the multi-column container being laid out, and any in it.
    NodeHashMap<const Box *, LinesInColumns> _linesInColumns;

    /// @brief How much further out than their lines' list items' the outside markers on them that belong to
    /// items further up go, for the inline formatting context about to lay those lines out.
    HashMap<const ElementBox *, LayoutUnit> _nestedListMarkerOffsets;

    /// @brief The content height of each box being laid out or measured, if it's definite, for the
    /// percentage heights of what's in it.
    HashMap<const Box *, Maybe<LayoutUnit>> _definiteContentHeights;

    /// @brief The definite height each block container was last measured with, which its inline content's
    /// widths, kept once they're measured, may come from.
    HashMap<const Box *, Maybe<LayoutUnit>> _measuredHeights;

    /// @brief The root element's writing mode, which the viewport's sizes follow.
    WritingMode _rootWritingMode;

    LayoutUnit _viewportWidth;

    LayoutUnit _viewportHeight;

    /// @brief Where the content box of the block container whose inline content is being laid out starts,
    /// for the blocks inside its inline boxes.
    LayoutPoint _inlineContentTopLeft;

    /// @brief How far that content has got, as far as those blocks go.
    BlockFlow *_inlineContentFlow {nullptr};

    /// @brief That content's lines, if it's in a column flow.
    BlockLayoutColumnLines *_inlineContentColumnLines {nullptr};

    /// @brief The `line-clamp` the content being laid out is under: how many more lines may show, and
    /// whether what's after them is discarded.
    /// @see https://drafts.csswg.org/css-overflow-4/#line-clamp
    Maybe<BlockLayoutState::LineClamp> _lineClamp;

    /// @brief The `text-box-trim` the content being laid out is under: whether its first formatted line is
    /// still to be trimmed at its start, and the block container whose inline content holds the last
    /// formatted line to trim at its end.
    /// @see https://drafts.csswg.org/css-inline-3/#text-box-trim
    struct BlockLayoutTextBoxTrim
    {
      bool TrimsFirstFormattedLine {false};
      const Box *LastFormattedLineRoot {nullptr};

      /// @brief The multi-column containers that trim the first line of each of their columns, and the
      /// last.
      const Box *StartsOfColumns {nullptr};
      const Box *EndsOfColumns {nullptr};
    };

    Maybe<BlockLayoutTextBoxTrim> _textBoxTrim;

    /// @brief The block containers with block children being laid out again to trim their last formatted
    /// line's end, and that line's block container.
    HashMap<const Box *, const Box *> _textBoxTrimEndRoots;

    /// @brief The auto scrollbars each scroll container with an `auto` axis was last laid out with.
    HashMap<const Box *, BlockLayoutScrollbarAxes> _autoScrollbars;

    /// @brief The boxes whose content's widths have been measured, rather than known from the last layout.
    HashSet<const Box *> _measuredBoxes;

    /// @brief Whether an auto scrollbar showed or went in one of those after that, which it may be wider for.
    bool _hasOutdatedWidths {false};

    // The content heights a text field gives the parts of its shadow tree while it fits them in it, and the
    // baseline of each text control's text.
    HashMap<const Box *, LayoutUnit> _textControlPartHeights;

    HashMap<const Box *, Maybe<LayoutUnit>> _innerTextBaselines;

    /// @brief The scroll containers being laid out again for a change in their auto scrollbars, and how
    /// many times so far.
    HashMap<const Box *, int32> _scrollbarRelayouts;

    /// @brief How large the border box of each absolutely positioned box is if it fills what its insets, or
    /// its static position, leave of its containing block.
    HashMap<const Box *, LayoutSize> _outOfFlowSpace;

    /// @brief The absolutely positioned scroll containers being sized again for a change in their auto
    /// scrollbars.
    HashSet<const Box *> _outOfFlowScrollbarRelayouts;

    /// @brief Where the padding box, or grid area, that absolutely positioned boxes are being placed in
    /// starts in the column flow, if it's in one.
    Maybe<LayoutUnit> _outOfFlowContainingBlockFlowTop {};

    /// @brief How far down relative positioning moves what's between the absolutely positioned box being
    /// laid out and its containing block.
    LayoutUnit _relativeOffsetAround;

    /// @brief Whether what's laid out is only asked how it comes out, while the last layout's fragments are
    /// still shown: none of those are taken for it.
    bool _leavesLastFragments {false};

    /// @brief Whether those that are taken stay with the last layout too, as it may still be shown if this
    /// one isn't; and how what was taken came out in it.
    bool _sharesLastFragments {false};
    List<Pair<const ElementBox *, CachedBlock>> _sharedLastBlocks {};

    /// @brief Whether what's laid out alone has floats above it in the page.
    bool _hasFloatsAbove {false};

    /// @brief Whether it lays the whole page out, in which much is measured again, and whether which boxes
    /// are measured before a scrollbar shows is asked after.
    bool _laysOutPage {false};
    bool _notesMeasuredBoxes {false};

    /// @brief The multi-column container whose columns' content is being measured, without its spanners.
    const ElementBox *_measuredMulticol {nullptr};

    /// @brief What the last row of each flex container and grid in a column flow asks for after it.
    HashMap<const Box *, ColumnBreak> _breaksAfterRows;

    /// @brief Where the rows of flex containers in a column flow end in their border boxes.
    HashMap<const Box *, LayoutUnit> _endsOfRows;

    /// @brief What the first rows of flex containers and grids ask for before them, where that's not what
    /// their first items do.
    HashMap<const Box *, ColumnBreak> _breaksBeforeRows;

    /// @brief The edges of the boxes in orthogonal flows being laid out in their own writing modes: their
    /// margins on their own sides, percentages of their containing blocks' inline sizes.
    HashMap<const Box *, BlockLayoutBoxEdges> _orthogonalEdges;

    /// @brief The edges of absolutely positioned boxes whose containing block's inline axis is their own
    /// flow's block axis, which their percentages are of.
    HashMap<const Box *, BlockLayoutBoxEdges> _outOfFlowEdges;

    /// @brief The box whose own width is being found from its content, and how wide its containing block
    /// is.
    Pair<const Box *, LayoutUnit> _sizedByContent {nullptr, 0_lu};

    /// @brief The grid items whose margins their containers' `margin-trim` trims, and which.
    HashMap<const Box *, GridItemTrimmedMargins> _trimmedGridItemMargins;

    /// @brief Each grid container's absolutely positioned children's grid areas, for placing them when it's
    /// their containing block.
    HashMap<const ElementBox *, GridOutOfFlowArea> _gridOutOfFlowAreas;

    /// @brief What each subgrid takes from its parent grid, which keeps it current as it sizes its tracks.
    NodeHashMap<const ElementBox *, GridSubgridParent> _gridSubgridParents;

    /// @brief How a subgrid came out with what it took from its parent grid then, and with the size it was
    /// given.
    struct CachedSubgrid
    {
      LayoutUnit AreaWidth;
      Maybe<LayoutUnit> ContentWidth;
      Maybe<LayoutUnit> ContentHeight;
      GridSubgridParent Parent;
      /// @brief The placements of the grids that its parent is itself a subgrid in.
      SmallList<css::GridPlacementContainer, 2> OuterPlacements;

      LaidOutBlockBox LaidOut;
      /// @brief What the subgrids in it had taken by the end.
      List<std::pair<const ElementBox *, GridSubgridParent>> Nested;
    };

    /// @brief Those of this layout. A grid measures its subgrids and then places them, and so do they
    /// theirs, which without these would take twice as long for each one that's in another.
    HashMap<const ElementBox *, List<CachedSubgrid>> _cachedSubgrids;

    /// @brief How a flex or grid item whose layout depends on its containing block's height came out with
    /// what it was given.
    struct CachedByHeight
    {
      LayoutConstraints Constraints;
      LaidOutBlockBox LaidOut {};
    };

    /// @brief Those of this layout. A container measures its items and then lays them out in what room they
    /// get, and so do they theirs, which without these would take twice as long for each one that's in
    /// another.
    HashMap<const ElementBox *, List<CachedByHeight>> _cachedByHeight;

    /// @brief A block of text that's laid out again because that has changed, and what it was: another box,
    /// and the fragment that still has its lines.
    struct EditedText
    {
      const ElementBox *Box {nullptr};
      const ElementBox *OldBox {nullptr};
      const BoxFragment *OldFragment {nullptr};
    };

    Maybe<EditedText> _editedText {};

    /// @brief How many scroll containers, multi-column containers and text controls have been laid out, which
    /// leave more behind than what's laid out.
    size_t _laidOutWithState {0};

    /// @brief What each stretchy operator is stretched to cover, by the row or script element it's in.
    HashMap<const Box *, MathStretch> _mathStretches;

    /// @brief How narrow and how wide the content is of the boxes that this isn't kept on from one layout to
    /// the next, as far as nothing that decides it has changed since: formulas ask for each part's at each
    /// level.
    HashMap<const Box *, IntrinsicWidths> _measuredContentWidths;

    /// @brief The static positions of the absolutely positioned boxes table cells contain, in their
    /// parents, for placing them again once the cells' rows have stretched them.
    HashMap<const Box *, LayoutRect> _staticRectsInCells;

    /// @brief Whether the containing block whose absolutely positioned boxes are being placed has any.
    bool _hasPlacedOutOfFlow {false};

    /// @brief The multi-column container whose flow is being laid out.
    BlockLayoutColumns *_columns {nullptr};

    /// @brief Calls @p visit with each of the tables above that may have many of the page's boxes in it, and
    /// its index in `LayoutTableSizes`.
    void ForEachTable(auto &&visit) noexcept
    {
      size_t index = 0;
      const auto visitAll = [&](auto &...tables)
      {
        static_assert(sizeof...(tables) == std::tuple_size_v<LayoutTableSizes>);
        (visit(tables, index++), ...);
      };
      visitAll(_definiteContentHeights, _inlineContentLayouts, _measuredHeights, _autoScrollbars,
               _measuredBoxes, _measuredContentWidths);
    }

  public:
    /// @brief Lays out what's in @p root, an initial containing block in @p tree.
    /// @brief Lays out what's in @p root. Boxes keep the geometry of a primary layout, which they only go
    /// through once.
    BoxLayout(const BoxTree &tree, const InitialContainingBlock &root,
              LayoutState::Type type = LayoutState::Type::Primary) noexcept;

    /// @brief Makes room for what the last layout of the whole page needed, or for a first one, as much as
    /// is likely.
    void ReserveTables() noexcept;

    /// @brief Has the next one make room for what this one needed.
    void NoteTableSizes() noexcept;

    /// @brief Where the text chunks in @p container's inline content start, before it's laid out.
    void SetTextChunkStarts(const ElementBox &container, TextChunkStarts starts) noexcept;

    /// @brief Lays out @p root, which is @p size in size, in a viewport @p viewportSize in size.
    KRYS_NODISCARD BoxFragment Layout(const InitialContainingBlock &root, LayoutSize size,
                                      LayoutSize viewportSize) noexcept;

    /// @brief Has the items in @p fragment, which is laid out, let go of what they keep a share of, as it's
    /// there for the next layout to take: what's in it may be changed in place then.
    static void ReleaseCachedContent(const BoxFragment &fragment) noexcept;

    /// @brief Lays out @p box, a block in a containing block @p containingBlockWidth wide, by itself, if
    /// nothing around it but that decides how it comes out (`CachesBlockLayout`), nor it what's around it but
    /// by its size and margins.
    KRYS_NODISCARD Maybe<LaidOutBlockBox> LayOutAlone(const ElementBox &box, LayoutUnit containingBlockWidth,
                                                      LayoutSize viewportSize, bool hasFloatsAbove) noexcept;

    /// @brief What a grid or flex item asks of the columns or line it's in, besides what its style says of
    /// its width.
    struct ItemAsks
    {
      IntrinsicWidths Widths;
      /// @brief Its margins, borders and padding along them, with percentages of nothing and of its area.
      std::array<LayoutUnit, 6> Edges;
      std::array<LayoutUnit, 6> EdgesInArea;

      friend bool operator==(const ItemAsks &, const ItemAsks &) noexcept = default;
    };

    /// @brief What @p item, which is in a grid area @p areaWidth wide, asks of its columns.
    KRYS_NODISCARD ItemAsks AskedOfColumns(const ElementBox &item, LayoutUnit areaWidth,
                                           LayoutSize viewportSize) noexcept;

    /// @brief Whether @p box's height is its style's alone, so that nothing outside it changes what
    /// percentages of heights in it are of. A column's items are flexed, and their heights may be
    /// indefinite.
    KRYS_NODISCARD static bool HasSettledHeight(const ElementBox &box) noexcept;

    /// @brief Whether @p box's height is always its content's: nothing around it stretches it, or gives
    /// what's in it a height to take a percentage of.
    KRYS_NODISCARD bool HasHeightOfContent(const ElementBox &box) const noexcept;

    /// @brief Whether how narrow and how wide @p box's content can be is kept on it, as only what's in it
    /// changes that.
    KRYS_NODISCARD bool CachesContentWidths(const ElementBox &box,
                                            const KnownHeights &heights = {}) const noexcept;

    /// @brief Whether what's in @p container, a `<math>`, comes out the same in any width that it fits in.
    KRYS_NODISCARD bool CachesFormula(const ElementBox &container) const noexcept;

    /// @brief Whether @p item is aligned by its baseline with others in @p container, a grid or flex
    /// container.
    KRYS_NODISCARD static bool SharesBaseline(const ElementBox &container, const ElementBox &item) noexcept;

    /// @brief A row of a grid or flex container laid out again.
    struct RowLayout
    {
      LayoutUnit Height;
      /// @brief The fragments that are different, the changed item's first, and what goes in their place.
      List<Pair<BoxFragment *, BoxFragment>> Items;
    };

    /// @brief Whether @p item's row in @p container, a flex container as high as its content, is as high as
    /// it comes out, or higher, whatever else is in it.
    KRYS_NODISCARD static bool IsSizedAsFlexRow(const ElementBox &container, const ElementBox &item) noexcept;

    /// @brief How high @p item, laid out @p width wide, asks its row in @p container to be, whose content box
    /// is @p containerWidth wide.
    KRYS_NODISCARD LayoutUnit FlexRowHeightFor(const ElementBox &container, const ElementBox &item,
                                               LayoutUnit containerWidth, LayoutUnit width,
                                               PlacedFloats &floats) noexcept;

    /// @brief Lays out @p item in its row in @p container, whose content box is @p contentBox, and puts it at
    /// @p area (`CachedLayout::RowPlace`). Its fragment was @p lastFragment.
    KRYS_NODISCARD LaidOutBlockBox LayOutInFlexRow(const ElementBox &container, const ElementBox &item,
                                                   const BoxFragment &lastFragment, const LayoutRect &area,
                                                   const LayoutRect &contentBox,
                                                   PlacedFloats &floats) noexcept;

    /// @brief Lays out the row that @p item is in again, by itself, now that it's in place of the one whose
    /// fragment is @p itemFragment, in @p containerFragment: it's where that was, at @p place, and must ask
    /// the same of its columns. If the row can't be laid out so, or has another height and @p mayChangeHeight
    /// is false, nothing is taken from the fragments.
    KRYS_NODISCARD Maybe<RowLayout> LayOutRowAlone(const ElementBox &item,
                                                   const CachedLayout::RowPlace &place,
                                                   BoxFragment &containerFragment, BoxFragment &itemFragment,
                                                   LayoutSize viewportSize, bool mayChangeHeight) noexcept;

    /// @brief How wide each of a row's cells asked its column to be, where that's up to it alone.
    using TableRowAsks = SmallList<Maybe<CachedLayout::CellWidths>, 8>;

    /// @brief How wide each cell of @p row, which was laid out, asked its column to be, if that was up to it;
    /// or nothing if it has anything but cells that @p row can be laid out by itself with.
    KRYS_NODISCARD static Maybe<TableRowAsks> AskedByCells(const ElementBox &row) noexcept;

    /// @brief Lays @p row out by itself in its place in its table, where it came out as @p last and
    /// @p lastFragment with cells that asked for @p lastAsked. It's null if that would change more of the
    /// table than its height.
    KRYS_NODISCARD Maybe<BoxFragment> LayOutTableRowAlone(const ElementBox &row, const CachedBlock &last,
                                                          const TableRowAsks &lastAsked,
                                                          const BoxFragment &lastFragment,
                                                          LayoutSize viewportSize) noexcept;

    /// @brief The scrollable overflow of @p box, a block as high as its content that isn't a scroll
    /// container, a table or a part of one, or the initial containing block, once what's in its fragment @p
    /// fragment has moved.
    KRYS_NODISCARD LayoutRect ScrollableOverflowAfterMove(const ElementBox &box, const BoxFragment &fragment,
                                                          LayoutUnit containingBlockWidth) const noexcept;

    /// @brief How wide @p box's border box is with none of its lines wrapping.
    /// @see https://drafts.csswg.org/css-sizing-3/#max-content-inline-size
    KRYS_NODISCARD LayoutUnit MaxContentWidth(const ElementBox &box) noexcept;

  private:
    /// @brief The auto scrollbars @p box was last laid out with.
    KRYS_NODISCARD BlockLayoutScrollbarAxes AutoScrollbars(const Box &box) const noexcept;

  public:
    /// @brief Has it remember what it measures, as it lays the whole page out, and if @p
    /// asksForOutdatedWidths, for HasOutdatedWidths too.
    void SetLaysOutPage(bool asksForOutdatedWidths) noexcept
    {
      _laysOutPage = true;
      _notesMeasuredBoxes = asksForOutdatedWidths;
    }

    /// @brief Has it leave the last layout's fragments as they are, and share those that it takes.
    void ShareLastFragments() noexcept
    {
      _sharesLastFragments = true;
    }

    /// @brief How the boxes that it has taken the last layout's fragments of came out in that.
    KRYS_NODISCARD List<Pair<const ElementBox *, CachedBlock>> TakeSharedLastBlocks() noexcept
    {
      return std::exchange(_sharedLastBlocks, {});
    }

    /// @brief Has it keep the lines of @p oldBox in @p oldFragment that are the same in @p box, which has its
    /// place but may have other text.
    void KeepLinesOf(const ElementBox &oldBox, const BoxFragment &oldFragment, const ElementBox &box) noexcept
    {
      _editedText = EditedText {&box, &oldBox, &oldFragment};
    }

    /// @brief Has it go by the inline items that are on the boxes, and leave those that it finds on them,
    /// though its state is a secondary one: they're the same whatever comes of it.
    void UseInlineContentOfBoxes() noexcept;

    /// @brief Whether anything may be of another width if it's all laid out again, as scrollbars have been
    /// found since what they're in was measured.
    KRYS_NODISCARD bool HasOutdatedWidths() const noexcept
    {
      return _hasOutdatedWidths;
    }

  private:
    /// @brief The room @p box's scrollbars take on each side, as the render tree makes it: a vertical
    /// scrollbar's at the end of its lines (on the left unless its lines run left to right), and a
    /// horizontal one's at the bottom; with `scrollbar-gutter: stable`, a vertical scrollbar's whether or
    /// not it shows, at both sides with `both-edges` (where the top takes a horizontal one's too).
    /// @see https://drafts.csswg.org/css-overflow-3/#scrollbar-gutter-property
    KRYS_NODISCARD BlockLayoutEdges ScrollbarSpace(const ElementBox &box) const noexcept;

    /// @brief Where @p fragment's content reaches, relative to its border box, for its parent's scrollable
    /// overflow: its border box, and its own scrollable overflow unless it clips that (along an axis it
    /// clips), or contains its layout.
    KRYS_NODISCARD static LayoutRect OverflowForPropagation(const BoxFragment &fragment) noexcept;

    /// @brief The client box of @p fragment, a block container's: its padding box less its scrollbars,
    /// relative to its border box, as the render tree has it (a gutter on both sides leaves the left one
    /// in), worked out physically, where the scrollbars go.
    KRYS_NODISCARD static LayoutRect ClientBoxRect(const ElementBox &box, const BoxFragment &fragment,
                                                   const BlockLayoutBoxEdges &edges) noexcept;

    /// @brief The same for a box whose border box is @p size in its own logical axes.
    KRYS_NODISCARD static LayoutRect ClientBoxRect(const ElementBox &box, LayoutSize size,
                                                   const BlockLayoutBoxEdges &edges) noexcept;

    /// @brief @p fragment's scrollable overflow rectangle, relative to its border box, as the render tree
    /// adds it up: its client box, and what reaches past it of its in-flow children, its lines, the floats
    /// in it if it contains them, the absolutely positioned boxes it's the containing block of, and if it
    /// clips its overflow, its padding below its content (@p clientBottom). A scroll container's grows
    /// only towards its end and bottom, which scrolling can reach.
    /// @see https://drafts.csswg.org/css-overflow-3/#scrollable
    KRYS_NODISCARD LayoutRect ScrollableOverflowRect(const ElementBox &box, const BoxFragment &fragment,
                                                     const BlockLayoutBoxEdges &edges,
                                                     LayoutUnit clientBottom) const noexcept;

    /// @brief The same for a box whose border box is @p size in its own logical axes.
    KRYS_NODISCARD LayoutRect ScrollableOverflowRect(const ElementBox &box, const BoxFragment &fragment,
                                                     LayoutSize size, const BlockLayoutBoxEdges &edges,
                                                     LayoutUnit clientBottom) const noexcept;

    /// @brief The scrollable overflow of @p fragment, a table's, row group's or row's: its border box, and
    /// what reaches past it of its children and the absolutely positioned boxes it contains.
    KRYS_NODISCARD static LayoutRect TablePartOverflow(const BoxFragment &fragment) noexcept;

    /// @brief The scrollable overflow of @p fragment, one of a box that columns break.
    KRYS_NODISCARD LayoutRect BrokenBoxOverflow(const BoxFragment &fragment) const noexcept;

    template <typename TAdd>
    static void AddFloatsOverflow(const BoxFragment &parent, LayoutPoint offset, TAdd &add,
                                  bool top) noexcept;

    template <typename TAdd>
    static void AddOutOfFlowOverflow(const ElementBox &containingBlock, const BoxFragment &parent,
                                     LayoutPoint offset, TAdd &add) noexcept;

    /// @brief Whether @p box's content overflows its client box, vertically and horizontally (physically,
    /// as its scrollbars go), rounded to whole pixels. A box with no room across a scrollbar doesn't show
    /// it, as in Chrome.
    KRYS_NODISCARD static BlockLayoutScrollbarAxes
      ContentOverflows(const ElementBox &box, const BoxFragment &fragment,
                       const BlockLayoutBoxEdges &edges) noexcept;

    /// @brief Records the used margins of @p fragment and those under it.
    void RecordMargins(BoxFragment &fragment) const noexcept;

    /// @brief Whether @p box, whose height is auto, passes its containing block's height on to its
    /// children's percentage heights, as an anonymous block does, and in quirks mode most blocks.
    /// @see https://www.w3.org/TR/CSS2/visuren.html#anonymous-block-level
    /// @see https://quirks.spec.whatwg.org/#the-percentage-height-calculation-quirk
    KRYS_NODISCARD bool PassesPercentageBasisThrough(const ElementBox &box) const noexcept;

    /// @brief The height of @p box's containing block that percentages of its heights are of, if that's
    /// definite: the one in @p heights, or past anonymous blocks, as that's being laid out or measured.
    KRYS_NODISCARD Maybe<LayoutUnit> ContainingBlockHeight(const ElementBox &box,
                                                           const KnownHeights &heights = {}) const noexcept;

    /// @brief Whether @p box is a form control whose min-content height is 0, for a height or maximum
    /// height that's a percentage.
    /// @see https://drafts.csswg.org/css-sizing-3/#min-content-zero
    KRYS_NODISCARD bool IsCompressedInHeight(const ElementBox &box) const noexcept;

    /// @brief How far `align-content` moves the content of @p box down in it, if it's a block container
    /// with @p space around its content. A cell's is aligned by its row.
    /// @see https://drafts.csswg.org/css-align-3/#distribution-block
    KRYS_NODISCARD LayoutUnit BlockContentAlignmentOffset(const ElementBox &box,
                                                          LayoutUnit space) const noexcept;

    /// @brief The box whose content height percentages of @p box's heights are of: the one it's in, past
    /// inline boxes and anonymous blocks.
    KRYS_NODISCARD static const ElementBox &PercentageHeightContainer(const ElementBox &box) noexcept;

    /// @brief How much of its containing block's height the margins of @p box, @p margin on its flow's
    /// sides, leave out when it fills it: not that of a block in normal flow next to an edge of its
    /// containing block that margins would collapse through, as in Chrome.
    /// @see https://drafts.csswg.org/css-sizing-3/#stretch-fit-sizing
    KRYS_NODISCARD LayoutUnit StretchMargins(const ElementBox &box,
                                             const BlockLayoutEdges &margin) const noexcept;

    /// @brief How high @p box's border box is, with the margins @p margin, if it fills its containing
    /// block, @p containingBlockHeight high, as `stretch` makes it; nothing if that's indefinite, or only
    /// passed on by its containing block in quirks mode. (In an orthogonal flow, being laid out along its
    /// own axes, its containing block's height is its width there, which all its margins take room from.)
    /// @see https://drafts.csswg.org/css-sizing-4/#sizing-values
    KRYS_NODISCARD Maybe<LayoutUnit> StretchedHeight(const ElementBox &box,
                                                     Maybe<LayoutUnit> containingBlockHeight,
                                                     const BlockLayoutEdges &margin) const noexcept;

    /// @brief The same for its width.
    KRYS_NODISCARD LayoutUnit StretchedWidth(const ElementBox &box, LayoutUnit containingBlockWidth,
                                             const BlockLayoutEdges &margin) const noexcept;

    /// @brief The content height that @p size, @p box's height or a limit on it, gives it, less the room
    /// its scrollbars take, in a containing block @p containingBlockHeight high if that's definite; nothing
    /// if it acts as auto, or its content's height, which isn't known yet.
    template <typename TSize>
    KRYS_NODISCARD Maybe<LayoutUnit> ContentHeightFromStyle(const ElementBox &box, const TSize &size,
                                                            Maybe<LayoutUnit> containingBlockHeight,
                                                            const BlockLayoutBoxEdges &edges) const noexcept;

    /// @brief @p box's content height, if that's definite before its content is laid out: the one it's
    /// given, or its style's.
    KRYS_NODISCARD Maybe<LayoutUnit> DefiniteContentHeight(const ElementBox &box,
                                                           const KnownHeights &heights) const noexcept;

    /// @brief Whether the height of a box with @p style, or a limit on it, depends on its containing
    /// block's height: it's a percentage or `stretch`.
    KRYS_NODISCARD static bool HasHeightOfContainingBlock(const css::ComputedStyle &style) noexcept;

    /// @brief Whether the height of something in @p box depends on its: a percentage of it, or `stretch`.
    KRYS_NODISCARD static bool HoldsHeightsOfContainingBlock(const ElementBox &box) noexcept;

    /// @brief Whether @p box's minimum and maximum widths may depend on its height: with a height in it
    /// that's a percentage or `stretch`, a box in an orthogonal flow, or a flex item or stretched grid item
    /// with a ratio.
    KRYS_NODISCARD static bool WidthsMayDependOnHeight(const ElementBox &box) noexcept;

    /// @brief @p cell's content height if its style says a fixed one, whatever height its row gives it.
    KRYS_NODISCARD Maybe<LayoutUnit> FixedTableCellHeight(const ElementBox &cell) const noexcept;

    /// @brief What the sizes of @p box, a replaced box with the edges @p edges, are of in a containing
    /// block
    /// @p containingBlockWidth wide and @p containingBlockHeight high, each if that's definite; or in a
    /// table cell with a fixed height, for its heights, that height, so that the row the cell is in, which
    /// it may size, doesn't resize it. In quirks mode, percentages of its minimum and maximum heights don't
    /// reach past blocks with auto heights, as in Chrome.
    KRYS_NODISCARD ReplacedSizeBasis ReplacedSizeBasisOf(const ElementBox &box,
                                                         Maybe<LayoutUnit> containingBlockWidth,
                                                         Maybe<LayoutUnit> containingBlockHeight,
                                                         const BlockLayoutBoxEdges &edges) const noexcept;

    /// @brief Whether @p box, the root or the body, fills the viewport, as in quirks mode they do with auto
    /// heights in flow.
    /// @see https://quirks.spec.whatwg.org/#the-html-element-fills-the-viewport-quirk
    /// @see https://quirks.spec.whatwg.org/#the-body-element-fills-the-html-element-quirk
    KRYS_NODISCARD bool StretchesToViewport(const ElementBox &box) const noexcept;

    /// @brief The extent of the viewport along the block axis of a box in writing mode @p writingMode.
    KRYS_NODISCARD LayoutUnit ViewportBlockExtent(WritingMode writingMode) const noexcept;

    /// @brief The inline size @p box, whose writing mode is perpendicular to its flow's, has available
    /// where its containing block's block size isn't definite: the viewport's, or if they're smaller and
    /// definite, its containing block's limit, or the nearest scroll container's size or limit.
    /// @see https://drafts.csswg.org/css-writing-modes-4/#orthogonal-auto
    KRYS_NODISCARD LayoutUnit AvailableOrthogonalSize(const ElementBox &box) const noexcept;

    /// @brief Lays out @p box, whose writing mode is perpendicular to its flow's, as `LayoutBlockBox` does,
    /// with @p constraints along its flow's axes: in its own writing mode, as wide (along its inline axis) as
    /// its containing block is high if that's definite, or else as `AvailableOrthogonalSize` says; and places
    /// it in its flow, its border box turned into the flow's axes. While it's measured, its containing
    /// block's width isn't definite.
    /// @see https://drafts.csswg.org/css-writing-modes-4/#orthogonal-flows
    KRYS_NODISCARD LaidOutBlockBox LayoutOrthogonalBlockBox(const ElementBox &box,
                                                            const LayoutConstraints &constraints,
                                                            PlacedFloats &placedFloats,
                                                            bool hasDefiniteWidth = true) noexcept;

    /// @brief Lays out a block box in what @p constraints give it. Floats are placed in @p placedFloats,
    /// those of the block formatting context it's in. The fragment comes back where it's expected.
    /// @note A flex or grid item or a table cell that comes out as it last did isn't laid out again.
    KRYS_NODISCARD LaidOutBlockBox LayoutBlockBox(const ElementBox &box, const LayoutConstraints &constraints,
                                                  PlacedFloats &placedFloats) noexcept;

    /// @brief The same of a block that `CachesBlockLayout` says is only up to what's in it, in a containing
    /// block so wide: if it was in the last layout, its fragment is taken from there.
    KRYS_NODISCARD LaidOutBlockBox LayoutCachedBlock(const ElementBox &box,
                                                     const LayoutConstraints &constraints,
                                                     PlacedFloats &placedFloats) noexcept;

    /// @brief When a flex or grid item, table cell or float comes out as it did before.
    enum class ItemReuse : uint8
    {
      /// @brief At the same width, whatever's said of its height, if its content comes to that.
      AtAnyHeight,
      /// @brief At the same width, and height if it was given one.
      AtSameHeight,
      /// @brief Given all the same.
      AsGiven,
    };

    /// @brief The same of a flex or grid item, table cell or float, which what's kept on its box is given
    /// back for as @p reuse says.
    KRYS_NODISCARD LaidOutBlockBox LayoutCachedItem(const ElementBox &box,
                                                    const LayoutConstraints &constraints,
                                                    PlacedFloats &placedFloats, ItemReuse reuse) noexcept;

    /// @brief `LayoutBlockBox`, whether or not it has been laid out before.
    KRYS_NODISCARD LaidOutBlockBox LayOutBlockBoxAfresh(const ElementBox &box,
                                                        const LayoutConstraints &constraints,
                                                        PlacedFloats &placedFloats) noexcept;

    /// @brief What decides how what's in @p box comes out, and @p box itself, besides the width it's given,
    /// before the height its style gives it settles any of that.
    KRYS_NODISCARD HeightDependence ContentHeightDependence(const ElementBox &box) const noexcept;

    /// @brief What decides how @p subgrid is laid out besides the grid whose tracks it shares, for that grid,
    /// which holds all of those.
    KRYS_NODISCARD HeightDependence SubgridHeightDependence(const ElementBox &subgrid) const noexcept;

    /// @brief Lays out @p subgrid by @p layOut, unless this layout has already with the same size and tracks.
    template <typename TLayOut>
    KRYS_NODISCARD LaidOutBlockBox LayoutSubgrid(const ElementBox &subgrid, LayoutUnit areaWidth,
                                                 Maybe<LayoutUnit> contentWidth,
                                                 Maybe<LayoutUnit> contentHeight,
                                                 const TLayOut &layOut) noexcept;

    /// @brief Lays out @p item, a flex or grid item, by @p layOut, unless this layout has already with the
    /// same sizes.
    template <typename TLayOut>
    KRYS_NODISCARD LaidOutBlockBox LayoutItemByHeight(const ElementBox &item,
                                                      const LayoutConstraints &constraints,
                                                      const TLayOut &layOut) noexcept;

    /// @brief Adds what each subgrid in @p subgrid, and in those, takes from the grid it's in to @p nested.
    void CollectNestedSubgridParents(
      const ElementBox &subgrid,
      List<std::pair<const ElementBox *, GridSubgridParent>> &nested) const noexcept;

    /// @brief The same, but for what @p box's own height settles.
    KRYS_NODISCARD HeightDependence HeightDependenceOf(const ElementBox &box) const noexcept;

    /// @brief Whether how @p box or what's in it comes out may depend on more than the width it's given, or
    /// on a height given to it that's no different from what its content comes to.
    KRYS_NODISCARD bool MayDependOnHeight(const ElementBox &box) const noexcept;

    /// @brief Takes the last layout's fragment of @p box, which `CachedLayout::LastBlock` has, for this one.
    KRYS_NODISCARD BoxFragment TakeLastFragment(const ElementBox &box) noexcept;

    /// @brief Whether @p box is laid out by itself for what it's in to place: a flex or grid item, or a table
    /// cell, or a float.
    KRYS_NODISCARD static bool IsCachedAsItem(const ElementBox &box) noexcept;

    /// @brief Whether what @p box's layout and content widths come from is all in it, so that they can be
    /// kept on it: it's a flex or grid item that doesn't depend on its height, not in columns or under what
    /// trims lines.
    KRYS_NODISCARD bool CachesLayout(const ElementBox &box) const noexcept;

    /// @brief Whether that's so of @p box, a flex or grid item, for each height it's given: a grid in a grid
    /// would be laid out over and over for each one that it's in otherwise. That isn't so of a height that's
    /// only being measured, or that percentages aren't of.
    KRYS_NODISCARD bool CachesLayoutByHeight(const ElementBox &box, bool measuresContentHeight,
                                             bool hasIndefiniteHeight) const noexcept;

    /// @brief Gives @p box, a float that comes out as @p laidOut again, the geometry that laying it out
    /// would.
    void SetCachedFloatGeometry(const ElementBox &box, LaidOutBlockBox &laidOut,
                                LayoutUnit containingBlockWidth, LayoutPoint contentTopLeft) noexcept;

    /// @brief Whether @p box can be kept as an item, but for how it depends on its height.
    KRYS_NODISCARD bool IsCachedApartFromHeight(const ElementBox &box) const noexcept;

    /// @brief Whether what @p box's content widths come from is all in it while its page is laid out, but for
    /// how operators are stretched and which scrollbars show.
    KRYS_NODISCARD bool RemembersContentWidths(const ElementBox &box) const noexcept;

    /// @brief Whether what's in @p box, an item that keeps its layout, is laid out the same whatever height
    /// the item is given: only its own box is as high as that.
    KRYS_NODISCARD bool HasContentApartFromHeight(const ElementBox &box) const noexcept;

    /// @brief Gives @p laidOut, such an item as it is with its height left to its content, a content box
    /// that's
    /// @p contentHeight high.
    void GiveItemHeight(const ElementBox &box, LaidOutBlockBox &laidOut, LayoutUnit contentHeight,
                        LayoutUnit containingBlockWidth) const noexcept;

    /// @brief The same for a block in a flow, where @p placedFloats are the floats before it: that it has
    /// none beside it, and that its container leaves its fragment as it came out but for where it is.
    KRYS_NODISCARD bool CachesBlockLayout(const ElementBox &box, const LayoutConstraints &constraints,
                                          const PlacedFloats &placedFloats) const noexcept;

    /// @brief Whether any of @p placedFloats is beside or below what's at @p top in @p container.
    KRYS_NODISCARD bool HasFloatsBelow(const ElementBox &container, LayoutUnit top,
                                       const PlacedFloats &placedFloats) const noexcept;

    /// @brief Lays out @p child, an in-flow block-level box in @p container's content, which is @p width
    /// wide and starts at @p contentTopLeft in its border box, the percentages of heights in it being of
    /// @p height, and moves @p flow past it. Its fragment is placed in @p container's border box, relative
    /// positioning aside.
    /// @see https://www.w3.org/TR/CSS2/visuren.html#block-formatting
    KRYS_NODISCARD LaidOutBlockBox LayoutBlockInFlow(const ElementBox &child, const ElementBox &container,
                                                     LayoutUnit width, Maybe<LayoutUnit> height,
                                                     LayoutPoint contentTopLeft, PlacedFloats &floats,
                                                     BlockFlow &flow) noexcept;

    /// @brief Whether the columns around a multi-column container that's being laid out in its own break
    /// its border box, @p height high.
    KRYS_NODISCARD bool IsBrokenByOuterColumns(const ElementBox &container, LayoutUnit height) noexcept;

    /// @brief Widens the vertical margins of @p child, laid out as @p laidOut, for its margin box to be a
    /// multiple of its `block-step-size` high.
    /// @see https://drafts.csswg.org/css-rhythm-1/#block-step-size
    static void AddBlockStep(const ElementBox &child, LaidOutBlockBox &laidOut) noexcept;

    /// @brief Moves the blocks at the end of a container whose margins collapsed through them up to
    /// @p contentBottom, where its content ends now that `margin-trim` has trimmed the margins there, and
    /// likewise in its last block, if its margins collapse with those in it.
    /// @see https://drafts.csswg.org/css-box-4/#margin-trim-block
    void MoveToTrimmedEnd(BoxFragment &container, LayoutUnit contentBottom) noexcept;

    /// @brief Lays out @p child, @p width wide between its margins and a block in a container whose border
    /// box starts at @p columnFlowTop in @p columnFlow, with @p layOut, which is given where its border
    /// box's top goes: at @p top, or if it doesn't fit there, further down. The flow breaks before it with
    /// @p appeal. @p undo undoes what else @p layOut did. A float's top margin, @p marginAbove, stays above
    /// it wherever it goes. What floats have of its later columns, @p skips, it leaves to them.
    template <typename TLayOut, typename TUndo>
    KRYS_NODISCARD LaidOutBlockBox LayoutInColumns(ColumnFlow &columnFlow, const ElementBox &child,
                                                   LayoutUnit width, LayoutUnit columnFlowTop, LayoutUnit top,
                                                   BreakAppeal appeal, const TLayOut &layOut,
                                                   const TUndo &undo, LayoutUnit marginAbove = 0_lu,
                                                   const List<ColumnFlow::Skip> &skips = {}) noexcept;

    /// @brief Whether @p box has its borders and padding in each of its columns.
    /// @see https://drafts.csswg.org/css-break-3/#break-decoration
    KRYS_NODISCARD static bool ClonesDecorations(const ElementBox &box) noexcept;

    KRYS_NODISCARD static bool AvoidsBreaksInside(const ElementBox &box) noexcept;

    /// @brief Records that @p box, laid out as @p laidOut, starts at @p top in the column flow it's in, in
    /// the column @p first, and ends in @p last, with nothing before its content if @p startsWithContent.
    void PlaceBlockInColumns(const ElementBox &box, LayoutUnit top, const LaidOutBlockBox &laidOut,
                             ColumnFlow::Column first, ColumnFlow::Column last,
                             bool startsWithContent) noexcept;

    /// @brief Records the baselines @p baselines of @p box, a block in a container whose top is at
    /// @p containerTop in the column flow it's in, that aren't its lines': the flow has those of its own
    /// lines, but for what a scroll container has in place of them.
    void PlaceBaselinesInColumns(const ElementBox &box, ColumnPlacements::Baselines baselines,
                                 LayoutUnit containerTop) noexcept;

    /// @brief The first in-flow block of @p box, or its last if @p isLast, whose `break-before` or
    /// `break-after` it takes on, if it does.
    /// @see https://drafts.csswg.org/css-break-3/#break-propagation
    KRYS_NODISCARD const ElementBox *BlockPropagatingBreak(const ElementBox &box, bool isLast) const noexcept;

    /// @brief What @p box, a block, asks for before it, with what its first block does.
    KRYS_NODISCARD ColumnBreak BreakBefore(const ElementBox &box) const noexcept;

    /// @brief What @p box, a block, asks for after it, with what its last block does.
    KRYS_NODISCARD ColumnBreak BreakAfter(const ElementBox &box) const noexcept;

    /// @brief The first row group of @p box, a table, or row, if it's a row group; or its last if
    /// @p isLast. None if a caption comes there.
    KRYS_NODISCARD static const ElementBox *EndTablePart(const ElementBox &box, bool isLast) noexcept;

    /// @brief What the items in the first row of @p container, a flex container or a grid, ask for before
    /// them.
    /// @see https://drafts.csswg.org/css-flexbox-1/#pagination
    KRYS_NODISCARD ColumnBreak BreakBeforeFirstRow(const ElementBox &container) const noexcept;

    /// @brief Has the flow of @p columns laid out again if @p breakBefore, what the first row of
    /// @p container asks for before it, isn't what that had gone by.
    void SetBreakBeforeRows(BlockLayoutColumns &columns, const ElementBox &container,
                            ColumnBreak breakBefore) noexcept;

    /// @brief An item of a flex container or a grid whose rows go in columns.
    struct ColumnRowItem
    {
      const ElementBox *Box {nullptr};

      /// @brief Its fragment, its border box's top before relative positioning, and its baselines, all in
      /// its container's border box, as it was laid out and as it comes to be in the columns.
      BoxFragment *Fragment {nullptr};
      LayoutUnit *Top {nullptr};
      Maybe<LayoutUnit> *FirstBaseline {nullptr};
      Maybe<LayoutUnit> *LastBaseline {nullptr};

      BlockLayoutEdges Margin;

      /// @brief What percentages in it are of.
      LayoutUnit ContainingBlockWidth;
      Maybe<LayoutUnit> ContainingBlockHeight;

      /// @brief Whether it's as high as its row.
      bool IsStretched {false};

      /// @brief Whether it stays as high as it was, whatever the ends of its columns leave empty in it.
      bool HasFixedHeight {false};

      /// @brief Whether percentages of its height don't resolve, though its container gives it one.
      bool HasIndefiniteHeight {false};

      /// @brief Whether it's as high as its content, whatever its style says.
      bool HasContentHeight {false};

      /// @brief The last row it spans.
      size_t LastRow {0};

      /// @brief A table cell's edges.
      Maybe<BlockLayoutBoxEdges> CellEdges {};

      /// @brief How far below its edges a table cell's content is where that's aligned in its row, and
      /// where it comes to be in the columns.
      LayoutUnit AlignedContentOffset {};
      LayoutUnit *ContentOffset {nullptr};
    };

    /// @brief A row of a flex container, a grid or a table. Once it's in a column flow, it's where that
    /// puts it, and as high as it comes to be there.
    struct ColumnRow
    {
      LayoutUnit Top;
      LayoutUnit Height;

      /// @brief Whether it's as high as it says, whatever the ends of columns leave empty in it.
      bool HasFixedHeight {false};

      /// @brief What a table's row asks for before and after it, besides its items.
      ColumnBreak BreakBefore {ColumnBreak::Auto};
      ColumnBreak BreakAfter {ColumnBreak::Auto};

      /// @brief The items that start in it.
      List<ColumnRowItem> Items {};
    };

    /// @brief Lays @p item out with its border box's top at @p top, as wide as it is, and @p height high if
    /// that's given.
    KRYS_NODISCARD LaidOutBlockBox LayOutRowItem(const ColumnRowItem &item, LayoutUnit top,
                                                 Maybe<LayoutUnit> height) noexcept;

    KRYS_NODISCARD bool IsUnbreakableItem(const ElementBox &item) const noexcept;

    /// @brief Lays @p item out in a column flow with @p place, which is given its border box's height, or
    /// null for its content's: as high as it was, and what the ends of its columns leave empty in it if it
    /// held its content. One that's as high as its row stays as high as its content, until the row's end is
    /// known.
    template <typename TPlace>
    KRYS_NODISCARD auto PlaceAsHighAsItWas(const ColumnRowItem &item, const TPlace &place) noexcept;

    /// @brief Has @p item be as it's laid out in a column flow, as @p laidOut. Its line has it where it is
    /// across the columns.
    void SetPlacedRowItem(BlockLayoutColumns &columns, const ColumnRowItem &item,
                          LaidOutBlockBox laidOut) noexcept;

    /// @brief Where a row or an item goes in @p columnFlow, @p gap below what's before it, which ends at
    /// @p end there. Like margins, what's between them ends with its column, and goes after a break. What's
    /// above the first, if @p isFirst, stays.
    KRYS_NODISCARD static LayoutUnit EndOfRowGap(ColumnFlow &columnFlow, LayoutUnit end, LayoutUnit gap,
                                                 bool isFirst) noexcept;

    /// @brief An item laid out in a column flow, how far it reaches there, where its margin box ends in its
    /// container, and how much higher it is than what it takes of the flow.
    struct PlacedColumnRowItem
    {
      LaidOutBlockBox LaidOut;
      ColumnFlow::FloatExtent Extent;
      LayoutUnit End;
      LayoutUnit Overflow;

      /// @brief How much of its bottom margin the end of its column cut off.
      LayoutUnit MarginCut;
    };

    /// @brief Puts @p items, those of a line of @p container, a column flex container, from its top down,
    /// one after another in the column flow it's in, from its content box's top at @p contentTop in its
    /// border box. The flow breaks before the first with @p firstAppeal. Returns where the last ends.
    /// @see https://drafts.csswg.org/css-flexbox-1/#pagination
    KRYS_NODISCARD LayoutUnit PlaceColumnItemsInColumns(
      BlockLayoutColumns &columns, const ElementBox &container, LayoutUnit contentTop,
      List<ColumnRowItem> &items, BreakAppeal firstAppeal = BreakAppeal::LastResort) noexcept;

    /// @brief Lays out what starts a row of a flex container or a grid in @p columnFlow at @p top, or in
    /// the next column if something in it has no room there and takes the rest along, with @p appeal to a
    /// break before it. @p place lays it out from where it goes, andreturns how far something reaches that
    /// has the row go to the next column, if anything does. Returns where the row goes.
    template <typename TPlace>
    KRYS_NODISCARD static LayoutUnit PlaceRowTogether(ColumnFlow &columnFlow, LayoutUnit top,
                                                      BreakAppeal appeal, const TPlace &place) noexcept;

    /// @brief Puts @p rows, those of @p container from its top down, in the column flow it's in, from its
    /// content box's top at @p contentTop in its border box: the items of each are in flows parallel to
    /// each other, and it goes to the next column whole if one at the top of it does. It's as high as they
    /// come to be. Returns where the last row ends.
    /// @see https://drafts.csswg.org/css-flexbox-1/#pagination
    /// @see https://drafts.csswg.org/css-grid-2/#pagination
    KRYS_NODISCARD LayoutUnit PlaceRowsInColumns(BlockLayoutColumns &columns, const ElementBox &container,
                                                 LayoutUnit contentTop, List<ColumnRow> &rows,
                                                 bool hasContentBefore = false) noexcept;

    /// @brief Moves @p flow, the content of @p container, which starts at @p contentTop in its border box,
    /// past the placeholder that @p spanner, a box spanning all of @p columns, leaves in it: an empty block
    /// clearing all floats, that margins don't collapse through, as the render tree's is. It ends the
    /// column set before it and starts the one after it.
    void PassColumnSpanner(const ElementBox &spanner, const ElementBox &container, LayoutUnit contentTop,
                           const PlacedFloats &floats, BlockLayoutColumns &columns, BlockFlow &flow) noexcept;

    /// @brief How @p box lays its content out as math, if it does.
    KRYS_NODISCARD MathLayoutType MathTypeOf(const ElementBox &box) const noexcept;

    /// @brief Whether math layout of @p type places its box's children itself.
    KRYS_NODISCARD static bool LaysOutMathContent(MathLayoutType type) noexcept;

    /// @brief Whether @p box is a child of a math container that takes part in its layout.
    KRYS_NODISCARD bool IsMathItem(const ElementBox &box) const noexcept;

    KRYS_NODISCARD bool IsMathTable(const ElementBox &table) const noexcept;

    /// @brief Whether an auto width makes @p box as wide as its content for being math: in a math
    /// container, and math itself but for a `<math>` displayed as a block and tokens that aren't in math.
    KRYS_NODISCARD bool ShrinksToFitAsMath(const ElementBox &box) const noexcept;

    /// @brief The glyphs and spacing of the operator @p box, stretched as what it's in stretches it.
    KRYS_NODISCARD MathOperatorLayout MathOperatorOf(const ElementBox &box) const noexcept;

    /// @brief Has the operator @p core stretch as @p stretch says.
    void StretchMathOperator(const ElementBox &core, const MathStretch &stretch) noexcept;

    /// @brief The minimum and maximum content widths of @p box, laid out as math: it doesn't wrap, so
    /// they're the same.
    KRYS_NODISCARD IntrinsicWidths MathIntrinsicWidths(const ElementBox &box) noexcept;

    /// @brief What a math container's content came to.
    struct MathChildrenLayout
    {
      /// @brief The container's content box's width.
      LayoutUnit Width;

      LayoutUnit Height;

      /// @brief Its baseline, from the container's border box's top.
      Maybe<LayoutUnit> Baseline;
    };

    /// @brief Lays out the children of @p container, a math container whose content box is @p width wide,
    /// or as wide as they need within @p minWidth and @p maxWidth if @p fitsContent, at @p contentOrigin in
    /// its border box, adding their fragments and what it draws to @p fragment.
    /// @see https://w3c.github.io/mathml-core/#layout-algorithms
    KRYS_NODISCARD MathChildrenLayout LayoutMathChildren(
      const ElementBox &container, LayoutUnit width, bool fitsContent, Maybe<LayoutUnit> minWidth,
      Maybe<LayoutUnit> maxWidth, Maybe<LayoutUnit> percentageBasis, Maybe<LayoutUnit> definiteHeight,
      LayoutPoint contentOrigin, PlacedFloats &placedFloats, BoxFragment &fragment) noexcept;

    /// @brief Whether an auto width shrinks @p box to fit its content, as a form control's or a `legend`'s
    /// does (unless what it's in decides its width, as a grid or a stretching flex container does).
    /// @see https://html.spec.whatwg.org/multipage/rendering.html#form-controls
    KRYS_NODISCARD bool ShrinksToFitAsControl(const ElementBox &box) const noexcept;

    /// @brief A fieldset's rendered legend, laid out.
    struct RenderedLegendLayout
    {
      LaidOutBlockBox LaidOut;

      /// @brief Its top left in the fieldset's border box, before relative positioning.
      LayoutPoint Position;

      /// @brief The width of the fieldset's content box, its containing block.
      LayoutUnit ContainingBlockWidth;

      /// @brief The fieldset's border at its block-start side.
      LayoutUnit Border;

      /// @brief How far the legend, with its bottom margin, reaches past that, which the fieldset's content
      /// starts after.
      LayoutUnit Space;

      /// @brief Where its fragment goes among the fieldset's children.
      size_t Index {0};
    };

    /// @brief The rendered legend of @p box, if it's a fieldset with one.
    KRYS_NODISCARD static const ElementBox *RenderedLegendOf(const ElementBox &box) noexcept;

    /// @brief Lays out @p legend, the rendered legend of @p fieldset, whose content box is @p contentWidth
    /// wide (and @p contentHeight high, if that's definite) inside @p edges: across the fieldset as a block
    /// would be, or as its `text-align` says, which its `align` attribute maps to; and in the middle of the
    /// border, or from its top if it's taller. Its top margin is ignored, as in Chrome.
    /// @see https://html.spec.whatwg.org/multipage/rendering.html#rendered-legend
    KRYS_NODISCARD RenderedLegendLayout LayoutRenderedLegend(
      const ElementBox &fieldset, const ElementBox &legend, const BlockLayoutBoxEdges &edges,
      LayoutUnit contentWidth, Maybe<LayoutUnit> contentHeight, PlacedFloats &placedFloats) noexcept;

    /// @brief Adds @p legend to @p fragment, its fieldset's, whose content box is @p contentHeight high if
    /// that's definite: the fieldset's border goes through the middle of it, if it's taller, with a gap
    /// for it.
    void PlaceRenderedLegend(RenderedLegendLayout legend, Maybe<LayoutUnit> contentHeight,
                             BoxFragment &fragment) noexcept;

    /// @brief A fragment under another, and where its border box is from the other's.
    struct DescendantFragment
    {
      BoxFragment *Fragment;
      LayoutPoint Offset;
    };

    /// @brief The fragment @p box generated under @p fragment, if any.
    KRYS_NODISCARD static Maybe<DescendantFragment> FragmentUnder(BoxFragment &fragment,
                                                                  const ElementBox &box) noexcept;

    /// @brief The box @p element, in the shadow tree of @p box's element, generates, if any.
    KRYS_NODISCARD const ElementBox *BoxOfPart(const ElementBox &box, const Element *element) const noexcept;

    /// @brief The slider whose container part generated the flex container @p box, if one did: its other
    /// parts are blocks.
    KRYS_NODISCARD const HTMLInputElement *SliderOfContainer(const ElementBox &box) const noexcept;

    /// @brief The height the ticks of the slider whose container @p box is need, if it's one
    /// with ticks.
    KRYS_NODISCARD Maybe<LayoutUnit> SliderContainerTicksHeight(const ElementBox &box) const noexcept;

    /// @brief If @p box is a slider's container, laid out in @p fragment, moves the thumb from the start of
    /// its track to where its value is along it.
    void MoveSliderThumb(const ElementBox &box, BoxFragment &fragment) const noexcept;

    /// @brief Whether @p box holds a text control's text.
    KRYS_NODISCARD bool IsTextControlInnerText(const ElementBox &box) const noexcept;

    /// @brief Whether @p box is a control's the theme draws as a checkbox or a radio button.
    KRYS_NODISCARD bool IsThemedCheckable(const ElementBox &box) const noexcept;

    /// @brief Whether @p box is an `input`'s showing a button.
    KRYS_NODISCARD bool IsInputButton(const ElementBox &box) const noexcept;

    /// @brief Whether @p box is a line high even with nothing in it, as the render tree has it: an editing
    /// host, a table cell in one, an `input` button, a file input, or what holds a text control's text.
    KRYS_NODISCARD bool HasLineIfEmpty(const ElementBox &box) const noexcept;

    /// @brief The baseline of the line @p box would have if it weren't empty, from its border box's top,
    /// with
    /// @p contentTop above its content.
    KRYS_NODISCARD static LayoutUnit EmptyLineBaseline(const ElementBox &box, LayoutUnit contentTop) noexcept;

    /// @brief How high @p fragment's first line is, or its content if that's higher; or the fragment if it
    /// has no lines.
    KRYS_NODISCARD static LayoutUnit FirstLineHeight(const BoxFragment &fragment) noexcept;

    /// @brief Centres @p input's text, or the container of its text and decorations, in its content box
    /// @p contentBox, in its fragment @p fragment. The container fills the content box if it's lower, and
    /// is no higher than the border box, @p borderBoxHeight high; text higher than that is cut to the
    /// content box. @p baseline becomes its text's, and @p firstBaseline
    /// and @p lastBaseline move with it.
    /// @see https://html.spec.whatwg.org/multipage/rendering.html#the-input-element-as-a-text-entry-widget
    void PlaceTextFieldContent(const ElementBox &box, const HTMLInputElement &input,
                               const LayoutRect &contentBox, LayoutUnit borderBoxHeight,
                               Maybe<LayoutUnit> percentageBasis, PlacedFloats &placedFloats,
                               BoxFragment &fragment, Maybe<LayoutUnit> &baseline,
                               Maybe<LayoutUnit> &firstBaseline, Maybe<LayoutUnit> &lastBaseline) noexcept;

    /// @brief Places @p placeholder over the text it stands in for in @p control, whose fragment is
    /// @p fragment: at a `textarea`'s content box @p contentBox's top left, or in a text field, at the
    /// start of its text and centred on it.
    void PlacePlaceholder(const ElementBox &box, const HTMLTextFormControlElement &control,
                          const LayoutRect &contentBox, LaidOutBlockBox &placeholder,
                          BoxFragment &fragment) noexcept;

    /// @brief Whether @p box is a multi-column container: a block container with a column count or width,
    /// as the render tree makes columns for (not for one with no children, or a pseudo-element's).
    /// @see https://drafts.csswg.org/css-multicol-1/#multi-column-container
    KRYS_NODISCARD bool IsBlockLayoutMulticol(const ElementBox &box) const noexcept;

    /// @brief The multi-column container whose columns @p box spans, if it's a spanner: a block-level box
    /// in normal flow with `column-span: all`, in the container's block formatting context, with no
    /// containing block for fixed boxes between them.
    /// @see https://drafts.csswg.org/css-multicol-1/#column-span
    KRYS_NODISCARD const ElementBox *SpannedMulticol(const ElementBox &box) const noexcept;

    /// @brief Whether the last of what's in @p box spans its columns.
    KRYS_NODISCARD bool EndsWithAnySpanner(const ElementBox &box) const noexcept;

    /// @brief Collects the spanners of the multi-column container @p multicol under @p box, in tree order.
    void CollectColumnSpanners(const ElementBox &multicol, const ElementBox &box,
                               List<const ElementBox *> &spanners) const noexcept;

    /// @brief Lays out the multi-column container @p box, its content box @p usedWidth wide, with @p
    /// layout, once per column height its balancing tries, as the render tree's does: its columns as many
    /// and as wide as fit, and its flow paginated into them. Stops if its auto scrollbars change, which
    /// @p scrollbarsChanged tells, for it to be laid out afresh with them.
    /// @see https://drafts.csswg.org/css-multicol-1/#pseudo-algorithm
    template <typename TLayout>
    KRYS_NODISCARD LaidOutBlockBox LayoutMulticolBox(const ElementBox &box, LayoutUnit usedWidth,
                                                     Maybe<LayoutUnit> definiteHeight,
                                                     Maybe<LayoutUnit> maxHeight,
                                                     const BlockLayoutBoxEdges &edges, const TLayout &layout,
                                                     bool &scrollbarsChanged) noexcept;

    /// @brief Where @p top in the border box of @p box, a multi-column container in the flow of @p outer,
    /// is in that.
    KRYS_NODISCARD LayoutUnit OuterFlowOffset(BlockLayoutColumns &outer, const ElementBox &box,
                                              LayoutUnit top) noexcept;

    /// @brief A multi-column container's columns and spanners: how high they are together, with the last
    /// margins, and their baselines from its border box's top.
    struct ColumnSetsLayout
    {
      LayoutUnit Height;
      ColumnPlacements::Baselines Baselines;
    };

    /// @brief Lays out the column sets and spanners of the multi-column container @p box, whose flow is
    /// @p flowHeight high, in @p fragment: one after the other in its content box (@p usedWidth wide, at
    /// @p contentLeft and @p contentTop), each set as high as its columns, with what they have of the flow.
    /// Null if balancing takes another layout of the flow, in columns of another height.
    KRYS_NODISCARD Maybe<ColumnSetsLayout> LayoutColumnSets(const ElementBox &box, LayoutUnit usedWidth,
                                                            Maybe<LayoutUnit> percentageBasis,
                                                            LayoutUnit contentLeft, LayoutUnit contentTop,
                                                            LayoutUnit flowHeight,
                                                            BoxFragment &fragment) noexcept;

    /// @brief The multi-column container whose flow the content of @p box is in, if it's in it through
    /// block containers in normal flow that columns can break in.
    KRYS_NODISCARD BlockLayoutColumns *PaginatingColumns(const ElementBox &box) const noexcept;

    /// @brief `PaginatingColumns`, or if @p isMulticol the one whose flow @p box, a multi-column container,
    /// is in itself.
    KRYS_NODISCARD BlockLayoutColumns *PaginatingColumnsAround(const ElementBox &box) const noexcept;

    KRYS_NODISCARD BlockLayoutColumns *PaginatingColumns(const ElementBox &box,
                                                         bool isMulticol) const noexcept;

    /// @brief Where @p box's border box's top is in the column flow it's in, from the flow's start.
    KRYS_NODISCARD LayoutUnit FlowTopOf(const ElementBox &box) const noexcept;

    /// @brief Whether @p table, a `<table>` in quirks mode, has nothing to show, so that it's 0 high, with
    /// no borders.
    /// @see https://quirks.spec.whatwg.org/#the-collapsing-table-quirk
    KRYS_NODISCARD bool CollapsesInQuirksMode(const ElementBox &table, const TableGrid &grid) const noexcept;

    /// @brief @p table's margins, borders and padding, without the borders it hasn't when it collapses in
    /// quirks mode.
    KRYS_NODISCARD BlockLayoutBoxEdges
      UsedTableBoxEdges(const ElementBox &table, const TableGrid &grid, LayoutUnit containingBlockWidth,
                        const Maybe<TableCollapsedBorders> &collapsed) const noexcept;

    /// @brief The margins, borders and padding of @p item, a flex or grid item in a container @p width
    /// wide: a table's are the ones it's laid out with, which can be collapsed.
    KRYS_NODISCARD BlockLayoutBoxEdges ItemBoxEdges(const ElementBox &item, LayoutUnit width) const noexcept;

    /// @brief Whether @p cell, a `<td>` or `<th>` in quirks mode with a `nowrap` attribute, is at least as
    /// wide as its fixed width.
    /// @see https://quirks.spec.whatwg.org/#the-table-cell-nowrap-minimum-width-calculation-quirk
    KRYS_NODISCARD bool IsNowrapCellInQuirksMode(const ElementBox &cell) const noexcept;

    /// @brief A table's column widths and its own, as an automatic table layout measures them, as the
    /// render tree's does: each column as wide as its widest cell needs at least and would take at most,
    /// asking for the largest fixed width or percentage of its cells.
    /// @see https://www.w3.org/TR/CSS2/tables.html#auto-table-layout
    KRYS_NODISCARD TableWidths TableIntrinsicWidths(const ElementBox &table, const TableGrid &grid) noexcept;

    /// @brief A table's column widths and its own, as a fixed table layout measures them, as the render
    /// tree's does: each column's from its column or column group, or else from the cell in the first row
    /// over it, and the table's from those and its specified width.
    /// @see https://www.w3.org/TR/CSS2/tables.html#fixed-table-layout
    KRYS_NODISCARD TableWidths FixedTableIntrinsicWidths(const ElementBox &table,
                                                         const TableGrid &grid) noexcept;

    /// @brief How wide the intrinsic sizing keyword @p size makes a table whose content's widths are
    /// @p content, with @p available of its containing block's width left for it; nothing for any other
    /// value.
    template <typename TSize>
    KRYS_NODISCARD static Maybe<LayoutUnit>
      TableKeywordWidth(const TSize &size, const IntrinsicWidths &content, LayoutUnit available) noexcept;

    /// @brief @p table's minimum and maximum border box widths: its content's, or its specified width if
    /// that isn't a percentage, within its minimum and maximum widths, but never less than its content's
    /// minimum.
    /// @see https://drafts.csswg.org/css-tables-3/#computing-the-table-width
    KRYS_NODISCARD IntrinsicWidths TableBorderBoxIntrinsicWidths(const ElementBox &table) noexcept;

    /// @brief A caption's minimum width, with its fixed margins, which a table is at least as wide as.
    KRYS_NODISCARD LayoutUnit TableCaptionMinimumWidth(const ElementBox &caption) noexcept;

    /// @brief Where a fixed table layout puts the columns in a table @p tableWidth wide less its borders,
    /// padding and spacing, as the render tree's does: fixed widths and percentages, then auto columns
    /// sharing what's left, or if there are none or it doesn't fit, the fixed widths growing and the
    /// percentages sharing what the fixed widths leave.
    KRYS_NODISCARD static List<LayoutUnit> FixedTableColumnPositions(const TableGrid &grid,
                                                                     const List<TableColumnLayout> &columns,
                                                                     float tableWidth,
                                                                     float spacing) noexcept;

    /// @brief The content height a table's sizing property gives, as the render tree computes it: an HTML
    /// table's or a `box-sizing: border-box` one's includes its borders and padding (@p borderAndPadding).
    template <typename TSize>
    KRYS_NODISCARD Maybe<LayoutUnit> TableContentHeight(const ElementBox &table, const TSize &size,
                                                        LayoutUnit borderAndPadding,
                                                        Maybe<LayoutUnit> containingBlockHeight) noexcept;

    /// @brief A table's border box width from a sizing property, which for an HTML table includes its
    /// borders and padding, and for a CSS table includes them only with `box-sizing: border-box`.
    template <typename TSize>
    KRYS_NODISCARD Maybe<LayoutUnit> TableSpecifiedWidth(const ElementBox &table, const TSize &size,
                                                         LayoutUnit containingBlockWidth,
                                                         LayoutUnit borderAndPadding) noexcept;

    /// @brief Shares what a cell spanning columns needs and asks for between them, as the render tree's
    /// automatic table layout does: its minimum to the auto columns first, its maximum in proportion to
    /// theirs, and a percentage over the columns without one. Returns how wide its percentage would make
    /// the table.
    KRYS_NODISCARD static float AddSpanningTableCellWidths(List<TableColumnLayout> &columns,
                                                           const TableGridCell &cell,
                                                           const TableCellWidth &width, float cellMinimum,
                                                           float cellMaximum, float spacing) noexcept;

    /// @brief Gives a table's columns their widths, as the render tree's automatic table layout does: each
    /// at least its minimum, then percentage columns their share, fixed columns their width, and auto
    /// columns the rest in proportion to their maximums, with what's left spread over fixed, percentage,
    /// then all columns; or if they don't fit, taking back from auto, fixed, then percentage columns.
    void DistributeTableColumnWidths(List<TableColumnLayout> &columns, float tableWidth,
                                     bool hasPercent) noexcept;

    /// @brief A flex item on its way through flex layout.
    struct FlexItemLayout
    {
      const ElementBox *Box;
      BlockLayoutBoxEdges Edges;

      /// @brief Its borders and padding along the main axis, without its scrollbars.
      LayoutUnit MainBorderAndPadding;

      /// @brief Its flex base size, hypothetical main size, limits and flexed size: its inner size, which
      /// takes in its scrollbars, as the render tree has it.
      LayoutUnit BaseSize;
      LayoutUnit HypotheticalSize;
      LayoutUnit MinSize;
      Maybe<LayoutUnit> MaxSize;
      LayoutUnit FlexedSize;

      /// @brief The most that its MinSize can be, if its content is only to be measured for that if it
      /// shrinks: it's as large as that without.
      Maybe<LayoutUnit> UnmeasuredMinSize;
      bool Frozen {false};
      /// @brief Whether its flex basis is definite: a length, or its main size's.
      bool DefiniteBasis {false};

      css::used::SelfAlignment Alignment;
      BoxFragment Fragment;

      /// @brief Where it goes in its line, its border box's from the line's start, along the cross axis.
      LayoutUnit CrossOffset;

      /// @brief Where its border box goes along the main axis, from the start of the container's content
      /// box (or from its end, if the axis runs from there).
      LayoutUnit MainOffset;

      /// @brief Where its border box's top went in the container's border box, before relative positioning.
      LayoutUnit Top;

      /// @brief Whether it's in a column, whose main axis is vertical.
      bool InColumn {false};

      /// @brief Its first and last line boxes' baselines, from its border box's top, as it's laid out.
      Maybe<LayoutUnit> FirstBaseline;
      Maybe<LayoutUnit> LastBaseline;
      Maybe<LayoutUnit> FirstBaselineAcross;
      Maybe<LayoutUnit> LastBaselineAcross;

      /// @brief Whether those it shares its baseline with are aligned at the cross end.
      bool IsBaselineFromEnd {false};

      /// @brief Its margin box's ascent, if it's aligned by its baseline in its line.
      Maybe<LayoutUnit> Ascent;

      /// @brief How thick it makes its line, along the cross axis: its margin box's size, or the largest
      /// ascent and descent so far, if it's aligned by its baseline.
      LayoutUnit LineContribution;

      /// @brief In a column, its inner width.
      LayoutUnit CrossSize;

      /// @brief In a row, the content height its content makes it at its flexed width.
      LayoutUnit ContentHeight;

      KRYS_NODISCARD LayoutUnit MainMargins() const noexcept
      {
        return InColumn ? Edges.Margin.Top + Edges.Margin.Bottom : Edges.Margin.Left + Edges.Margin.Right;
      }

      /// @brief Its margin box's size along the cross axis, as it's laid out.
      KRYS_NODISCARD LayoutUnit CrossMarginBoxSize() const noexcept
      {
        return InColumn ? Fragment.BorderBoxRect.Width() + Edges.Margin.Left + Edges.Margin.Right
                        : Fragment.BorderBoxRect.Height() + Edges.Margin.Top + Edges.Margin.Bottom;
      }

      KRYS_NODISCARD LayoutUnit ConstrainedSize(LayoutUnit size) const noexcept
      {
        return std::max(MinSize, MaxSize ? std::min(size, *MaxSize) : size);
      }
    };

    /// @brief What a flex container's items came to: the height they ask for, and the container's first and
    /// last baselines, from its border box's top.
    struct FlexContentLayout
    {
      LayoutUnit Height;
      Maybe<LayoutUnit> FirstBaseline;
      Maybe<LayoutUnit> LastBaseline;
      /// @brief The bottom of its items' margin boxes, which its padding goes below for scrolling.
      LayoutUnit ItemsBottom;
    };

    KRYS_NODISCARD static css::used::SelfAlignment
      GridItemAlignment(const ElementBox &container, const ElementBox &item, bool inlineAxis) noexcept;

    /// @brief @p item's edges with percentages of @p areaWidth, less the margins `margin-trim` trims.
    KRYS_NODISCARD BlockLayoutBoxEdges GridItemEdges(const ElementBox &item,
                                                     LayoutUnit areaWidth) const noexcept;

    /// @brief The content height of @p item, with the edges @p edges, in a row area @p areaHeight high of
    /// @p container, if it's stretched down it: with an auto height and block margins that aren't auto, and
    /// with a ratio, only by `stretch` rather than `normal`, and if its width isn't what sizes it. A limit
    /// that's its content's height is @p contentHeight, if that's known.
    /// @see https://drafts.csswg.org/css-grid-2/#grid-item-sizing
    KRYS_NODISCARD static Maybe<LayoutUnit>
      StretchedGridItemHeight(const ElementBox &container, const ElementBox &item,
                              const BlockLayoutBoxEdges &edges, Maybe<LayoutUnit> areaHeight,
                              Maybe<LayoutUnit> contentHeight = null) noexcept;

    /// @brief Lays @p item out in a grid area @p areaWidth wide and, once the rows are sized, @p areaHeight
    /// high: an auto width or height stretched across the area if its alignment stretches it and its
    /// margins in that axis aren't auto, or else the width shrunk to fit, within its min and max sizes, as
    /// the render tree has it; a replaced box or table keeps its own size unless it's stretched. If
    /// @p measures is set, only its sizes and baselines are asked for.
    /// @see https://drafts.csswg.org/css-grid-2/#grid-item-sizing
    KRYS_NODISCARD LaidOutBlockBox LayOutGridItem(const ElementBox &container, const ElementBox &item,
                                                  LayoutUnit areaWidth, Maybe<LayoutUnit> areaHeight,
                                                  PlacedFloats &floats, bool measures = false) noexcept;

    /// @brief What the content of @p item, an item with the edges @p edges laid out @p laidOut in a flex or
    /// grid container, makes its content height there: a table's, its height.
    KRYS_NODISCARD static LayoutUnit FlowContentHeight(const ElementBox &item, const LaidOutBlockBox &laidOut,
                                                       const BlockLayoutBoxEdges &edges) noexcept;

    /// @brief What @p container takes from its parent grid if it's a subgrid.
    KRYS_NODISCARD const GridSubgridParent *SubgridParentOf(const ElementBox &container) const noexcept;

    class GridMeasurer;

    /// @brief Puts the children of @p container, a flex or grid container, in @p fragment in the order
    /// they're painted in: `order`-modified document order, absolutely positioned ones as if theirs were 0.
    /// @see https://drafts.csswg.org/css-flexbox-1/#order-modified-document-order
    static void SortByOrder(const ElementBox &container, BoxFragment &fragment) noexcept;

    /// @brief How far an item of @p itemSize goes into an alignment container @p containerSize long, at its
    /// end: with `safe`, never past its start.
    KRYS_NODISCARD static LayoutUnit GridOverflowAlignmentOffset(css::used::OverflowAlignment overflow,
                                                                 LayoutUnit containerSize,
                                                                 LayoutUnit itemSize) noexcept;

    /// @brief Whether @p item is aligned by its baseline along either axis of @p container.
    KRYS_NODISCARD static bool IsAlignedByBaseline(const ElementBox &container,
                                                   const ElementBox &item) noexcept;

    /// @brief What a grid item shares its baseline by along an axis: the largest ascent in its group, or how
    /// far it moves for that.
    struct GridItemBaselineSharing
    {
      Maybe<LayoutUnit> GroupAscent {};
      Maybe<LayoutUnit> Shim {};
    };

    struct GridItemPosition
    {
      /// @brief Its border box's top left corner, before relative positioning moves it.
      LayoutPoint Location;
      LayoutUnit MarginBottom;
      bool HasAutoMarginsDown {false};
    };

    /// @brief Puts @p item, laid out as @p laidOut with the margins @p margin, where it's aligned in @p area,
    /// from the start of @p container's content box, which is at @p contentOrigin and @p contentWidth wide.
    /// @param justify What it shares its baseline by along its row, if it does.
    /// @param align The same along its column.
    GridItemPosition PlaceGridItem(const ElementBox &container, const ElementBox &item,
                                   LaidOutBlockBox &laidOut, BlockLayoutEdges margin, const LayoutRect &area,
                                   LayoutPoint contentOrigin, LayoutUnit contentWidth,
                                   const GridItemBaselineSharing &justify,
                                   const GridItemBaselineSharing &align) noexcept;

    /// @brief Lays a grid container's items out in its content box, @p width wide and @p definiteHeight
    /// high if that's definite, or else between @p minHeight and @p maxHeight, at @p contentOrigin in its
    /// border box, as the render tree does: its tracks sized, each item in its grid area, aligned by its
    /// self alignment, baseline alignment included, or its auto margins, and its baselines from them.
    /// Absolutely positioned children's static positions are its content box's start, and their grid
    /// areas are kept for when it's their containing block.
    /// @see https://drafts.csswg.org/css-grid-2/#layout-algorithm
    KRYS_NODISCARD FlexContentLayout LayoutGridItems(const ElementBox &container, LayoutUnit width,
                                                     Maybe<LayoutUnit> definiteHeight,
                                                     Maybe<LayoutUnit> minHeight, Maybe<LayoutUnit> maxHeight,
                                                     LayoutPoint contentOrigin, PlacedFloats &floats,
                                                     BoxFragment &fragment) noexcept;

    /// @brief A flex line: its items, and where it goes along the cross axis and how much of it it takes.
    struct FlexLineLayout
    {
      List<FlexItemLayout> Items;
      LayoutUnit CrossOffset;
      LayoutUnit CrossSize;
    };

    /// @brief Freezes @p items, whose flexed sizes are settled, taking them out of the free space and the
    /// flex factors the rest share.
    static void FreezeFlexItems(Span<FlexItemLayout *const> items, LayoutUnit &freeSpace, double &totalGrow,
                                double &totalShrink, double &totalWeightedShrink) noexcept;

    /// @brief Whether the items of @p line, with @p gap between them, are larger than @p mainSize together.
    KRYS_NODISCARD static bool MayShrink(const FlexLineLayout &line, LayoutUnit mainSize,
                                         LayoutUnit gap) noexcept;

    /// @brief Resolves the flexible lengths of @p line's items in a main size @p mainSize with @p gap
    /// between the items, as the render tree does: the inflexible ones are frozen at their hypothetical
    /// sizes, and the rest share the free space by their flex factors, scaled by their base sizes when
    /// shrinking, until none breaks its limits.
    /// @see https://drafts.csswg.org/css-flexbox-1/#resolve-flexible-lengths
    static void ResolveFlexibleLengths(FlexLineLayout &line, LayoutUnit mainSize, LayoutUnit gap) noexcept;

    /// @brief A flex item's minimum and maximum widths with its margins, for its container's: its border
    /// box's, and its margins that don't depend on the container's width.
    KRYS_NODISCARD IntrinsicWidths FlexItemOuterIntrinsicWidths(const ElementBox &item,
                                                                const KnownHeights &heights = {}) noexcept;

    /// @brief How the item of style @p itemStyle in a flex container of style @p style is aligned along the
    /// cross axis.
    /// @see https://drafts.csswg.org/css-flexbox-1/#align-items-property
    KRYS_NODISCARD static css::used::SelfAlignment
      FlexItemAlignment(const css::ComputedStyle &style, const css::ComputedStyle &itemStyle) noexcept;

    /// @brief @p item's edges in a flex container @p width wide: an orthogonal item's borders, padding and
    /// scrollbars, which are on its own sides, on its flow's.
    KRYS_NODISCARD BlockLayoutBoxEdges FlexItemEdges(const ElementBox &item, LayoutUnit width) const noexcept;

    /// @brief The content height of @p item, with the edges @p edges, in the flex container @p container,
    /// @p containerHeight high if that's definite, before it's laid out: its container's, if it's stretched
    /// in a single row that high, which makes it definite; else nothing.
    /// @see https://drafts.csswg.org/css-flexbox-1/#definite-sizes
    KRYS_NODISCARD static Maybe<LayoutUnit>
      StretchedFlexItemHeight(const ElementBox &container, const ElementBox &item,
                              const BlockLayoutBoxEdges &edges, Maybe<LayoutUnit> containerHeight) noexcept;

    /// @brief A flex container's minimum and maximum content widths, as the render tree measures them: in a
    /// row, its items side by side (or for the minimum, if it wraps, the widest); in a column, the widest.
    /// @see https://drafts.csswg.org/css-flexbox-1/#intrinsic-cross-sizes
    KRYS_NODISCARD IntrinsicWidths FlexIntrinsicWidths(const ElementBox &container) noexcept;

    /// @brief Whether percentages of the height @p item is flexed to don't resolve: only in a column of
    /// definite height, @p containerHeight, or from a definite flex basis, is that definite.
    /// @see https://drafts.csswg.org/css-flexbox-1/#definite-sizes
    KRYS_NODISCARD static bool HasIndefiniteFlexedHeight(const FlexItemLayout &item,
                                                         Maybe<LayoutUnit> containerHeight) noexcept;

    /// @brief Lays @p item out at its flexed size in a flex container @p width wide and @p containerHeight
    /// high, if that's definite; in a row, @p innerHeight high if it's given.
    KRYS_NODISCARD LaidOutBlockBox LayOutFlexedItem(const FlexItemLayout &item, LayoutUnit width,
                                                    Maybe<LayoutUnit> containerHeight,
                                                    Maybe<LayoutUnit> innerHeight,
                                                    PlacedFloats &floats) noexcept;

    /// @brief Lays out the items of @p container, a flex container whose content box is @p width wide, and
    /// @p definiteHeight high if that's definite (with @p minHeight and @p maxHeight limiting an auto one),
    /// at @p contentOrigin in its border box, as the render tree does, adding their fragments to
    /// @p fragment in their order; and returns the height its content asks for and its baselines.
    /// @see https://drafts.csswg.org/css-flexbox-1/#layout-algorithm
    KRYS_NODISCARD FlexContentLayout LayoutFlexItems(const ElementBox &container, LayoutUnit width,
                                                     Maybe<LayoutUnit> definiteHeight,
                                                     bool hasIndefiniteHeight, Maybe<LayoutUnit> minHeight,
                                                     Maybe<LayoutUnit> maxHeight, LayoutPoint contentOrigin,
                                                     PlacedFloats &floats, BoxFragment &fragment) noexcept;

    /// @brief Lays out a table, as the render tree does in the separated borders model: its columns sized
    /// by the automatic table layout, its rows as high as their highest cell, or their cells' baselines
    /// need, and its cells stretched to their rows, with their content aligned in them by
    /// `vertical-align`.
    /// @see https://www.w3.org/TR/CSS2/tables.html
    KRYS_NODISCARD LaidOutBlockBox LayoutTableBox(const ElementBox &table, LayoutUnit containingBlockWidth,
                                                  Maybe<LayoutUnit> containingBlockHeight,
                                                  LayoutUnit contentLeft, LayoutUnit top,
                                                  Maybe<LayoutUnit> borderBoxWidthBesideFloats,
                                                  Maybe<LayoutUnit> givenWidth = null,
                                                  Maybe<LayoutUnit> givenHeight = null,
                                                  bool measuresContentHeight = false) noexcept;

    /// @brief How high a table's row is, how far below its top its baseline is, if its cells have one, and
    /// how far what's in them reaches below that.
    struct TableRowSize
    {
      LayoutUnit Height;
      LayoutUnit Baseline {};
      LayoutUnit Descent {};
    };

    /// @brief How high @p cell, laid out as @p laidOut with the edges @p edges, asks its rows to be.
    KRYS_NODISCARD LayoutUnit TableCellHeight(const ElementBox &cell, const LaidOutBlockBox &laidOut,
                                              const BlockLayoutBoxEdges &edges) const noexcept;

    /// @brief Has @p row, the first that @p cell is in, make room for it.
    /// @param spansRows Whether it's in others too, which make room for its height with this one.
    void AddTableCellToRow(TableRowSize &row, const ElementBox &cell, const LaidOutBlockBox &laidOut,
                           const BlockLayoutBoxEdges &edges, bool spansRows) const noexcept;

    /// @brief The fragment of @p row, at @p rect in its row group, without its cells.
    /// @param spacing The border spacing at its ends.
    KRYS_NODISCARD BoxFragment StartTableRow(const ElementBox &row, const LayoutRect &rect,
                                             LayoutUnit spacing) noexcept;

    /// @brief Puts @p fragment, the table cell @p cell's, at @p rect in its row, with its content
    /// @p contentOffset further down, in a table whose content box is @p tableContentWidth wide.
    /// @param offsetsBasis The height that relative offsets go by, if it's definite.
    /// @param collapsed Whether the table's borders collapse.
    /// @param columns The columns that it's laid out in, if it is.
    void PlaceTableCell(const ElementBox &cell, BoxFragment &fragment, const BlockLayoutBoxEdges &edges,
                        const LayoutRect &rect, LayoutUnit contentOffset, LayoutUnit tableContentWidth,
                        Maybe<LayoutUnit> offsetsBasis, bool collapsed, BlockLayoutColumns *columns) noexcept;

    /// @brief What @p cell, whose edges are @p edges and which is given the width @p specified, asks of its
    /// columns.
    KRYS_NODISCARD CachedLayout::CellWidths AskedTableCellWidths(const ElementBox &cell,
                                                                 const BlockLayoutBoxEdges &edges,
                                                                 const TableCellWidth &specified) noexcept;

    /// @brief Gives the boxes around @p box, which is laid out by itself, what laying it out asks of them.
    void EnterAlone(const ElementBox &box, LayoutUnit containingBlockWidth, LayoutSize viewportSize) noexcept;

    /// @brief Gives the inline formatting context and float placement the geometry of a row group or row,
    /// at @p rect in its parent.
    void SetTablePartGeometry(const ElementBox &box, const LayoutRect &rect) noexcept;

    /// @brief Whether @p box is a form control's, which sizes itself as a replaced box does; a fieldset
    /// isn't one.
    KRYS_NODISCARD bool IsFormControlBox(const Box &box) const noexcept;

    /// @brief Whether @p box, laid out in a table cell whose row isn't sized yet, is only as high as its
    /// minimum height, so that what it scrolls doesn't size the row: a scroll container with a percentage
    /// height directly in the cell, if the cell's height is fixed or its table's isn't auto. (In any other
    /// cell its content sizes it, as in Chrome.)
    /// @see https://drafts.csswg.org/css-tables-3/#row-layout
    KRYS_NODISCARD bool LeavesTableRowUnsized(const ElementBox &box) const noexcept;

    /// @brief Whether @p table's height is specified, rather than its content's.
    KRYS_NODISCARD static bool TableSpecifiesHeight(const ElementBox &table) noexcept;

    /// @brief Whether a cell, laid out @p laidOut and stretched @p height high, is laid out again that high
    /// for what's in it with percentage heights to resolve them against: if its own height is fixed, or the
    /// table has a height that stretches it. In any other cell they act as auto.
    /// @see https://drafts.csswg.org/css-tables-3/#row-layout
    KRYS_NODISCARD static bool TableCellResolvesPercentageHeights(const ElementBox &cell,
                                                                  const LaidOutBlockBox &laidOut,
                                                                  LayoutUnit height) noexcept;

    /// @brief Whether the image @p box takes no space, as the render tree's do: an inline one that failed
    /// to load with an empty `alt`, unless it's sized in quirks mode.
    KRYS_NODISCARD bool ImageCollapsesToEmpty(const ElementBox &box) const noexcept;

    /// @brief Whether @p cell aligns its content to its row's baseline.
    KRYS_NODISCARD static bool TableCellIsBaselineAligned(const ElementBox &cell) noexcept;

    /// @brief A cell's baseline from its border box's top: its first line's, or else the bottom of its
    /// content box.
    /// @see https://www.w3.org/TR/CSS2/tables.html#height-layout
    KRYS_NODISCARD static LayoutUnit TableCellBaseline(const LaidOutBlockBox &cell,
                                                       const BlockLayoutBoxEdges &edges) noexcept;

    /// @brief How far a cell's content moves down to align it in a row @p rowHeight high whose baseline is
    /// @p rowBaseline: to the baseline, or the top, middle or bottom.
    KRYS_NODISCARD static LayoutUnit TableCellContentOffset(const ElementBox &cell,
                                                            const LaidOutBlockBox &laidOut,
                                                            const BlockLayoutBoxEdges &edges,
                                                            LayoutUnit rowHeight,
                                                            LayoutUnit rowBaseline) noexcept;

    /// @brief Where a float avoider goes beside the floats: its border box's top left in its parent, and
    /// its border box width if that's auto and narrowed to fit.
    struct FloatAvoidance
    {
      LayoutUnit Top;
      LayoutUnit Left;
      Maybe<LayoutUnit> BorderBoxWidth;
    };

    /// @brief Whether @p box, a float avoider in a containing block @p width wide, narrows to the line
    /// beside the floats: its width is auto, or it (or a limit on it) fills what's available, or fits its
    /// content in that. A replaced box's auto width comes from its content, so it doesn't narrow, nor does
    /// a box in an orthogonal flow, whose width in this one is its height.
    KRYS_NODISCARD static bool NarrowsBesideFloats(const ElementBox &box, LayoutUnit width) noexcept;

    /// @brief The highest bottom below @p top in @p parent of a float's margin box.
    KRYS_NODISCARD Maybe<LayoutUnit> NextFloatBottom(const ElementBox &parent, LayoutUnit top,
                                                     const PlacedFloats &placedFloats) const noexcept;

    /// @brief Where a float avoider that starts before floats in later columns goes, and what it leaves
    /// those there.
    struct PlaceBeforeFloats
    {
      LayoutUnit Left;
      Maybe<LayoutUnit> BorderBoxWidth;
      List<ColumnFlow::Skip> Skips;
    };

    /// @brief Where @p child, a float avoider in @p parent that's been laid out at @p borderBox, goes in
    /// @p columnFlow if it fits at @p top beside the floats in the column that's in, but not beside those
    /// in the columns after it that it goes on in, or nothing otherwise. @p columnFlowTop is where @p
    /// parent is in the flow.
    /// @see https://drafts.csswg.org/css-break-3/#varying-size-boxes
    KRYS_NODISCARD Maybe<PlaceBeforeFloats>
      PlaceBeforeFloatsInLaterColumns(const ColumnFlow &columnFlow, const ElementBox &parent,
                                      const ElementBox &child, LayoutUnit width, LayoutUnit contentLeft,
                                      LayoutUnit columnFlowTop, const LayoutRect &borderBox, LayoutUnit top,
                                      const PlacedFloats &placedFloats) const noexcept;

    /// @brief A float avoider laid out beside the floats, with its border box's top left in its parent.
    struct LaidOutFloatAvoider
    {
      LaidOutBlockBox LaidOut;
      LayoutPoint TopLeft;
    };

    /// @brief Lays out @p child, a float avoider in @p parent that narrows beside the floats, in the first
    /// place from @p top down that it fits: as wide as the line there, or if it's higher than the floats
    /// leave that, as the narrower line it reaches down to; or else from the next float's bottom. It has
    /// been laid out at @p top already, as @p laidOut, in a line @p laidOutWidth wide (null for a whole
    /// one). In a column flow, @p layOut may put it further down than it's told.
    /// @see https://www.w3.org/TR/CSS2/visuren.html#bfc-next-to-float
    template <typename TLayOut>
    KRYS_NODISCARD LaidOutFloatAvoider LayoutBesideFloats(const ElementBox &parent, const ElementBox &child,
                                                          LayoutUnit width, LayoutUnit contentLeft,
                                                          LayoutUnit top, LaidOutBlockBox laidOut,
                                                          Maybe<LayoutUnit> laidOutWidth,
                                                          const PlacedFloats &placedFloats,
                                                          TLayOut layOut) noexcept;

    /// @brief How far left and right a line from @p top to @p bottom in @p parent's content box, which goes
    /// from @p contentLeft to @p contentRight, reaches between the floats beside it.
    KRYS_NODISCARD Pair<LayoutUnit, LayoutUnit>
      LineBesideFloats(const ElementBox &parent, LayoutUnit contentLeft, LayoutUnit contentRight,
                       LayoutUnit top, LayoutUnit bottom, const PlacedFloats &placedFloats,
                       FloatingContext::FloatEdges floatEdges) const noexcept;

    /// @brief Finds where @p child, a float avoider in @p parent's content box (@p contentLeft, @p width
    /// wide), goes from @p top so that a border box @p height high doesn't overlap the floats: the first
    /// position, from @p top down to each float's bottom in turn, where the line beside the floats is wide
    /// enough for @p borderBoxWidth, or for an auto width (null) at all. An auto width narrows to the line,
    /// less the margins the floats don't already take up.
    KRYS_NODISCARD FloatAvoidance AvoidFloats(const ElementBox &parent, const ElementBox &child,
                                              Maybe<LayoutUnit> borderBoxWidth, LayoutUnit width,
                                              LayoutUnit contentLeft, LayoutUnit top, LayoutUnit height,
                                              const PlacedFloats &placedFloats) const noexcept;

    /// @brief Where the content of an empty line would start in place of @p child, an inline-level box
    /// among the blocks in @p parent that's absolutely positioned: a rectangle of no width in @p line,
    /// which spans the content box, beside the floats there, indented on the first line, and aligned as
    /// text is.
    /// @see https://drafts.csswg.org/css-position-3/#staticpos-rect
    KRYS_NODISCARD LayoutRect EmptyLineContentRect(const ElementBox &parent, const ElementBox &child,
                                                   const LayoutRect &line,
                                                   const PlacedFloats &placedFloats) const noexcept;

    /// @brief Gives @p box, if it's a float, the shape its `shape-outside` has content flow around, now
    /// that it's laid out as @p laidOut in a containing block @p containingBlockWidth wide.
    static void SetFloatShape(const ElementBox &box, const LaidOutBlockBox &laidOut,
                              LayoutUnit containingBlockWidth) noexcept;

    /// @brief Places a float child of @p parent, whose content box starts at @p contentLeft and is @p width
    /// wide, from its static position @p staticTop, and adds its fragment to @p fragment.
    /// @see https://www.w3.org/TR/CSS2/visuren.html#float-position
    void PlaceFloat(const ElementBox &floatBox, const ElementBox &parent, LayoutUnit width,
                    Maybe<LayoutUnit> containingBlockHeight, LayoutUnit contentLeft, LayoutUnit staticTop,
                    PlacedFloats &placedFloats, BoxFragment &fragment) noexcept;

    /// @brief Lays out @p floatBox, a float in @p container's content, in the column flow of @p columns,
    /// as @p laidOut: from where its geometry has it, or where @p floatingContext has it go within
    /// @p constraints once the flow has moved it to another column. The percentages in it are of
    /// @p containingBlockWidth and @p containingBlockHeight. Its geometry is left with what it takes of its
    /// first column, for what goes beside it, and @p placedFloats, the floats before it, are given what it
    /// takes of the others. Returns how far it reaches in the flow.
    KRYS_NODISCARD ColumnFlow::FloatExtent
      PlaceFloatInColumns(BlockLayoutColumns &columns, const ElementBox &floatBox,
                          const ElementBox &container, LayoutUnit containingBlockWidth,
                          Maybe<LayoutUnit> containingBlockHeight, const FloatingContext &floatingContext,
                          const HorizontalConstraints &constraints, PlacedFloats &placedFloats,
                          LaidOutBlockBox &laidOut) noexcept;

    /// @brief Lays out @p box, a float or an atomic inline-level box the inline formatting context met, for
    /// it to place, giving an inline-block's baseline to the line it's on. Its border box is
    /// @p borderBoxWidth wide if that's given (a ruby annotation stretched over its base).
    void LayoutBoxInInlineContent(const ElementBox &box, Maybe<LayoutUnit> borderBoxWidth = null) noexcept;

    /// @brief Gives the inline formatting context the margins, borders and padding of the inline boxes in
    /// @p container, and of the floats among them, and the geometry of its list marker. An outside marker
    /// is placed from its list item's edge once @p container is being laid out, in place.
    void SetInlineBoxGeometries(const ElementBox &container, LayoutUnit containingBlockWidth,
                                bool isInPlace = false) noexcept;

    /// @brief Gives the inline formatting context a list marker's geometry, as the render tree's markers
    /// size themselves: a bullet is a square a third of the ascent across with a margin, and text is as
    /// wide as it measures; both are as high as the font. An outside marker's margins pull it out of the
    /// line to its start, by its width and a gap, from the list item's content edge when @p fromListItem.
    /// @see https://drafts.csswg.org/css-lists-3/#list-style-position-property
    void SetListMarkerGeometry(const ElementBox &marker, bool fromListItem) noexcept;

    /// @brief How far @p line's content reaches for scrolling, as the render tree has it: its content, and
    /// past its end by the end padding of a container that clips its overflow (or an editing host's caret).
    KRYS_NODISCARD LayoutRect LineScrollableOverflow(const ElementBox &container,
                                                     const auto &line) const noexcept;

    /// @brief Lays out @p container's inline content in lines @p width wide (and @p height high, if that's
    /// definite) from @p contentTopLeft, with the inline formatting context, around the floats in
    /// @p placedFloats, adding its lines, the floats in it and its absolutely positioned boxes' static
    /// positions to @p fragment.
    /// @brief What a block container's content changes of the `text-box-trim` it's under, to be undone
    /// after.
    struct BlockLayoutTextBoxTrimScope
    {
      Maybe<BlockLayoutTextBoxTrim> Previous;
      bool Restores {false};
    };

    /// @brief Whether @p box, a block container, is an in-flow block among others, so that its formatted
    /// lines are those of the boxes around it, whether or not it establishes a formatting context.
    /// @see https://drafts.csswg.org/css-pseudo-4/#first-text-line
    KRYS_NODISCARD static bool IsLaidOutAsBlock(const Box &box) noexcept;

    /// @brief Whether @p box is an in-flow block whose lines aren't formatted lines of what it's in, so
    /// that there are none past it either: a flex container, a grid or a table.
    KRYS_NODISCARD static bool EndsFormattedLines(const Box &box) noexcept;

    /// @brief Whether what comes first in @p box, a multi-column container, spans its columns.
    KRYS_NODISCARD bool StartsWithSpanner(const ElementBox &box) const noexcept;

    /// @brief Whether a block container's first or last formatted line can be past @p fragment's, as the
    /// render tree has it: one that isn't laid out as a block, or an anonymous block with nothing on its
    /// first line.
    KRYS_NODISCARD static bool IsPassedForFormattedLines(const BoxFragment &fragment) noexcept;

    /// @brief Whether @p line holds a leaf box: text, an atomic inline-level box or a line break, rather
    /// than only inline boxes' ends.
    KRYS_NODISCARD static bool HasLeafItem(const LineFragment &line) noexcept;

    /// @brief Whether @p fragment, a block container's, has a line with content, or a block on one.
    KRYS_NODISCARD static bool HasContentfulLine(const BoxFragment &fragment) noexcept;

    /// @brief Whether a block container's formatted lines are looked for in @p fragment, a child of it: a
    /// block container in its block formatting context, but not a first letter, nor a block inside an
    /// inline box (which its lines hold).
    KRYS_NODISCARD bool HoldsFormattedLines(const BoxFragment &fragment) const noexcept;

    /// @brief The block container under @p fragment whose inline content holds its last formatted line, as
    /// the render tree finds it: a block on that line's, if the line holds one.
    KRYS_NODISCARD const BoxFragment *LastFormattedLineRoot(const BoxFragment &fragment) const noexcept;

    /// @brief Puts the content of @p box, a block container whose block-start border and padding are
    /// @p borderAndPaddingBefore, under its `text-box-trim`, as the render tree does: its own trims its
    /// first formatted line (or keeps the one it's in trimming it) and its last, that of its own inline
    /// content or the one found for it; with none, one that isn't laid out as a block trims nothing in it,
    /// and border or padding before its content stops its first line being trimmed.
    KRYS_NODISCARD BlockLayoutTextBoxTrimScope EnterTextBoxTrim(const ElementBox &box,
                                                                LayoutUnit borderAndPaddingBefore) noexcept;

    /// @brief Whether the last of @p box's content is @p spanner, which spans the columns it's in.
    KRYS_NODISCARD static bool EndsWithSpanner(const ElementBox &box, const Box &spanner) noexcept;

    /// @brief Whether @p box has a border or padding below its content, which keeps that from being trimmed
    /// with what's around the box.
    KRYS_NODISCARD bool HasSpaceBelowContent(const ElementBox &box) const noexcept;

    /// @brief The block container with the last inline content in @p box, itself or a block at its end.
    KRYS_NODISCARD const ElementBox *LastInlineRoot(const ElementBox &box) const noexcept;

    /// @brief How a multi-column container @p box has @p spanner trimmed, which is its first content if
    /// @p isFirst: with what's around that, or by its own `text-box-trim`.
    KRYS_NODISCARD Maybe<BlockLayoutTextBoxTrim>
      SpannerTextBoxTrim(const ElementBox &box, const ElementBox &spanner, bool isFirst) const noexcept;

    /// @brief Puts back the `text-box-trim` from before @p scope, once a block container's content, in
    /// @p fragment, is laid out: its first formatted line, if it had it, isn't to be trimmed again.
    void LeaveTextBoxTrim(const BlockLayoutTextBoxTrimScope &scope, const BoxFragment &fragment) noexcept;

    /// @brief What a block container's content changes of the `line-clamp` it's under, to be undone after.
    struct BlockLayoutLineClampScope
    {
      Maybe<BlockLayoutState::LineClamp> Previous;
      bool StartsLineClamp {false};
      bool SkipsLineCounting {false};
    };

    /// @brief Whether @p box, a block container, establishes an independent formatting context whose lines
    /// a `line-clamp` around it skips over, as the render tree has them: a float, a block scroll container,
    /// a box with layout or paint containment, a size query container, or a grid item that isn't a subgrid.
    /// (An absolutely positioned box is laid out once its containing block is, outside the clamp.)
    /// @see https://drafts.csswg.org/css-overflow-4/#line-clamp
    // FIXME: A block with `block-step-size` too, once block layout steps blocks.
    KRYS_NODISCARD bool SkipsLineClamp(const ElementBox &box) const noexcept;

    /// @brief Puts the content of @p box, a block container, under its `line-clamp`, as the render tree
    /// does: a new one if it has `max-lines`, else the one it's in, unless it's skipped over (and its lines
    /// don't count); its own `continue: discard` discards what's after it too.
    KRYS_NODISCARD BlockLayoutLineClampScope EnterLineClamp(const ElementBox &box) noexcept;

    /// @brief Takes the lines a block container laid out off the `line-clamp` it was under before
    /// @p scope: those of its inline content (@p lineCount) and of the blocks in it in the same block
    /// formatting context (which the render tree loses), none if it was skipped over, and only its own if
    /// it had a clamp of its own.
    void LeaveLineClamp(const BlockLayoutLineClampScope &scope, size_t lineCount) noexcept;

    /// @brief Whether all that's in @p container is text and inline boxes, none of them positioned.
    KRYS_NODISCARD static bool HasOnlyTextInFlow(const ElementBox &container) noexcept;

    /// @brief Moves @p content, whose lines are @p lines, to where @p columnLines puts each of them, from
    /// @p top on.
    static void PlaceLinesAgain(inline_display::Content &content, const List<LinesInColumns::Line> &lines,
                                BlockLayoutColumnLines &columnLines, LayoutUnit top) noexcept;

    KRYS_NODISCARD InlineContentLayout LayoutInlineContent(const ElementBox &container, LayoutUnit width,
                                                           Maybe<LayoutUnit> height,
                                                           LayoutPoint contentTopLeft,
                                                           PlacedFloats &placedFloats, BlockFlow &flow,
                                                           BoxFragment &fragment) noexcept;

    /// @brief Places the absolutely positioned boxes that the inline boxes in @p container's inline content
    /// contain, in @p fragment, which holds its lines.
    void PlaceOutOfFlowBoxesInInlineBoxes(const ElementBox &container, BoxFragment &fragment) noexcept;

    /// @brief The containing block @p inlineBox forms on @p fragment's lines, relative to its border box:
    /// from the start padding edge of its first fragment to the end padding edge of its last, across the
    /// padding boxes' extent over its lines; or nothing if it has no fragments.
    /// @see https://www.w3.org/TR/CSS2/visudet.html#containing-block-details
    KRYS_NODISCARD Maybe<LayoutRect> InlineBoxContainingBlockRect(const ElementBox &inlineBox,
                                                                  const BoxFragment &fragment) noexcept;

    /// @brief Lays out @p block, a block-level box inside an inline box, on a line of its own whose top
    /// left is @p lineTopLeft, as a block in the flow of the block container whose inline content it's in.
    /// @p inlineLayoutState keeps the margins between the blocks and the lines.
    /// @see https://www.w3.org/TR/CSS2/visuren.html#anonymous-block-level
    void LayoutBlockInInlineContent(const ElementBox &block, LayoutPoint lineTopLeft,
                                    InlineLayoutState &inlineLayoutState) noexcept;

    /// @brief Adds the fragments of the blocks inside @p container's inline boxes, which their lines laid
    /// out, to @p fragment, each moved by the relative positions of it and those boxes, @p relativeOffset.
    template <typename TOffset>
    void AddBlocksInInlineContent(const ElementBox &container, BoxFragment &fragment,
                                  TOffset &relativeOffset) noexcept;

    /// @brief Adds a fragment at the static position the inline formatting context gave each absolutely
    /// positioned box in @p container's inline content to @p fragment, for its containing block to place,
    /// moved by the relative positions of the inline boxes it's in, @p relativeOffset. One that would be
    /// block-level spans the lines to their end, @p contentRight, as it would in flow. Where the lines run
    /// from right to left, one that would be inline is as far from their right as its position says it is
    /// from their left, the sum of which is @p contentLeftAndRight.
    template <typename TOffset>
    void AddOutOfFlowPlaceholders(const ElementBox &container, BoxFragment &fragment, TOffset &relativeOffset,
                                  LayoutUnit contentRight, Maybe<LayoutUnit> contentLeftAndRight) noexcept;

    /// @brief Moves the absolutely positioned boxes under @p parent that @p cell contains, as it placed
    /// them before its row stretched it, back to their static positions, @p offset further down.
    void RestoreStaticPositionsInCell(const ElementBox &cell, BoxFragment &parent,
                                      LayoutUnit offset) const noexcept;

    /// @brief Places the absolutely positioned boxes whose containing block is @p containingBlock, whose
    /// fragment is @p fragment, in its padding box @p paddingBox (from its border box's top left),
    /// replacing the fragments at their static positions.
    void PlaceOutOfFlowBoxes(const ElementBox &containingBlock, BoxFragment &fragment,
                             const LayoutRect &paddingBox) noexcept;

    /// @brief Has @p box, an absolutely positioned one that @p layOut lays out with its border box's top
    /// where it's given, break in the column flow that its containing block is in, if it's in one, with its
    /// top at @p top in that. Returns null if it doesn't break. It never moves down for its content's sake,
    /// as in Chrome.
    /// @see https://drafts.csswg.org/css-break-3/#parallel-flows
    template <typename TLayOut>
    KRYS_NODISCARD Maybe<BoxFragment> LayoutOutOfFlowBoxInColumns(const ElementBox &box, LayoutUnit width,
                                                                  LayoutUnit top,
                                                                  const TLayOut &layOut) noexcept;

    /// @brief Places the absolutely positioned boxes that @p containingBlock contains under @p parent,
    /// which is down @p path from its fragment @p root, which the anchors they're positioned by are in,
    /// and has been moved down by @p relativeOffset by relative positioning.
    void PlaceOutOfFlowBoxesUnder(const ElementBox &containingBlock, const BoxFragment &root,
                                  BoxFragment &parent, const LayoutRect &paddingBox,
                                  const List<const BoxFragment *> &path,
                                  LayoutUnit relativeOffset = {}) noexcept;

    /// @brief The used `justify-self` (along @p inlineAxis) or `align-self` of an absolutely positioned
    /// child
    /// of @p container, its containing block: `normal` as `start`, as the render tree has it.
    KRYS_NODISCARD static css::used::SelfAlignment
      GridOutOfFlowAlignment(const ElementBox &container, const ElementBox &child, bool inlineAxis) noexcept;

    /// @brief The grid area of an absolutely positioned child of a grid container, from the container's
    /// border
    /// box's top left: its lines' positions in its content box, or the edges of its padding box @p
    /// paddingBox where they're auto, columns from the right in a right-to-left grid.
    KRYS_NODISCARD static LayoutRect GridOutOfFlowAreaRect(const GridOutOfFlowArea &area,
                                                           const LayoutRect &paddingBox) noexcept;

    /// @brief Where a margin box @p size long starts along an axis on which its static position rectangle
    /// runs from @p start to @p end and its containing block from @p outerStart to @p outerEnd, aligned by
    /// @p alignment, or by its start if that's `normal` or `stretch`. What's safely aligned and has no room
    /// in the part of the containing block that its alignment leaves it starts where that does.
    /// @see https://drafts.csswg.org/css-position-3/#resolving-insets
    KRYS_NODISCARD static LayoutUnit AlignedStaticPosition(css::used::SelfAlignment alignment,
                                                           LayoutUnit size, LayoutUnit start, LayoutUnit end,
                                                           LayoutUnit outerStart,
                                                           LayoutUnit outerEnd) noexcept;

    /// @brief The static position of an absolutely positioned child of @p container, whose fragment is
    /// @p containerFragment, with a margin box of @p marginBoxSize, in its border box: where it would go if
    /// it were the container's only item, placed along the main axis by `justify-content` and across it by
    /// its `align-self`, as the render tree places it.
    /// @see https://drafts.csswg.org/css-flexbox-1/#abspos-items
    KRYS_NODISCARD static LayoutPoint FlexStaticPosition(const ElementBox &container,
                                                         const BoxFragment &containerFragment,
                                                         const css::ComputedStyle &childStyle,
                                                         LayoutSize marginBoxSize,
                                                         const LayoutRect &containingBlock) noexcept;

    /// @brief The same for a child of a grid container that isn't its containing block, whose padding box
    /// is
    /// @p containingBlock: where it would go if it were the only item in a grid area that's the container's
    /// content box, by its `justify-self` and `align-self`.
    /// @see https://drafts.csswg.org/css-grid-2/#static-position
    KRYS_NODISCARD static LayoutPoint GridStaticPosition(const ElementBox &container,
                                                         const BoxFragment &containerFragment,
                                                         const ElementBox &child, LayoutSize marginBoxSize,
                                                         const LayoutRect &containingBlock) noexcept;

    /// @brief How an absolutely positioned box goes in the area it's positioned in, besides by its insets.
    /// @see https://drafts.csswg.org/css-position-3/#abspos-layout
    struct OutOfFlowAlignment
    {
      /// @brief Whether its default anchor box places it along an axis, so that its auto insets and margins
      /// are 0 there.
      bool IsAnchoredAcross {false};
      bool IsAnchoredDown {false};

      /// @brief Whether an auto width or height is its content's, rather than filling what's between its
      /// insets. These are all physical axes.
      bool FitsWidth {false};
      bool FitsHeight {false};

      /// @brief Where a border box goes, from the area's top left, both in the writing mode of its parent.
      Func<LayoutRect(const LayoutRect &)> Align;
    };

    /// @brief @p rect, in the coordinates of what's in @p fragment, which are in its box's writing mode, in
    /// those of its parent's fragment.
    KRYS_NODISCARD static LayoutRect RectInParent(const BoxFragment &fragment,
                                                  const LayoutRect &rect) noexcept;

    /// @brief The other way round.
    KRYS_NODISCARD static LayoutRect RectFromParent(const BoxFragment &fragment, LayoutRect rect) noexcept;

    /// @brief The bounding rect of the border boxes of @p element in @p fragment, whose top left is at
    /// @p offset, if there are any.
    KRYS_NODISCARD Maybe<LayoutRect> BoundsOfElementIn(const BoxFragment &fragment, LayoutPoint offset,
                                                       const web::Element &element) const noexcept;

    /// @brief Where the track of a `position-area` puts a box along one axis of @p range, its containing
    /// block, with its anchor at @p anchor.
    /// @see https://drafts.csswg.org/css-anchor-position-1/#resolving-spans
    KRYS_NODISCARD static LayoutRange PositionAreaRange(LayoutRange range, LayoutRange anchor,
                                                        css::computed::PositionAreaTrack track) noexcept;

    /// @brief How @p box, absolutely positioned in @p containingBlock, whose fragment is @p fragment, is
    /// aligned in @p area, that being its containing block's padding box @p paddingBox or its grid area,
    /// which its `position-area` changes. All of them are in the containing block's writing mode. Null if
    /// only its insets place it.
    /// @see https://drafts.csswg.org/css-anchor-position-1/#positioning
    KRYS_NODISCARD Maybe<OutOfFlowAlignment> OutOfFlowAlignmentOf(const ElementBox &containingBlock,
                                                                  const BoxFragment &fragment,
                                                                  const ElementBox &box,
                                                                  const LayoutRect &paddingBox,
                                                                  LayoutRect &area) const noexcept;

    /// @brief Lays out an absolutely positioned box in a containing block of @p containingBlockSize, from
    /// its insets, or else its static position @p staticPosition there, or where its parent is right to
    /// left, the static position's line-right end @p staticRight. Its fragment comes back at its border
    /// box's position from the containing block's top left.
    /// @see https://www.w3.org/TR/CSS2/visudet.html#abs-non-replaced-width
    /// @see https://www.w3.org/TR/CSS2/visudet.html#abs-non-replaced-height
    KRYS_NODISCARD BoxFragment LayoutOutOfFlowBox(const ElementBox &box, LayoutSize containingBlockSize,
                                                  LayoutPoint staticPosition,
                                                  Maybe<LayoutUnit> staticRight = {},
                                                  bool stretchesHorizontally = false,
                                                  bool stretchesVertically = false,
                                                  const OutOfFlowAlignment *alignment = nullptr) noexcept;

    /// @brief `LayoutOutOfFlowBox` in @p box's own writing mode, which its containing block's size
    /// @p containingBlockSize and its static position @p staticPosition are in. @p staticRight and
    /// @p staticBottom are where the right and bottom of its margin box go instead, if its static position
    /// is there. @p alignment, if there is one, places it here if it @p isAlignedHere.
    KRYS_NODISCARD BoxFragment LayoutOutOfFlowBoxInOwnWritingMode(
      const ElementBox &box, LayoutSize containingBlockSize, LayoutPoint staticPosition,
      Maybe<LayoutUnit> staticRight, Maybe<LayoutUnit> staticBottom, bool stretchesHorizontally,
      bool stretchesVertically, const OutOfFlowAlignment *alignment, bool isAlignedHere = false) noexcept;

    /// @brief The top left of @p box's border box in the block formatting context @p placedFloats belongs
    /// to.
    KRYS_NODISCARD LayoutPoint
      OffsetInBlockFormattingContext(const ElementBox &box, const PlacedFloats &placedFloats) const noexcept;

    /// @brief Gives the atomic inline-level boxes and floats in @p container's inline content one of their
    /// intrinsic widths, @p width, for the inline formatting context to measure the content with.
    void SetAtomicInlineBoxIntrinsicWidths(const ElementBox &container,
                                           LayoutUnit IntrinsicWidths::*width) noexcept;

    /// @brief The content width the intrinsic sizing keyword @p size gives @p box, with @p available of
    /// its containing block's width left for its content: `min-content` and `max-content` its content's,
    /// `fit-content` its maximum within what's available but at least its minimum, and `stretch` what's
    /// available; nothing for any other value.
    /// @see https://drafts.csswg.org/css-sizing-3/#sizing-values
    template <typename TSize>
    KRYS_NODISCARD Maybe<LayoutUnit> IntrinsicKeywordWidth(const ElementBox &box, const TSize &size,
                                                           LayoutUnit available,
                                                           const KnownHeights &heights = {}) noexcept;

    /// @brief @p widths, the intrinsic widths of @p box's content, within what @p minimum and @p maximum,
    /// its minimum and maximum widths, allow: @p contentWidthFromStyle gives what one is with percentages
    /// of a basis, if it's known, and keywords are its content's. With nothing to resolve against,
    /// percentages in its minimum width are of zero, and a maximum width with them, and `stretch`, don't
    /// limit them.
    /// @see https://drafts.csswg.org/css-sizing-3/#intrinsic-contribution
    /// @see https://drafts.csswg.org/css-sizing-3/#cyclic-percentage-contribution
    KRYS_NODISCARD IntrinsicWidths LimitIntrinsicWidths(const ElementBox &box, const IntrinsicWidths &widths,
                                                        const css::computed::MinimumSize &minimum,
                                                        const css::computed::MaximumSize &maximum,
                                                        const auto &contentWidthFromStyle,
                                                        const KnownHeights &heights = {}) noexcept;

    /// @brief What @p measure gives of @p box, measured along its own axes, in an orthogonal flow too.
    KRYS_NODISCARD auto InOwnAxes(const ElementBox &box, const auto &measure) noexcept;

    /// @brief Whether @p box has size containment, and whether it has inline-size containment.
    /// @see https://drafts.csswg.org/css-contain-2/#size-containment
    KRYS_NODISCARD std::pair<bool, bool> SizeContainment(const ElementBox &box) const noexcept;

    /// @brief The size @p box's size containment gives its content along its inline axis (@p inlineAxis)
    /// or block axis: its `contain-intrinsic-size`, or its last remembered size where that's `auto` and its
    /// content is skipped, as the render tree's explicit intrinsic inner size is.
    /// @see https://drafts.csswg.org/css-sizing-4/#intrinsic-size-override
    KRYS_NODISCARD Maybe<LayoutUnit> ExplicitIntrinsicInnerSize(const ElementBox &box,
                                                                bool inlineAxis) const noexcept;

    /// @brief The content widths of @p box, @p control's, with `field-sizing: fixed`: its attributes', and
    /// as little as nothing with a percentage width, or what a calculation gives.
    KRYS_NODISCARD IntrinsicWidths TextControlIntrinsicWidths(
      const ElementBox &box, const HTMLTextFormControlElement &control) const noexcept;

    /// @brief The minimum content width of a control @p maximum wide by itself: as little as nothing with a
    /// percentage width in @p style, or what a calculation gives.
    /// @see https://drafts.csswg.org/css-sizing-3/#min-content-zero
    KRYS_NODISCARD static LayoutUnit MinimumFromControlWidth(const css::ComputedStyle &style,
                                                             LayoutUnit maximum) noexcept;

    /// @brief @p box's minimum and maximum content widths, along its flow's inline axis: for a block
    /// container with columns, those its columns need, as the render tree takes them (one column, if their
    /// count is auto, rather than as many as layout would make).
    /// @see https://drafts.csswg.org/css-multicol-1/#cc
    KRYS_NODISCARD IntrinsicWidths ContentIntrinsicWidths(const ElementBox &box,
                                                          const KnownHeights &heights = {}) noexcept;

    /// @brief The same, worked out whether or not they're kept.
    KRYS_NODISCARD IntrinsicWidths MeasureContentIntrinsicWidths(const ElementBox &box,
                                                                 const KnownHeights &heights) noexcept;

    /// @brief The same, for its content but a fieldset's rendered legend.
    KRYS_NODISCARD IntrinsicWidths InFlowContentIntrinsicWidths(const ElementBox &box,
                                                                const KnownHeights &heights) noexcept;

    /// @brief @p box's minimum and maximum content widths, along its flow's inline axis, laid out in one
    /// column.
    KRYS_NODISCARD IntrinsicWidths FlowContentIntrinsicWidths(const ElementBox &box,
                                                              const KnownHeights &heights) noexcept;

    /// @brief The same, for a block container's inline content or blocks.
    KRYS_NODISCARD IntrinsicWidths BlockContentIntrinsicWidths(const ElementBox &box) noexcept;

    /// @brief @p box's minimum and maximum content widths as the keywords for its content's size take them:
    /// its content's; or with a ratio, what its height gives it through that, if it's definite, or else its
    /// content's within what the limits on its height give it.
    /// @see https://drafts.csswg.org/css-sizing-4/#aspect-ratio-size-transfers
    KRYS_NODISCARD IntrinsicWidths PreferredContentWidths(const ElementBox &box,
                                                          const KnownHeights &heights = {}) noexcept;

    /// @brief The content height of @p box, with the edges @p edges, before what limits it applies: the one
    /// in @p heights, or its style's if that's definite.
    KRYS_NODISCARD Maybe<LayoutUnit> HeightBeforeContent(const ElementBox &box,
                                                         Maybe<LayoutUnit> containingBlockHeight,
                                                         const BlockLayoutBoxEdges &edges,
                                                         const KnownHeights &heights) const noexcept;

    /// @brief @p box's minimum and maximum widths, with its borders and padding: its specified width if it
    /// isn't a percentage, or else its content's.
    KRYS_NODISCARD IntrinsicWidths BorderBoxIntrinsicWidths(const ElementBox &box,
                                                            const KnownHeights &heights = {}) noexcept;
  };
}
