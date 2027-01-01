#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Text/TextDirection.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web
{
  class Element;
  class Node;
  class Text;
}

namespace krys::web::css
{
  class ComputedStyle;
}

// What editing and accessibility ask of how a page is rendered: from its box layout if that's in use, or else
// from the render tree.
// FIXME: The render tree's half goes with it.
namespace krys::web
{
  /// @brief The style @p node is rendered in, or null if it isn't rendered.
  KRYS_NODISCARD const css::ComputedStyle *RenderedStyleOf(const Node &node) noexcept;

  /// @brief Whether @p node is rendered at inline level, among text.
  KRYS_NODISCARD bool IsRenderedInline(const Node &node) noexcept;

  /// @brief Whether @p node is rendered as a line break: a `<br>`.
  KRYS_NODISCARD bool IsRenderedLineBreak(const Node &node) noexcept;

  /// @brief Whether @p node is rendered as a replaced box, or an atomic inline-level one, with a height.
  KRYS_NODISCARD bool IsRenderedAtomicBox(const Node &node) noexcept;

  /// @brief Whether @p node is rendered as a block, flex or grid container.
  KRYS_NODISCARD bool IsRenderedContainer(const Node &node) noexcept;

  /// @brief Whether the box @p node is rendered as has a height, along its block axis.
  KRYS_NODISCARD bool HasRenderedHeight(const Node &node) noexcept;

  /// @brief Whether anything in @p node has: text, a line break, an empty inline box or a box.
  KRYS_NODISCARD bool HasRenderedContent(const Node &node) noexcept;

  /// @brief Whether @p node is on a line: text, a line break or an atomic inline-level box.
  KRYS_NODISCARD bool IsOnLine(const Node &node) noexcept;

  /// @brief Whether @p node is rendered as a table, a cell of one, or any of what a table's made of: a cell,
  /// a row, a row group or a column.
  KRYS_NODISCARD bool IsRenderedAsTable(const Node &node) noexcept;

  KRYS_NODISCARD bool IsRenderedAsTableCell(const Node &node) noexcept;

  KRYS_NODISCARD bool IsRenderedAsTableRow(const Node &node) noexcept;

  /// @brief Whether @p node is a table's row group, header or footer.
  KRYS_NODISCARD bool IsRenderedAsTableSection(const Node &node) noexcept;

  KRYS_NODISCARD bool IsRenderedAsTablePart(const Node &node) noexcept;

  /// @brief Whether @p node is rendered as a row of a block-level table.
  KRYS_NODISCARD bool IsRenderedAsBlockTableRow(const Node &node) noexcept;

  /// @brief Whether @p node, a table cell, has another before it in its row or above it.
  KRYS_NODISCARD bool HasTableCellBefore(const Node &node) noexcept;

  KRYS_NODISCARD bool IsRenderedAsImage(const Node &node) noexcept;

  /// @brief Whether @p node is rendered as a block container that isn't a flex or grid container.
  KRYS_NODISCARD bool IsRenderedAsBlockContainer(const Node &node) noexcept;

  /// @brief Whether @p node is rendered as a block-level box in flow that holds others, but not the body.
  KRYS_NODISCARD bool IsRenderedAsBlockInFlow(const Node &node) noexcept;

  KRYS_NODISCARD bool IsRenderedOutOfFlow(const Node &node) noexcept;

  /// @brief Whether @p node clips all of what's in it, as its content box is empty (or if @p byBorderBox, its
  /// border box).
  KRYS_NODISCARD bool ClipsAllContent(const Node &node, bool byBorderBox) noexcept;

  /// @brief Whether `content-visibility` keeps what's in @p node from being rendered, or @p node itself.
  /// @see https://drafts.csswg.org/css-contain-2/#skips-its-contents
  KRYS_NODISCARD bool SkipsRenderedContent(const Node &node) noexcept;

  KRYS_NODISCARD bool IsSkippedInRendering(const Node &node) noexcept;

  /// @brief The same going by styles alone: whether something around @p node skips its contents.
  KRYS_NODISCARD bool IsInSkippedContent(const Node &node) noexcept;

  /// @brief The margin after @p node's box, collapsed with those of what's in it.
  KRYS_NODISCARD LayoutUnit RenderedMarginAfter(const Node &node) noexcept;

  KRYS_NODISCARD bool IsRenderedAsListItem(const Node &node) noexcept;

  /// @brief Whether there's anything in @p node 's box, a list marker or generated content too.
  KRYS_NODISCARD bool HasRenderedChildren(const Node &node) noexcept;

  /// @brief Whether boxes can be in the one @p node is rendered as: it isn't text, a line break or replaced.
  KRYS_NODISCARD bool CanHaveRenderedChildren(const Node &node) noexcept;

  /// @brief Whether @p node is rendered as a table cell with nothing in it, or only a line break.
  KRYS_NODISCARD bool IsRenderedAsEmptyTableCell(const Node &node) noexcept;

  /// @brief Whether @p node is rendered as a table cell whose content box has no height.
  KRYS_NODISCARD bool IsRenderedAsFlatTableCell(const Node &node) noexcept;

  /// @brief Whether @p node is rendered as an inline box that what's in it could do without: its lines are
  /// as they'd be if that was in what it's in.
  KRYS_NODISCARD bool IsRenderedAsPlainInlineBox(const Node &node) noexcept;

  /// @brief Whether all of @p text is white space that collapses.
  KRYS_NODISCARD bool IsOnlyCollapsibleWhiteSpace(const Text &text) noexcept;

  /// @brief The element of the block that contains @p node 's box, or null if there's none.
  KRYS_NODISCARD Element *RenderedContainingBlockOf(const Node &node) noexcept;

  /// @brief How high @p element 's padding box is, less its scrollbar, or 0 if it has none.
  KRYS_NODISCARD LayoutUnit RenderedClientHeight(const Element &element) noexcept;

  /// @brief The size of @p element 's border box, or nothing if it has no box or an inline one.
  KRYS_NODISCARD LayoutSize RenderedSizeOf(const Element &element) noexcept;

  /// @brief Where @p pointInDocument is in @p element 's border box, with the transforms on it undone, or
  /// null if it has no box or an inline one.
  KRYS_NODISCARD Maybe<PointF> PointInRenderedBox(const Element &element, PointF pointInDocument) noexcept;

  /// @brief The rectangle around @p node, from the top left of its document.
  KRYS_NODISCARD RectF RenderedBoundsInDocument(const Node &node) noexcept;

  /// @brief What's scrolled to for an element, from the top left of its document.
  struct RevealedArea
  {
    /// @brief The rectangle around it.
    LayoutRect Bounds;
    /// @brief That with its `scroll-margin` around it.
    LayoutRect WithScrollMargin;
    /// @brief Whether scrolling the page leaves it where it is in the view.
    bool IsFixed {false};
  };

  /// @brief What's scrolled to for @p element, or null if it isn't rendered.
  /// @see https://drafts.csswg.org/css-scroll-snap-1/#scroll-margin
  KRYS_NODISCARD Maybe<RevealedArea> RevealedAreaOf(const Element &element) noexcept;

  /// @brief Whether @p node is rendered at all: it has a box, or one in an `<svg>`.
  KRYS_NODISCARD bool IsRendered(const Node &node) noexcept;

  /// @brief Whether @p node is an inline box, such as a `<span>`'s.
  KRYS_NODISCARD bool IsRenderedAsInlineBox(const Node &node) noexcept;

  /// @brief Whether there's anything on the lines of @p node, a block container; null if it isn't one, or
  /// has blocks in it rather than lines.
  KRYS_NODISCARD Maybe<bool> HasContentOnLines(const Node &node) noexcept;

  /// @brief Whether any of @p node is in @p rect, from the top left of the document, and not clipped by what
  /// it's in.
  KRYS_NODISCARD bool IsRenderedIn(const Node &node, const LayoutRect &rect) noexcept;

  /// @brief How wide @p element's borders are on each side: a table cell's are its halves of those it shares.
  KRYS_NODISCARD RectEdges<LayoutUnit> RenderedBordersOf(const Element &element) noexcept;

  /// @brief Whether @p item has a list marker, what that shows as text, with its suffix, and the rectangle
  /// around it, from the top left of the document.
  KRYS_NODISCARD bool HasListMarker(const Element &item) noexcept;

  KRYS_NODISCARD utf8_string ListMarkerText(const Element &item) noexcept;

  KRYS_NODISCARD RectF ListMarkerBoundsInDocument(const Element &item) noexcept;

  /// @brief The text that `content` gives @p pseudoElement, in place of which goes its alternative text if it
  /// has that.
  KRYS_NODISCARD utf8_string GeneratedTextOf(const Element &pseudoElement) noexcept;

  /// @brief The direction of the block container @p node is in or is.
  KRYS_NODISCARD text::TextDirection RenderedDirectionAt(const Node &node) noexcept;

  /// @brief A text node's text as it's rendered.
  struct RenderedText
  {
    /// @brief Characters next to each other on a line, by offsets into the text.
    struct Run
    {
      uint32 Start {0};
      uint32 End {0};
      bool IsVisible {true};
    };

    /// @brief All of it, once transformed, with what's collapsed too.
    utf8_string Characters;

    /// @brief What shows of it, in order.
    List<Run> Runs;
  };

  enum class RenderedTextForm : uint8
  {
    /// @brief As it shows.
    Shown,

    /// @brief As it is in the document.
    Original,

    /// @brief As it shows, but with backslashes for the yen signs that show in place of them.
    WithBackslashes,
  };

  /// @brief @p text, which is rendered, in @p form.
  KRYS_NODISCARD RenderedText RenderedTextOf(const Text &text,
                                             RenderedTextForm form = RenderedTextForm::Shown) noexcept;

  /// @brief All of @p text once it's transformed, which may not be as long as it is in the document.
  KRYS_NODISCARD utf8_string ShownTextOf(const Text &text) noexcept;

  /// @brief Whether any of @p text shows, or keeps a line.
  KRYS_NODISCARD bool HasRenderedText(const Text &text) noexcept;

  /// @brief The offsets into @p text of the first of its characters that shows, or 0 if none does, and after
  /// the last, or its length.
  KRYS_NODISCARD uint32 FirstRenderedOffset(const Text &text) noexcept;

  KRYS_NODISCARD uint32 LastRenderedOffset(const Text &text) noexcept;

  /// @brief Whether there's a caret position at @p offset into @p text: beside a character that shows, but
  /// not in one made of several code points.
  KRYS_NODISCARD bool HasCaretAt(const Text &text, uint32 offset) noexcept;

  /// @brief Whether the character at @p offset into @p text shows.
  KRYS_NODISCARD bool IsRenderedCharacterAt(const Text &text, uint32 offset) noexcept;

  /// @brief How many of the code units before @p offset into @p text show.
  KRYS_NODISCARD uint32 RenderedLengthBefore(const Text &text, uint32 offset) noexcept;

  /// @brief Whether @p offset into @p text is after a character that shows, or the one that a line wraps at.
  KRYS_NODISCARD bool IsAfterRenderedCharacter(const Text &text, uint32 offset) noexcept;

  /// @brief Whether @p offset into @p text is before one, or where a line wraps.
  KRYS_NODISCARD bool IsBeforeRenderedCharacter(const Text &text, uint32 offset) noexcept;

  /// @brief The offset of the character before or after @p offset into what @p node's rendered as.
  KRYS_NODISCARD int32 PreviousCharacterOffset(const Node &node, int32 offset) noexcept;

  KRYS_NODISCARD int32 NextCharacterOffset(const Node &node, int32 offset) noexcept;

  /// @brief The offset that deleting backwards from @p offset deletes to.
  KRYS_NODISCARD int32 PreviousOffsetForDeletion(const Node &node, int32 offset) noexcept;
}
