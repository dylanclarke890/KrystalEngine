#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Text/TextDirection.hpp"

namespace krys::web
{
  class Node;
  class Text;
}

namespace krys::web::css
{
  class ComputedStyle;
}

// What editing asks of how a page is rendered: from its box layout if that's in use, or else from the render
// tree.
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

  /// @brief The direction of the block container @p node is in or is.
  KRYS_NODISCARD text::TextDirection RenderedDirectionAt(const Node &node) noexcept;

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
