#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/CheckedPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Text/TextDirection.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderStyle.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutGeometryForward.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Layout/Fragments/MathFragment.hpp"
#include "Krystal.Web/Layout/Fragments/SVGFragment.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"

namespace krys::web
{
  class StyleImage;
}

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::layout
{
  class Box;
  class BoxTree;

  /// @brief A piece of inline-level content on one line: a fragment of an inline box or line break, or a run
  /// of text.
  struct InlineFragment
  {
    /// @brief The inline box, line break or text box this is a fragment of.
    CheckedPtr<const Box> GeneratingBox;

    /// @brief Its rectangle, relative to the border box of the block container holding the line.
    LayoutRect Rect;

    /// @brief For text, the exact left and top of @p Rect, which the text is painted from: @p Rect is in
    /// layout units.
    float TextLeft {0.f};

    float TextTop {0.f};

    /// @brief Where it starts and ends along its line, from its block container's border box's physical left
    /// (or in vertical writing modes its top), before layout units round them.
    float LineLeft {0.f};

    float LineRight {0.f};

    /// @brief For text, the range of the text box's content it shows.
    size_t TextStart {0};

    size_t TextEnd {0};

    /// @brief For text, what it shows once white space is processed.
    utf8_string RenderedText;

    /// @brief For text, how far it starts from the start of the line's content, which tab stops are measured
    /// from.
    float TextLogicalLeft {0};

    /// @brief For text that `text-overflow` cut short, how much of @p RenderedText shows: from its logical
    /// start, or its end if it runs the other way from its line.
    Maybe<size_t> VisibleTextLength;

    bool VisibleTextIsAtEnd {false};

    /// @brief Whether `text-overflow` truncated it away entirely, so it isn't painted.
    bool IsFullyTruncated {false};

    /// @brief For text, the space justification adds to it, and where.
    float Expansion {0};

    web::ExpansionBehavior ExpansionBehavior {web::ExpansionBehavior::DefaultBehavior()};

    text::TextDirection Direction {text::TextDirection::LTR};

    /// @brief For an inline box, whether this is its first or last fragment, which have its start and end
    /// borders, padding and margins.
    bool IsFirstForBox {true};

    bool IsLastForBox {true};

    /// @brief Whether it's on its block container's first formatted line, where it takes its box's first-line
    /// style (`::first-line`).
    bool IsOnFirstLine {false};

    /// @brief The style it's painted with: its box's first-line style on the first formatted line, or else
    /// its own.
    KRYS_NODISCARD const css::ComputedStyle &Style() const noexcept;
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

    /// @brief Whether it's a line of its own for a block inside an inline box.
    bool HoldsBlock {false};

    /// @brief Whether it's the first line after a column break in a multi-column container's flow.
    bool IsFirstAfterColumnBreak {false};

    /// @brief How far its content reaches for scrolling, relative to the block container's border box.
    LayoutRect ScrollableOverflow;

    /// @brief Where its ellipsis goes, if `text-overflow` truncated it, and the ellipsis's text.
    Maybe<LayoutRect> EllipsisRect;

    utf8_string EllipsisText;

    List<InlineFragment> Items;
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

  /// @brief A box whose background a table cell paints under its own.
  struct CellBackgroundBox
  {
    /// @brief The column group, column, row group or row.
    CheckedPtr<const Box> GeneratingBox;

    /// @brief Where its background images are positioned, relative to the cell's border box: a row's or row
    /// group's own rectangle less the border spacing at its ends, or the cell's for a column or column group.
    LayoutRect ImageRect;
  };

  /// @brief A box fragment: what laying out a box produced, read-only once layout is done.
  /// @see https://drafts.csswg.org/css-break-4/#box-fragment
  /// @brief A run of a multi-column container's columns, all as high, which show a part of its flow one
  /// column-height at a time.
  /// @see https://drafts.csswg.org/css-multicol-1/#the-multi-column-model
  struct ColumnSetFragment
  {
    /// @brief Where its columns start, from the container's border box's top.
    LayoutUnit Top;

    /// @brief The part of the container's flow it shows, from the flow's start.
    LayoutUnit FlowTop;

    LayoutUnit FlowBottom;

    LayoutUnit ColumnHeight;

    /// @brief How many columns it takes to show that part.
    uint32 ColumnCount {1};
  };

  struct BoxFragment
  {
    /// @brief The box this fragment is a fragment of.
    CheckedPtr<const Box> GeneratingBox;

    /// @brief The border box, relative to the parent fragment's border box.
    LayoutRect BorderBoxRect;

    /// @brief For a multi-column container, its columns' width and the gap between them, and its column
    /// sets. The fragments in its flow are laid out in one column as high as the flow, from its content box's
    /// top left, and painted a column-height at a time in its columns.
    LayoutUnit ColumnWidth;

    LayoutUnit ColumnGap;

    List<ColumnSetFragment> ColumnSets;

    /// @brief Whether it's a spanner, which a multi-column container's fragment holds with its flow's
    /// fragments, from its border box, and paints outside its columns.
    bool IsColumnSpanner {false};

    /// @brief The content box, relative to the border box.
    LayoutRect ContentBoxRect;

    /// @brief Its used margins, which its margin box takes in.
    RectEdges<LayoutUnit> Margin;

    /// @brief The fragments of block-level children, and of the floats, atomic inline-level boxes and
    /// absolutely positioned boxes in its inline content.
    List<BoxFragment> Children;

    /// @brief The lines of a block container with inline content.
    List<LineFragment> Lines;

    /// @brief The text a list marker shows, with its suffix (a bullet is drawn in its place).
    utf8_string MarkerText;

    /// @brief What an image shows while it's missing, if it is.
    Maybe<MissingImageContent> MissingImage;

    /// @brief The image with no natural size, such as a gradient, a generated image or a list marker shows,
    /// drawn as large as its content box; its box's style keeps it alive.
    const StyleImage *GeneratedImage {nullptr};

    /// @brief A table's collapsed borders, in the order they're painted, after its cells' backgrounds.
    List<CollapsedBorderLine> CollapsedBorders;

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

    /// @brief What a MathML element's box draws besides its children, if anything.
    RefPtr<const MathFragment> Math;

    /// @brief For an outermost `<svg>`, its content.
    RefPtr<const SVGRootFragment> SVG;

    /// @brief The boxes whose backgrounds a table cell paints under its own: its column group's, column's,
    /// row group's and row's.
    List<CellBackgroundBox> BackgroundBoxes;

    /// @brief Whether it paints its own background: not a table row's or row group's, which their cells
    /// paint.
    bool PaintsOwnBackground {true};

    /// @brief Whether its borders are painted with its background: not a table's or its cells' in the
    /// collapsing border model, whose table paints the borders that win, nor a row's or row group's.
    bool PaintsOwnBorders {true};
  };

  /// @brief A text dump of @p fragment and its descendants, one line each: `div#id at (x,y) size wxh` for a
  /// box, `line at ...` for a line box and `"text" at ...` for a run of text.
  KRYS_NODISCARD utf8_string DumpFragmentTree(const BoxFragment &fragment, const BoxTree &tree) noexcept;
}
