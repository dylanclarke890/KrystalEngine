#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/SharedList.hpp"
#include "Krystal.Core/Memory/CheckedPtr.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Text/TextDirection.hpp"
#include "Krystal.Web/BoxLayout/Fragments/GridFragment.hpp"
#include "Krystal.Web/BoxLayout/Fragments/MathFragment.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGFragment.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderStyle.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutGeometryForward.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"

namespace krys::web
{
  class StyleImage;
  struct TextRun;
}

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::layout
{
  class Box;
  class BoxTree;

  /// @brief Text that's shaped as one across the inline boxes it's in, as the letters of a cursive script
  /// join up.
  /// @see https://drafts.csswg.org/css-text-3/#boundary-shaping
  struct ShapedText
  {
    /// @brief All of it.
    utf8_string Text;

    /// @brief Where the fragment's own starts in it.
    uint32 Start {0};

    /// @brief Where it starts along the line, from the fragment's line-left.
    float Left {0.f};
  };

  /// @brief A piece of inline-level content on one line: a fragment of an inline box or line break, or a run
  /// of text.
  struct InlineFragment
  {
    /// @brief The inline box, line break or text box this is a fragment of.
    CheckedPtr<const Box> GeneratingBox;

    /// @brief Its rectangle, relative to the border box of the block container holding the line.
    LayoutRect Rect;

    /// @brief For text, how far its glyphs, strokes, shadows and decorations reach, at least @p Rect.
    LayoutRect InkOverflow;

    /// @brief How far `position: sticky` has moved it in its block container, which @p Rect includes.
    LayoutSize StickyOffset;

    /// @brief For text, the exact left and top of @p Rect, which the text is painted from: @p Rect is in
    /// layout units.
    float TextLeft {0.f};

    float TextTop {0.f};

    /// @brief Where it starts and ends along its line, from its block container's border box's physical left
    /// (or in vertical writing modes its top), before layout units round them.
    float LineLeft {0.f};

    float LineRight {0.f};

    /// @brief For text, the range of the text box's content it shows: none, where it is, for a preserved line
    /// feed.
    size_t TextStart {0};

    size_t TextEnd {0};

    /// @brief For text that starts with a word separator, the `word-spacing` to the left of it on its line,
    /// which is part of the separator but not of this.
    float LeadingWordSpacing {0.f};

    /// @brief For text, how far it starts from the start of the line's content, which tab stops are measured
    /// from.
    float TextLogicalLeft {0};

    /// @brief For text that `text-overflow` cut short, how much of RenderedText() shows: from its logical
    /// start, or its end if it runs the other way from its line.
    Maybe<size_t> VisibleTextLength;

    bool VisibleTextIsAtEnd {false};

    /// @brief Whether `text-overflow` truncated it away entirely, so it isn't painted.
    bool IsFullyTruncated {false};

    /// @brief For text, the space justification adds to it, and where.
    float Expansion {0};

    web::ExpansionBehavior ExpansionBehavior {web::ExpansionBehavior::DefaultBehavior()};

    text::TextDirection Direction {text::TextDirection::LTR};

    /// @brief How deeply it's nested in runs of either direction.
    /// @see https://www.unicode.org/reports/tr9/#BD2
    uint8 BidiLevel {0};

    /// @brief For text that's shaped with what's in other fragments, all of that.
    Maybe<ShapedText> Shaped;

    /// @brief For an inline box, whether this is its first or last fragment, which have its start and end
    /// borders, padding and margins.
    bool IsFirstForBox {true};

    bool IsLastForBox {true};

    /// @brief For an inline box, how much of it, along its lines, is on those of its block container's
    /// fragments in earlier and later columns.
    LayoutUnit LengthInColumnsBefore;
    LayoutUnit LengthInColumnsAfter;

    /// @brief Whether it's on its block container's first formatted line, where it takes its box's first-line
    /// style (`::first-line`).
    bool IsOnFirstLine {false};

    /// @brief For text, what it shows once white space is processed, which is good for as long as this and
    /// its box are.
    KRYS_NODISCARD utf8_stringview RenderedText() const noexcept KRYS_LIFETIME_BOUND;

    /// @brief Has it show @p length bytes of its text box's content from @p start.
    void ShowContent(uint32 start, uint32 length) noexcept
    {
      _ownText.clear();
      _contentStart = start;
      _contentLength = length;
    }

    /// @brief Has it show @p text, which isn't its text box's content.
    void ShowText(utf8_stringview text) noexcept;

    /// @brief Notes that what it shows of its text box's content starts @p offset bytes further on there.
    void MoveInText(ptrdiff_t offset) noexcept
    {
      TextStart += offset;
      TextEnd += offset;
      _contentStart += static_cast<uint32>(offset);
    }

    /// @brief The style it's painted with: its box's first-line style on the first formatted line, or else
    /// its own.
    KRYS_NODISCARD const css::ComputedStyle &Style() const noexcept;

    /// @brief For text, the run it's drawn as: what it shows, or for text combined upright, its text box's
    /// content.
    KRYS_NODISCARD TextRun Run() const noexcept;

    /// @brief For text, the run it's shaped in: `Run`, or all of @p Shaped.
    KRYS_NODISCARD TextRun ShapedRun() const noexcept;

  private:
    /// @brief What it shows if that isn't in its text box's content.
    SharedList<char8> _ownText {};
    uint32 _contentStart {0};
    uint32 _contentLength {0};
  };

  /// @brief What an image that hasn't loaded, or failed to, shows in place of it.
  struct MissingImageContent
  {
    /// @brief Its alternative text, from its `alt` attribute or else its `content`'s.
    utf8_string AltText;

    /// @brief Whether it failed to load, and shows the broken image icon unless it has alternative text.
    bool ShowsBrokenImage {false};

    /// @brief The ratio of its width to its height, if not its size's.
    Maybe<float> Ratio;

    friend bool operator==(const MissingImageContent &, const MissingImageContent &) noexcept = default;
  };

  /// @brief A line box: the inline-level content laid out on one line of a block container.
  /// @see https://drafts.csswg.org/css-inline-3/#line-box
  struct LineFragment
  {
    /// @brief The line box, relative to the block container's border box.
    LayoutRect LineBoxRect;

    /// @brief Where the content on it, the inline boxes' content areas, starts and ends along the block axis:
    /// its top and bottom, or in vertical writing modes its left and right.
    LayoutUnit ContentTop;
    LayoutUnit ContentBottom;

    /// @brief Its root inline box, which holds its content.
    LayoutRect RootInlineBoxRect;

    /// @brief The block inside an inline box that it's a line of its own for, if it is.
    CheckedPtr<const Box> HeldBlock;

    /// @brief Whether it's its block container's first line, whose root inline box takes its `::first-line`
    /// style.
    bool IsFirst {false};

    /// @brief Whether it's the first of its block container's lines in a column after the first with any.
    bool IsFirstAfterColumnBreak {false};

    /// @brief In a multi-column container, where the row of columns this is in starts in it.
    Maybe<LayoutUnit> ColumnRowTop {};

    /// @brief How far its content reaches for scrolling, relative to the block container's border box.
    LayoutRect ScrollableOverflow;

    /// @brief Where the next line starts along the block axis, before layout units round it.
    float LogicalBottom {0.f};

    /// @brief Its baseline, relative to the block container's border box, if it has content and holds no
    /// block.
    Maybe<LayoutUnit> Baseline {};

    /// @brief Where its ellipsis goes, if `text-overflow` truncated it, and the ellipsis's text.
    Maybe<LayoutRect> EllipsisRect;

    utf8_string EllipsisText;

    List<InlineFragment> Items;

    /// @brief A rectangle around all that's painted of it, relative to its block container's border box, or
    /// null if it's not known: then it's always painted.
    Maybe<LayoutRect> PaintedBounds;

    /// @brief Whether anything on it is a layer, or in one, if PaintedBounds is known.
    bool HoldsLayers {false};

    /// @brief Moves it and what's on it by @p offset, in the logical coordinates that lines are laid out in:
    /// along the line, and across it.
    void MoveBy(LayoutSize offset) noexcept;
  };

  /// @brief A border a table in the collapsing border model paints over its cells: one side of a cell's.
  /// @see https://www.w3.org/TR/CSS2/tables.html#collapsing-borders
  struct CollapsedBorderLine
  {
    /// @brief The line's rectangle, relative to the table's border box.
    LayoutRect Rect;

    Colour Colour;

    css::computed::BorderStyle Style {css::computed::BorderStyle::None};

    /// @brief The cell's side it is.
    BoxSide Side {BoxSide::Top};
  };

  /// @brief A table's column or column group, whose background is painted in the cells starting in it.
  struct TableColumnFragment
  {
    CheckedPtr<const Box> GeneratingBox;

    /// @brief Where its background's images are positioned, relative to the table's border box: its columns,
    /// from the first row's top to the last one's bottom.
    LayoutRect Rect;

    /// @brief The index of a column's column group among the table's columns, if it's in one.
    Maybe<size_t> Group;
  };

  /// @brief A row of a multi-column container's columns, all as high, before, between or after its spanners.
  /// @see https://drafts.csswg.org/css-multicol-1/#the-multi-column-model
  struct ColumnSetFragment
  {
    /// @brief Where its columns start, from the container's border box's top.
    LayoutUnit Top;

    LayoutUnit ColumnHeight;

    /// @brief How many columns its part of the container's content takes.
    uint32 ColumnCount {1};

    /// @brief How many of them have rules between them: not those past the last that shows something.
    uint32 RuledColumnCount {1};

    /// @brief Whether nothing comes after it, so that its rules reach down to the container's content box's
    /// bottom.
    bool IsLast {false};

    /// @brief How far below its columns its rules reach, for columns that only absolutely positioned boxes go
    /// on in, which are as high as there's room for.
    LayoutUnit RuleOverflow {};
  };

  /// @brief A box that columns break, as if they didn't: what its fragments make end to end.
  /// @see https://drafts.csswg.org/css-break-3/#joining-boxes
  struct UnbrokenBox
  {
    LayoutRect BorderBox;
    LayoutRect ContentBox;
  };

  /// @brief Where an absolutely positioned box is in the area it's positioned in: its containing block's
  /// padding box, or the grid area or `position-area` in that.
  struct OutOfFlowPlacement
  {
    LayoutSize AreaSize;

    /// @brief How far each side of its border box is in from the area's.
    RectEdges<LayoutUnit> Distances;
  };

  /// @brief What only some kinds of boxes need of their fragments, kept apart from the rest so that others
  /// are small.
  struct RareBoxFragmentData
  {
    /// @brief If its box has more than one fragment, that box as if it weren't broken, relative to this one's
    /// border box: its borders and backgrounds are drawn there, and sliced.
    Maybe<UnbrokenBox> Unbroken;

    /// @brief For a multi-column container, its columns' width and the gap between them, and its column
    /// sets. It holds the fragments that each of its columns has of the boxes in it, one column after
    /// another, where they are in it.
    LayoutUnit ColumnWidth;

    LayoutUnit ColumnGap;

    List<ColumnSetFragment> ColumnSets;

    /// @brief In a multi-column container, where the row of columns this is in starts in it, or where it does
    /// itself if it spans them: columns around the container have the whole row in one of them.
    Maybe<LayoutUnit> ColumnRowTop {};

    /// @brief Whether it's a spanner, which a multi-column container's fragment holds between its columns'
    /// fragments, whatever block or inline box it's in.
    bool IsColumnSpanner {false};

    /// @brief The text a list marker shows, with its suffix (a bullet is drawn in its place).
    utf8_string MarkerText;

    /// @brief What an image shows while it's missing, if it is.
    Maybe<MissingImageContent> MissingImage;

    /// @brief The image with no natural size, such as a gradient, a generated image or a list marker shows,
    /// drawn as large as its content box; its box's style keeps it alive.
    const StyleImage *GeneratedImage {nullptr};

    /// @brief A table's collapsed borders, in the order they're painted, after its cells' backgrounds.
    List<CollapsedBorderLine> CollapsedBorders;

    /// @brief Where its background and borders are painted, relative to its border box, if not there: a
    /// table's leave out its captions, and a fieldset's start in the middle of a legend taller than its
    /// border.
    Maybe<LayoutRect> DecorationRect;

    /// @brief For a fieldset with a rendered legend, the part of its border behind that, which isn't painted,
    /// relative to its border box.
    Maybe<LayoutRect> LegendGap;

    /// @brief For a fieldset, how much further in than its border its padding box starts, on each side, for
    /// its rendered legend: what's left of that past the border, at its block-start side.
    RectEdges<LayoutUnit> LegendSpace;

    /// @brief For a table or cell with collapsed borders, its halves of them, in place of its style's.
    Maybe<RectEdges<LayoutUnit>> CollapsedBorder;

    /// @brief For an absolutely positioned box, where it is in what it's positioned in.
    Maybe<OutOfFlowPlacement> OutOfFlow;

    /// @brief How far content alignment pushes what's in it past its start edges, which its scrollable
    /// overflow takes in: along a flex container's main axis and across its lines, along a grid's rows and
    /// down its columns, or down a block.
    LayoutSize AlignmentStartOverflow;

    /// @brief For a grid container whose scrollable overflow takes its tracks in, where the last column and
    /// row end, from its content box's top left.
    Maybe<LayoutSize> TrackExtents;

    /// @brief For a grid container, its tracks.
    RefPtr<const GridFragment> Grid;

    /// @brief What a MathML element's box draws besides its children, if anything.
    RefPtr<const MathFragment> Math;

    /// @brief For the initial containing block's, what the effects of boxes refer to in the document's SVG,
    /// or null if that's nothing.
    RefPtr<const SVGBoxEffects> BoxEffects;

    /// @brief For a table, its columns and column groups, each group before its columns.
    List<TableColumnFragment> TableColumns;

    /// @brief For a table cell, the index of the column it starts in among its table's, if there's one.
    Maybe<size_t> TableColumn;

    /// @brief For a table's row group or row, whose background is painted in its cells, where that's images
    /// are positioned, relative to its border box: less the border spacing at its ends.
    Maybe<LayoutRect> CellsBackgroundRect;
  };

  /// @brief A box fragment: what laying out a box produced, read-only once layout is done.
  /// @see https://drafts.csswg.org/css-break-4/#box-fragment
  struct BoxFragment
  {
    /// @brief The box this fragment is a fragment of.
    CheckedPtr<const Box> GeneratingBox;

    /// @brief The border box, relative to the parent fragment's border box.
    LayoutRect BorderBoxRect;

    /// @brief How far `position: sticky` has moved it in its parent fragment, which @p BorderBoxRect
    /// includes.
    LayoutSize StickyOffset;

    /// @brief Where columns break its box, whether it's the first or the last of the box's fragments, which
    /// have its block-start and block-end borders and padding. A fragment with neither and no height only
    /// holds what goes on past the box's end in another column.
    /// @see https://drafts.csswg.org/css-break-3/#box-splitting
    bool IsFirstForBox {true};

    bool IsLastForBox {true};

    /// @brief Whether its margins collapsed through it, and whether its bottom margin has its last
    /// children's in it.
    bool IsCollapsedThrough {false};
    bool EndsWithChildrensMargins {false};

    /// @brief The content box, relative to the border box.
    LayoutRect ContentBoxRect;

    /// @brief Its box's used margins, which its margin box takes in.
    RectEdges<LayoutUnit> Margin;

    /// @brief The fragments of block-level children, and of the floats, atomic inline-level boxes and
    /// absolutely positioned boxes in its inline content.
    SharedList<BoxFragment> Children;

    /// @brief The lines of a block container with inline content.
    SharedList<LineFragment> Lines;

    /// @brief For a block container, its scrollable overflow rectangle, relative to its border box: its
    /// padding box less its scrollbars, and as far past that as its content reaches (if it's a scroll
    /// container, only to the end and bottom). Empty for other boxes, which only their border boxes take in.
    /// @see https://drafts.csswg.org/css-overflow-3/#scrollable
    LayoutRect ScrollableOverflow;

    /// @brief For a scroll container, the room its scrollbars (or scrollbar gutters) take on each side,
    /// inside its borders.
    RectEdges<LayoutUnit> ScrollbarSpace;

    /// @brief For a scroll container, whether it has a vertical and a horizontal scrollbar.
    bool HasVerticalScrollbar {false};

    bool HasHorizontalScrollbar {false};

    /// @brief Whether absolutely positioned boxes in it were placed in it, as their containing block.
    bool ContainsOutOfFlow {false};

    /// @brief For an outermost `<svg>`, its content.
    RefPtr<const SVGRootFragment> SVG;

    /// @brief Whether it paints its own background: not a table's row group or row, whose background is
    /// painted in its cells, nor an empty cell that `empty-cells` hides, which nothing's painted in.
    bool PaintsOwnBackground {true};

    /// @brief Whether its borders are painted with its background: not a table's or its cells' in the
    /// collapsing border model, whose table paints the borders that win, nor a row's or row group's.
    bool PaintsOwnBorders {true};

    /// @brief A rectangle around all that's painted of it and what's in it, but for the layers there,
    /// relative to its border box and wherever its scroll containers are scrolled, or null if it's not known:
    /// then it's always painted. RecordPaintedBounds() finds it, once everything's laid out.
    Maybe<LayoutRect> PaintedBounds;

    /// @brief The same around each of its children's next few in turn, if it has many, relative to its own
    /// border box, so that those that aren't painted can be passed over together.
    List<Maybe<LayoutRect>> ChildrenPaintedBounds;

    /// @brief How many children each of those takes in.
    constexpr static size_t ChildrenPerBounds = 32;

    /// @brief Whether it's known that nothing in it is a layer, moves along a path or is an `<svg>`, so that
    /// looking for those can leave it out. RecordPaintedBounds() finds that too.
    bool HoldsOnlyFlow {false};

    /// @brief Whether anything in it may be a layer or move along a path, which PaintedBounds leaves out.
    /// RecordPaintedBounds() finds that too.
    bool HoldsLayers {true};

    /// @brief Whether those two have been found, for it and for everything in it.
    bool HasPaintedBounds {false};

    /// @brief What only some kinds of boxes have, or what those that don't have it say.
    KRYS_NODISCARD const RareBoxFragmentData &RareData() const noexcept KRYS_LIFETIME_BOUND
    {
      return _rareData ? _rareData->Value : NoRareData();
    }

    /// @brief The same, to change, apart from any copies of this.
    KRYS_NODISCARD RareBoxFragmentData &EnsureRareData() noexcept KRYS_LIFETIME_BOUND;

    KRYS_NODISCARD bool HasRareData() const noexcept
    {
      return _rareData != nullptr;
    }

  private:
    struct SharedRareData final : RefCounted<SharedRareData>
    {
      RareBoxFragmentData Value;

      SharedRareData() noexcept;

      explicit SharedRareData(const RareBoxFragmentData &value) noexcept;

      ~SharedRareData() noexcept;
    };

    KRYS_NODISCARD static const RareBoxFragmentData &NoRareData() noexcept;

    /// @brief Copies share it until it's changed.
    RefPtr<SharedRareData> _rareData;
  };

  /// @brief A text dump of @p fragment and its descendants, one line each: `div#id at (x,y) size wxh` for a
  /// box, `line at ...` for a line box and `"text" at ...` for a run of text.
  KRYS_NODISCARD utf8_string DumpFragmentTree(const BoxFragment &fragment, const BoxTree &tree) noexcept;
}
