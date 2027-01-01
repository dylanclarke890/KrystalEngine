/*
 * Copyright (C) 2004-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2013-2015 Google Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Editing/Selection/VisibleUnits.hpp"
#include "Krystal.Core/Strings/CodePointIterator.hpp"
#include "Krystal.Text/TextBoundaries.hpp"
#include "Krystal.Text/TextBreakIterator.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Ranges/SimpleRange.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/Editing.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/Editing/Selection/RenderedLine.hpp"
#include "Krystal.Web/Editing/Selection/RenderedPosition.hpp"
#include "Krystal.Web/Editing/TextIterator.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/Rendering/RenderBlockFlow.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"
#include <algorithm>

namespace krys::web
{
  namespace
  {
    KRYS_NODISCARD bool IsHTMLBRElement(const Node &node) noexcept
    {
      auto *element = DynamicDowncast<HTMLElement>(node);
      return element && element->TagQualifiedName().TagName() == TagName::br;
    }

    KRYS_NODISCARD RefPtr<Node> PreviousLeafWithSameEditability(Node *node,
                                                                EditableType editableType) noexcept
    {
      bool editable = HasEditableStyle(*node, editableType);
      auto *previousNode = PreviousLeafNode(node);
      while (previousNode)
      {
        if (editable == HasEditableStyle(*previousNode, editableType))
        {
          return ShareRefPtr(previousNode);
        }
        previousNode = PreviousLeafNode(previousNode);
      }
      return nullptr;
    }

    KRYS_NODISCARD RefPtr<Node> NextLeafWithSameEditability(Node *node, EditableType editableType) noexcept
    {
      if (!node)
      {
        return nullptr;
      }

      bool editable = HasEditableStyle(*node, editableType);
      auto *nextNode = NextLeafNode(node);
      while (nextNode)
      {
        if (editable == HasEditableStyle(*nextNode, editableType))
        {
          return ShareRefPtr(nextNode);
        }
        nextNode = NextLeafNode(nextNode);
      }
      return nullptr;
    }

    // FIXME: consolidate with code in previousLinePosition.
    KRYS_NODISCARD Position PreviousLineCandidatePosition(Node *node, const VisiblePosition &visiblePosition,
                                                          EditableType editableType) noexcept
    {
      auto highestRoot = HighestEditableRoot(visiblePosition.DeepEquivalent(), editableType);
      auto previousNode = PreviousLeafWithSameEditability(node, editableType);

      while (
        previousNode
        && (!RenderedStyleOf(*previousNode)
            || InSameLine(VisiblePosition(FirstPositionInOrBeforeNode(previousNode.get())), visiblePosition)))
      {
        previousNode = PreviousLeafWithSameEditability(previousNode.get(), editableType);
      }

      while (previousNode && !Is<ShadowRoot>(*previousNode))
      {
        if (HighestEditableRoot(FirstPositionInOrBeforeNode(previousNode.get()), editableType) != highestRoot)
        {
          break;
        }

        Position pos = IsHTMLBRElement(*previousNode)
                         ? PositionBeforeNode(previousNode.get())
                         : CreateDeprecatedLegacyPosition(RefPtr<Node>(previousNode),
                                                          static_cast<uint32>(CaretMaxOffset(*previousNode)));

        if (pos.IsCandidate())
        {
          return pos;
        }

        previousNode = PreviousLeafWithSameEditability(previousNode.get(), editableType);
      }
      return Position();
    }

    KRYS_NODISCARD Position NextLineCandidatePosition(Node *node, const VisiblePosition &visiblePosition,
                                                      EditableType editableType) noexcept
    {
      auto highestRoot = HighestEditableRoot(visiblePosition.DeepEquivalent(), editableType);
      auto nextNode = NextLeafWithSameEditability(node, editableType);
      while (
        nextNode
        && (!RenderedStyleOf(*nextNode)
            || InSameLine(VisiblePosition(FirstPositionInOrBeforeNode(nextNode.get())), visiblePosition)))
      {
        nextNode = NextLeafWithSameEditability(nextNode.get(), EditableType::ContentIsEditable);
      }

      while (nextNode && !Is<ShadowRoot>(*nextNode))
      {
        if (HighestEditableRoot(FirstPositionInOrBeforeNode(nextNode.get()), editableType) != highestRoot)
        {
          break;
        }

        Position pos;
        pos = CreateDeprecatedLegacyPosition(RefPtr<Node>(nextNode),
                                             static_cast<uint32>(CaretMinOffset(*nextNode)));

        if (pos.IsCandidate())
        {
          return pos;
        }

        nextNode = NextLeafWithSameEditability(nextNode.get(), editableType);
      }
      return Position();
    }

    KRYS_NODISCARD bool IsTextOrLineBreak(const RenderedLeaf &leaf) noexcept
    {
      return leaf && (leaf.IsText() || leaf.IsBR());
    }

    /// @brief The text or line break before (or if @p isNext, after) @p leaf on its line, in the order of the
    /// document, or at @p leaf itself if it's @p inclusive.
    KRYS_NODISCARD RenderedLeaf TextOrLineBreakFrom(RenderedLeaf leaf, bool isNext, bool inclusive) noexcept
    {
      auto advance = [&](const RenderedLeaf &from)
      {
        return isNext ? from.NextInOrder() : from.PreviousInOrder();
      };
      if (leaf && !inclusive)
      {
        leaf = advance(leaf);
      }
      while (leaf && !IsTextOrLineBreak(leaf))
      {
        leaf = advance(leaf);
      }
      return leaf;
    }

    /// @brief The text or line break before (or if @p isNext, after) @p start in the order of the document,
    /// among what's as editable as @p visiblePosition, and whether it's on another block's line.
    KRYS_NODISCARD RenderedLeaf LogicallyAdjacentLeaf(const VisiblePosition &visiblePosition,
                                                      RenderedLeaf start, bool isNext,
                                                      bool &isOnDifferentLine) noexcept
    {
      if (auto adjacent = TextOrLineBreakFrom(start, isNext, false))
      {
        return adjacent;
      }
      if (auto line = isNext ? start.Line().Next() : start.Line().Previous())
      {
        // FIXME: Why isn't isOnDifferentLine set here?
        if (auto adjacent = TextOrLineBreakFrom(isNext ? line->First() : line->Last(), isNext, true))
        {
          return adjacent;
        }
      }
      while (start && start.GetNode())
      {
        auto position = isNext ? NextLineCandidatePosition(start.GetNode(), visiblePosition,
                                                           EditableType::ContentIsEditable)
                               : PreviousLineCandidatePosition(start.GetNode(), visiblePosition,
                                                               EditableType::ContentIsEditable);
        if (position.IsNull())
        {
          break;
        }
        auto leaf = RenderedLeafAt(position, Affinity::Downstream).Leaf;
        if (!leaf)
        {
          break;
        }
        const auto &line = leaf.Line();
        if (!line.IsSameAs(start.Line()))
        {
          if (auto adjacent = TextOrLineBreakFrom(isNext ? line.First() : line.Last(), isNext, true))
          {
            isOnDifferentLine = true;
            return adjacent;
          }
        }
        start = isNext ? line.LastWithNode() : line.First();
      }
      return {};
    }

    /// @brief The text before (or if @p isNext, after) @p leaf, and whether that's on another line.
    KRYS_NODISCARD RenderedLeaf LogicallyAdjacentText(const VisiblePosition &visiblePosition,
                                                      const RenderedLeaf &leaf, bool isNext,
                                                      bool &isOnDifferentLine) noexcept
    {
      isOnDifferentLine = false;
      auto adjacent = LogicallyAdjacentLeaf(visiblePosition, leaf, isNext, isOnDifferentLine);
      while (adjacent && !adjacent.IsText())
      {
        isOnDifferentLine = true;
        adjacent = LogicallyAdjacentLeaf(visiblePosition, adjacent, isNext, isOnDifferentLine);
      }
      return adjacent;
    }

    KRYS_NODISCARD text::TextBreakIterator
      WordBreakIteratorForMinOffsetBoundary(const VisiblePosition &visiblePosition, const RenderedLeaf &leaf,
                                            uint32 &previousLength, bool &previousIsOnDifferentLine,
                                            utf8_string &string) noexcept
    {
      string.clear();
      if (auto previous = LogicallyAdjacentText(visiblePosition, leaf, false, previousIsOnDifferentLine))
      {
        previousLength = previous.End() - previous.Start();
        string.append(previous.OriginalText());
      }
      string.append(leaf.OriginalText());
      return text::WordBreakIterator(string);
    }

    KRYS_NODISCARD text::TextBreakIterator
      WordBreakIteratorForMaxOffsetBoundary(const VisiblePosition &visiblePosition, const RenderedLeaf &leaf,
                                            bool &nextIsOnDifferentLine, utf8_string &string) noexcept
    {
      string = leaf.OriginalText();
      if (auto next = LogicallyAdjacentText(visiblePosition, leaf, true, nextIsOnDifferentLine))
      {
        string.append(next.OriginalText());
      }
      return text::WordBreakIterator(string);
    }

    KRYS_NODISCARD bool IsLogicalStartOfWord(const text::TextBreakIterator &iter, int32 position,
                                             bool hardLineBreak) noexcept
    {
      bool boundary = hardLineBreak ? true : iter.IsBoundary(static_cast<uint32>(position));
      if (!boundary)
      {
        return false;
      }

      iter.Following(static_cast<uint32>(position));
      // IsWordBreak returns true after moving across a word and false after moving across a
      // punctuation/space.
      return iter.IsWordBreak();
    }

    KRYS_NODISCARD bool IslogicalEndOfWord(const text::TextBreakIterator &iter, int32 position,
                                           bool hardLineBreak) noexcept
    {
      bool boundary = iter.IsBoundary(static_cast<uint32>(position));
      return (hardLineBreak || boundary) && iter.IsWordBreak();
    }

    enum class CursorMovementDirection : bool
    {
      MoveLeft,
      MoveRight,
    };

    KRYS_NODISCARD VisiblePosition VisualWordPosition(const VisiblePosition &visiblePosition,
                                                      CursorMovementDirection direction,
                                                      bool skipsSpaceWhenMovingRight) noexcept
    {
      if (visiblePosition.IsNull() || !visiblePosition.DeepEquivalent().GetDocument())
      {
        return VisiblePosition();
      }

      visiblePosition.DeepEquivalent().GetDocument()->UpdateLayoutIgnorePendingStylesheets();

      text::TextDirection blockDirection = DirectionOfEnclosingBlock(visiblePosition.DeepEquivalent());
      RenderedLeaf previouslyVisitedBox;
      VisiblePosition current = visiblePosition;
      List<VisiblePosition> visited;
      text::TextBreakIterator iter;

      utf8_string string;

      while (true)
      {
        VisiblePosition adjacentCharacterPosition =
          direction == CursorMovementDirection::MoveRight ? current.Right(true) : current.Left(true);
        if (adjacentCharacterPosition == current || adjacentCharacterPosition.IsNull())
        {
          return VisiblePosition();
        }
        // FIXME: Moving by character can go round in circles in text of both directions.
        if (std::ranges::contains(visited, adjacentCharacterPosition))
        {
          return VisiblePosition();
        }

        // FIXME: Why force the use of upstream affinity here instead of the position's,
        // which will get affinity from adjacentCharacterPosition?
        auto [box, offsetInBox] =
          RenderedLeafAt(adjacentCharacterPosition.DeepEquivalent(), Affinity::Upstream);

        if (!box)
        {
          break;
        }
        if (!box.IsText())
        {
          visited.push_back(current);
          current = adjacentCharacterPosition;
          continue;
        }

        uint32 previousBoxLength = 0;
        bool previousBoxInDifferentLine = false;
        bool nextBoxInDifferentLine = false;
        bool movingIntoNewBox = previouslyVisitedBox != box;

        if (offsetInBox == box.Start())
        {
          iter = WordBreakIteratorForMinOffsetBoundary(adjacentCharacterPosition, box, previousBoxLength,
                                                       previousBoxInDifferentLine, string);
        }
        else if (offsetInBox == box.End())
        {
          iter = WordBreakIteratorForMaxOffsetBoundary(adjacentCharacterPosition, box, nextBoxInDifferentLine,
                                                       string);
        }
        else if (movingIntoNewBox)
        {
          iter = text::WordBreakIterator(string = box.OriginalText());
          previouslyVisitedBox = box;
        }

        if (!iter)
        {
          break;
        }

        iter.First();
        int32 offsetInIterator = static_cast<int32>(offsetInBox - box.Start() + previousBoxLength);

        bool isWordBreak;
        bool boxHasSameDirectionalityAsBlock = box.Direction() == blockDirection;
        bool movingBackward =
          (direction == CursorMovementDirection::MoveLeft && box.Direction() == text::TextDirection::LTR)
          || (direction == CursorMovementDirection::MoveRight && box.Direction() == text::TextDirection::RTL);
        if ((skipsSpaceWhenMovingRight && boxHasSameDirectionalityAsBlock)
            || (!skipsSpaceWhenMovingRight && movingBackward))
        {
          bool logicalStartInRenderer = offsetInBox == box.Start() && previousBoxInDifferentLine;
          isWordBreak = IsLogicalStartOfWord(iter, offsetInIterator, logicalStartInRenderer);
          if (isWordBreak && offsetInBox == box.End() && nextBoxInDifferentLine)
          {
            isWordBreak = false;
          }
        }
        else
        {
          bool logicalEndInRenderer = offsetInBox == box.End() && nextBoxInDifferentLine;
          isWordBreak = IslogicalEndOfWord(iter, offsetInIterator, logicalEndInRenderer);
          if (isWordBreak && offsetInBox == box.Start() && previousBoxInDifferentLine)
          {
            isWordBreak = false;
          }
        }

        if (isWordBreak)
        {
          return adjacentCharacterPosition;
        }

        visited.push_back(current);
        current = adjacentCharacterPosition;
      }
      return VisiblePosition();
    }
  }

  VisiblePosition LeftWordPosition(const VisiblePosition &visiblePosition,
                                   bool skipsSpaceWhenMovingRight) noexcept
  {
    VisiblePosition leftWordBreak =
      VisualWordPosition(visiblePosition, CursorMovementDirection::MoveLeft, skipsSpaceWhenMovingRight);
    leftWordBreak = visiblePosition.HonorEditingBoundaryAtOrBefore(leftWordBreak);

    // FIXME: How should we handle a non-editable position?
    if (leftWordBreak.IsNull() && IsEditablePosition(visiblePosition.DeepEquivalent()))
    {
      text::TextDirection blockDirection = DirectionOfEnclosingBlock(visiblePosition.DeepEquivalent());
      leftWordBreak = blockDirection == text::TextDirection::LTR ? StartOfEditableContent(visiblePosition)
                                                                 : EndOfEditableContent(visiblePosition);
    }
    return leftWordBreak;
  }

  VisiblePosition RightWordPosition(const VisiblePosition &visiblePosition,
                                    bool skipsSpaceWhenMovingRight) noexcept
  {
    VisiblePosition rightWordBreak =
      VisualWordPosition(visiblePosition, CursorMovementDirection::MoveRight, skipsSpaceWhenMovingRight);
    rightWordBreak = visiblePosition.HonorEditingBoundaryAtOrBefore(rightWordBreak);

    // FIXME: How should we handle a non-editable position?
    if (rightWordBreak.IsNull() && IsEditablePosition(visiblePosition.DeepEquivalent()))
    {
      text::TextDirection blockDirection = DirectionOfEnclosingBlock(visiblePosition.DeepEquivalent());
      rightWordBreak = blockDirection == text::TextDirection::LTR ? EndOfEditableContent(visiblePosition)
                                                                  : StartOfEditableContent(visiblePosition);
    }
    return rightWordBreak;
  }

  namespace
  {
    void Prepend(utf8_string &buffer, utf8_stringview string) noexcept
    {
      buffer.insert(0, string);
    }

    void PrependRepeatedCharacter(utf8_string &buffer, char8 character, uint32 count) noexcept
    {
      buffer.insert(0, count, character);
    }

    void AppendRepeatedCharacter(utf8_string &buffer, char8 character, uint32 count) noexcept
    {
      buffer.append(count, character);
    }

    KRYS_NODISCARD bool IsInTextSecurityMode(Node *node) noexcept
    {
      const auto *style = node ? RenderedStyleOf(*node) : nullptr;
      return style && style->TextSecurity() != css::computed::TextSecurity::None;
    }
  }

  uint32 SuffixLengthForRange(const dom::SimpleRange &forwardsScanRange, utf8_string &string) noexcept
  {
    uint32 suffixLength = 0;
    TextIterator forwardsIterator(forwardsScanRange);
    while (!forwardsIterator.AtEnd())
    {
      utf8_stringview text = forwardsIterator.Text();
      uint32 i = text::EndOfFirstWordBoundaryContext(text);
      string.append(text.substr(0, i));
      suffixLength += i;
      if (i < text.size())
      {
        break;
      }
      forwardsIterator.Advance();
    }
    return suffixLength;
  }

  uint32 PrefixLengthForRange(const dom::SimpleRange &backwardsScanRange, utf8_string &string) noexcept
  {
    uint32 prefixLength = 0;
    SimplifiedBackwardsTextIterator backwardsIterator(backwardsScanRange);
    while (!backwardsIterator.AtEnd())
    {
      utf8_stringview text = backwardsIterator.Text();
      uint32 i = text::StartOfLastWordBoundaryContext(text);
      Prepend(string, text.substr(i));
      prefixLength += static_cast<uint32>(text.size()) - i;
      if (i > 0)
      {
        break;
      }
      backwardsIterator.Advance();
    }
    return prefixLength;
  }

  uint32 BackwardSearchForBoundaryWithTextIterator(SimplifiedBackwardsTextIterator &it, utf8_string &string,
                                                   uint32 suffixLength,
                                                   BoundarySearchFunction searchFunction) noexcept
  {
    uint32 next = 0;
    bool needMoreContext = false;
    while (!it.AtEnd())
    {
      bool inTextSecurityMode = IsInTextSecurityMode(it.GetNode());
      // iterate to get chunks until the searchFunction returns a non-zero value.
      if (!inTextSecurityMode)
      {
        Prepend(string, it.Text());
      }
      else
      {
        // Treat bullets used in the text security mode as regular characters when looking for boundaries
        PrependRepeatedCharacter(string, 'x', static_cast<uint32>(it.Text().size()));
      }
      if (string.size() > suffixLength)
      {
        next = searchFunction(string, static_cast<uint32>(string.size()) - suffixLength,
                              BoundarySearchContextAvailability::MayHaveMoreContext, needMoreContext);
        if (next > 1) // FIXME: This is a work around for https://webkit.org/b/115070. We need to provide more
                      // contexts in general case.
        {
          break;
        }
      }
      it.Advance();
    }
    if (needMoreContext && string.size() > suffixLength)
    {
      // The last search returned the beginning of the buffer and asked for more context,
      // but there is no earlier text. Force a search with what's available.
      next = searchFunction(string, static_cast<uint32>(string.size()) - suffixLength,
                            BoundarySearchContextAvailability::DontHaveMoreContext, needMoreContext);
      krys_debug_assert(!needMoreContext);
    }

    return next;
  }

  uint32 ForwardSearchForBoundaryWithTextIterator(TextIterator &it, utf8_string &string, uint32 prefixLength,
                                                  BoundarySearchFunction searchFunction) noexcept
  {
    uint32 next = 0;
    bool needMoreContext = false;
    while (!it.AtEnd())
    {
      bool inTextSecurityMode = IsInTextSecurityMode(it.GetNode());
      // Keep asking the iterator for chunks until the search function
      // returns an end value not equal to the length of the string passed to it.
      if (!inTextSecurityMode)
      {
        string.append(it.Text());
      }
      else
      {
        // Treat bullets used in the text security mode as regular characters when looking for boundaries
        AppendRepeatedCharacter(string, 'x', static_cast<uint32>(it.Text().size()));
      }
      if (string.size() > prefixLength)
      {
        next = searchFunction(string, prefixLength, BoundarySearchContextAvailability::MayHaveMoreContext,
                              needMoreContext);
        if (next != string.size())
        {
          break;
        }
      }
      it.Advance();
    }
    if (needMoreContext && string.size() > prefixLength)
    {
      // The last search returned the end of the buffer and asked for more context,
      // but there is no further text. Force a search with what's available.
      next = searchFunction(string, prefixLength, BoundarySearchContextAvailability::DontHaveMoreContext,
                            needMoreContext);
      krys_debug_assert(!needMoreContext);
    }

    return next;
  }

  namespace
  {
    enum class NeedsContextAtParagraphStart : bool
    {
      No,
      Yes,
    };

    KRYS_NODISCARD VisiblePosition PreviousBoundary(
      const VisiblePosition &position, BoundarySearchFunction searchFunction,
      NeedsContextAtParagraphStart needsContextAtParagraphStart = NeedsContextAtParagraphStart::No) noexcept
    {
      auto boundary = position.DeepEquivalent().ParentEditingBoundary();
      if (!boundary)
      {
        return {};
      }

      utf8_string string;
      uint32 suffixLength = 0;

      auto searchRange =
        dom::CreateSimpleRange(dom::CreateBoundaryPointBeforeNodeContents(*boundary), position);
      if (!searchRange)
      {
        return {};
      }

      if (needsContextAtParagraphStart == NeedsContextAtParagraphStart::Yes && IsStartOfParagraph(position))
      {
        auto forwardsScanRange = dom::CreateSimpleRange(searchRange->Start, EndOfParagraph(position));
        if (!forwardsScanRange)
        {
          return {};
        }
        for (TextIterator forwardsIterator(*forwardsScanRange); !forwardsIterator.AtEnd();
             forwardsIterator.Advance())
        {
          string.append(forwardsIterator.Text());
        }
        suffixLength = static_cast<uint32>(string.size());
      }
      else if (text::RequiresContextForWordBoundary(position.CharacterBefore()))
      {
        auto forwardsScanRange =
          dom::CreateSimpleRange(searchRange->End, dom::CreateBoundaryPointAfterNodeContents(*boundary));
        suffixLength = SuffixLengthForRange(forwardsScanRange, string);
      }

      SimplifiedBackwardsTextIterator it(*searchRange);
      uint32 next = BackwardSearchForBoundaryWithTextIterator(it, string, suffixLength, searchFunction);

      if (!next)
      {
        return it.AtEnd() ? VisiblePosition(CreateDeprecatedLegacyPosition(searchRange->Start)) : position;
      }

      auto &node = *(it.AtEnd() ? *searchRange : it.Range()).Start.Container;
      auto *textNode = DynamicDowncast<Text>(node);
      if (textNode && !suffixLength && next <= textNode->Length())
      {
        // The next variable contains a usable index into a text node.
        return VisiblePosition(CreateDeprecatedLegacyPosition(ShareRefPtr(&node), next));
      }

      // Use the character iterator to translate the next value into a DOM position.
      BackwardsCharacterIterator charIt(*searchRange);
      if (next < string.size() - suffixLength)
      {
        charIt.Advance(static_cast<int32>(string.size() - suffixLength - next));
      }
      // FIXME: charIt can get out of shadow host.
      return VisiblePosition(CreateDeprecatedLegacyPosition(charIt.Range().End));
    }

    KRYS_NODISCARD VisiblePosition NextBoundary(const VisiblePosition &c,
                                                BoundarySearchFunction searchFunction) noexcept
    {
      Position pos = c.DeepEquivalent();
      auto boundary = pos.ParentEditingBoundary();
      if (!boundary)
      {
        return VisiblePosition();
      }

      auto &boundaryDocument = boundary->NodeDocument();

      utf8_string string;
      uint32 prefixLength = 0;

      if (text::RequiresContextForWordBoundary(c.CharacterAfter()))
      {
        auto backwardsScanRange =
          dom::CreateSimpleRange(dom::CreateBoundaryPointBeforeNodeContents(boundaryDocument), c);
        if (!backwardsScanRange)
        {
          return {};
        }
        prefixLength = PrefixLengthForRange(*backwardsScanRange, string);
      }

      auto searchRange = dom::CreateSimpleRange(c, dom::CreateBoundaryPointAfterNodeContents(*boundary));
      if (!searchRange)
      {
        return {};
      }

      TextIterator it(*searchRange, TextIteratorBehavior::EmitsCharactersBetweenAllVisiblePositions);
      uint32 next = ForwardSearchForBoundaryWithTextIterator(it, string, prefixLength, searchFunction);

      if (it.AtEnd() && next == string.size())
      {
        pos = CreateDeprecatedLegacyPosition(searchRange->End);
      }
      else if (next > prefixLength)
      {
        // Use the character iterator to translate the next value into a DOM position.
        CharacterIterator charIt(*searchRange,
                                 TextIteratorBehavior::EmitsCharactersBetweenAllVisiblePositions);
        charIt.Advance(static_cast<int32>(next - prefixLength - 1));
        if (charIt.AtEnd())
        {
          return {};
        }

        auto characterRange = charIt.Range();
        pos = CreateDeprecatedLegacyPosition(characterRange.End);

        if (charIt.Text()[0] == '\n')
        {
          // FIXME: workaround for collapsed range (where only start position is correct) emitted for some
          // emitted newlines (see rdar://5192593)
          if (VisiblePosition(pos) == VisiblePosition(CreateDeprecatedLegacyPosition(characterRange.Start)))
          {
            charIt.Advance(1);
            pos = CreateDeprecatedLegacyPosition(charIt.Range().Start);
          }
        }
      }

      return VisiblePosition(pos, Affinity::Upstream);
    }
  }

  // ---------

  uint32 StartWordBoundary(utf8_stringview text, uint32 offset,
                           BoundarySearchContextAvailability mayHaveMoreContext,
                           bool &needMoreContext) noexcept
  {
    krys_debug_assert(offset);
    if (mayHaveMoreContext == BoundarySearchContextAvailability::MayHaveMoreContext
        && !text::StartOfLastWordBoundaryContext(text.substr(0, offset)))
    {
      needMoreContext = true;
      return 0;
    }
    needMoreContext = false;
    int32 start, end;
    int32 position = static_cast<int32>(offset);
    position = static_cast<int32>(text::PreviousCodePointStart(text, static_cast<size_t>(position)));
    text::FindWordBoundary(text, position, &start, &end);
    return static_cast<uint32>(start);
  }

  VisiblePosition StartOfWord(const VisiblePosition &position, WordSide side) noexcept
  {
    // FIXME: This returns a null VP for c at the start of the document
    // and side == LeftWordIfOnBoundary
    VisiblePosition p = position;
    if (side == WordSide::RightWordIfOnBoundary)
    {
      // at paragraph end, the startofWord is the current position
      if (IsEndOfParagraph(position))
      {
        return position;
      }

      p = position.Next();
      if (p.IsNull())
      {
        return position;
      }
    }
    return PreviousBoundary(p, StartWordBoundary);
  }

  uint32 EndWordBoundary(utf8_stringview text, uint32 offset,
                         BoundarySearchContextAvailability mayHaveMoreContext, bool &needMoreContext) noexcept
  {
    krys_debug_assert(offset <= text.size());
    if (mayHaveMoreContext == BoundarySearchContextAvailability::MayHaveMoreContext
        && text::EndOfFirstWordBoundaryContext(text.substr(offset)) == text.size() - offset)
    {
      needMoreContext = true;
      return static_cast<uint32>(text.size());
    }
    needMoreContext = false;
    int32 end;
    text::FindEndWordBoundary(text, static_cast<int32>(offset), &end);
    return static_cast<uint32>(end);
  }

  VisiblePosition EndOfWord(const VisiblePosition &position, WordSide side) noexcept
  {
    VisiblePosition p = position;
    if (side == WordSide::LeftWordIfOnBoundary)
    {
      if (IsStartOfParagraph(position))
      {
        return position;
      }

      p = position.Previous();
      if (p.IsNull())
      {
        return position;
      }
    }
    else if (IsEndOfParagraph(position))
    {
      return position;
    }

    return NextBoundary(p, EndWordBoundary);
  }

  namespace
  {
    KRYS_NODISCARD uint32 PreviousWordPositionBoundary(utf8_stringview text, uint32 offset,
                                                       BoundarySearchContextAvailability mayHaveMoreContext,
                                                       bool &needMoreContext) noexcept
    {
      if (mayHaveMoreContext == BoundarySearchContextAvailability::MayHaveMoreContext
          && !text::StartOfLastWordBoundaryContext(text.substr(0, offset)))
      {
        needMoreContext = true;
        return 0;
      }
      needMoreContext = false;
      return static_cast<uint32>(text::FindNextWordFromIndex(text, static_cast<int32>(offset), false));
    }

    KRYS_NODISCARD uint32 NextWordPositionBoundary(utf8_stringview text, uint32 offset,
                                                   BoundarySearchContextAvailability mayHaveMoreContext,
                                                   bool &needMoreContext) noexcept
    {
      if (mayHaveMoreContext == BoundarySearchContextAvailability::MayHaveMoreContext
          && text::EndOfFirstWordBoundaryContext(text.substr(offset)) == text.size() - offset)
      {
        needMoreContext = true;
        return static_cast<uint32>(text.size());
      }
      needMoreContext = false;
      return static_cast<uint32>(text::FindNextWordFromIndex(text, static_cast<int32>(offset), true));
    }
  }

  VisiblePosition PreviousWordPosition(const VisiblePosition &position) noexcept
  {
    return position.HonorEditingBoundaryAtOrBefore(PreviousBoundary(position, PreviousWordPositionBoundary));
  }

  VisiblePosition NextWordPosition(const VisiblePosition &position) noexcept
  {
    return position.HonorEditingBoundaryAtOrAfter(NextBoundary(position, NextWordPositionBoundary));
  }

  bool IsStartOfWord(const VisiblePosition &p) noexcept
  {
    return p.IsNotNull() && p == StartOfWord(p, WordSide::RightWordIfOnBoundary);
  }

  // ---------

  namespace
  {
    enum class LineEndpointComputationMode : bool
    {
      UseLogicalOrdering,
      UseInlineBoxOrdering,
    };

    KRYS_NODISCARD VisiblePosition StartPositionForLine(const VisiblePosition &c,
                                                        LineEndpointComputationMode mode) noexcept
    {
      if (c.IsNull())
      {
        return VisiblePosition();
      }

      auto lineLeaf = RenderedLeafAt(c.DeepEquivalent(), c.GetAffinity()).Leaf;
      if (!lineLeaf)
      {
        // There are VisiblePositions at offset 0 in blocks without
        // RootInlineBoxes, like empty editable blocks and bordered blocks.
        Position p = c.DeepEquivalent();
        if ((IsRenderedContainer(*p.DeprecatedNode()) || IsRenderedAsTable(*p.DeprecatedNode()))
            && !p.DeprecatedEditingOffset())
        {
          return c;
        }

        return VisiblePosition();
      }

      Node *startNode = nullptr;
      auto startBox = mode == LineEndpointComputationMode::UseLogicalOrdering
                        ? lineLeaf.Line().FirstWithNode()
                        : lineLeaf.Line().Leftmost();
      // Generated content (e.g. list markers and CSS :before and :after pseudoelements) have no corresponding
      // DOM element, and so cannot be represented by a VisiblePosition. Use whatever follows instead.
      while (true)
      {
        if (!startBox)
        {
          return VisiblePosition();
        }

        startNode = startBox.GetNode();
        if (startNode)
        {
          break;
        }

        if (mode == LineEndpointComputationMode::UseLogicalOrdering)
        {
          startBox = startBox.NextInOrder();
        }
        else
        {
          startBox = startBox.Rightward();
        }
      }

      auto *startTextNode = DynamicDowncast<Text>(*startNode);
      return startTextNode ? VisiblePosition(Position(ShareRefPtr(startTextNode), startBox.Start()))
                           : VisiblePosition(PositionBeforeNode(startNode));
    }

    KRYS_NODISCARD VisiblePosition StartOfLine(const VisiblePosition &c, LineEndpointComputationMode mode,
                                               bool *reachedBoundary) noexcept
    {
      if (reachedBoundary)
      {
        *reachedBoundary = false;
      }
      // FIXME: This is the current behavior that might need to be fixed.
      // Please refer to https://bugs.webkit.org/show_bug.cgi?id=49107 for detail.
      VisiblePosition visPos = StartPositionForLine(c, mode);

      if (mode == LineEndpointComputationMode::UseLogicalOrdering)
      {
        if (auto editableRoot = HighestEditableRoot(c.DeepEquivalent()))
        {
          if (!editableRoot->Contains(visPos.DeepEquivalent().GetContainerNode()))
          {
            VisiblePosition newPosition = FirstPositionInNode(editableRoot.get());
            if (reachedBoundary)
            {
              *reachedBoundary = c == newPosition;
            }
            return newPosition;
          }
        }
      }

      return c.HonorEditingBoundaryAtOrBefore(visPos, reachedBoundary);
    }
  }

  // FIXME: Rename this function to reflect the fact it ignores bidi levels.
  VisiblePosition StartOfLine(const VisiblePosition &currentPosition) noexcept
  {
    return StartOfLine(currentPosition, LineEndpointComputationMode::UseInlineBoxOrdering, nullptr);
  }

  VisiblePosition LogicalStartOfLine(const VisiblePosition &currentPosition, bool *reachedBoundary) noexcept
  {
    return StartOfLine(currentPosition, LineEndpointComputationMode::UseLogicalOrdering, reachedBoundary);
  }

  namespace
  {
    KRYS_NODISCARD VisiblePosition EndPositionForLine(const VisiblePosition &c,
                                                      LineEndpointComputationMode mode) noexcept
    {
      if (c.IsNull())
      {
        return VisiblePosition();
      }

      auto lineLeaf = RenderedLeafAt(c.DeepEquivalent(), c.GetAffinity()).Leaf;
      if (!lineLeaf)
      {
        // There are VisiblePositions at offset 0 in blocks without
        // RootInlineBoxes, like empty editable blocks and bordered blocks.
        Position p = c.DeepEquivalent();
        if ((IsRenderedContainer(*p.DeprecatedNode()) || IsRenderedAsTable(*p.DeprecatedNode()))
            && !p.DeprecatedEditingOffset())
        {
          return c;
        }
        return VisiblePosition();
      }

      Node *endNode = nullptr;
      auto endBox = mode == LineEndpointComputationMode::UseLogicalOrdering ? lineLeaf.Line().Last()
                                                                            : lineLeaf.Line().Rightmost();
      // Generated content (e.g. list markers and CSS :before and :after pseudoelements) have no corresponding
      // DOM element, and so cannot be represented by a VisiblePosition. Use whatever precedes instead.
      while (true)
      {
        if (!endBox)
        {
          return VisiblePosition();
        }

        endNode = endBox.GetNode();
        if (endNode)
        {
          break;
        }

        if (mode == LineEndpointComputationMode::UseLogicalOrdering)
        {
          endBox = endBox.PreviousInOrder();
        }
        else
        {
          endBox = endBox.Leftward();
        }
      }

      Position pos;
      if (IsHTMLBRElement(*endNode))
      {
        pos = PositionBeforeNode(endNode);
      }
      else if (auto *endTextNode = DynamicDowncast<Text>(*endNode); endTextNode && endBox.IsText())
      {
        uint32 endOffset = endBox.Start();
        if (!endBox.IsLineBreak())
        {
          endOffset += endBox.End() - endBox.Start();
        }
        pos = Position(ShareRefPtr(endTextNode), endOffset);
      }
      else
      {
        pos = PositionAfterNode(endNode);
      }

      return VisiblePosition(pos, Affinity::Upstream);
    }

    KRYS_NODISCARD bool InSameLogicalLine(const VisiblePosition &a, const VisiblePosition &b) noexcept
    {
      return a.IsNotNull() && LogicalStartOfLine(a) == LogicalStartOfLine(b);
    }

    KRYS_NODISCARD VisiblePosition EndOfLine(const VisiblePosition &c, LineEndpointComputationMode mode,
                                             bool *reachedBoundary) noexcept
    {
      if (reachedBoundary)
      {
        *reachedBoundary = false;
      }
      // FIXME: This is the current behavior that might need to be fixed.
      // Please refer to https://bugs.webkit.org/show_bug.cgi?id=49107 for detail.
      VisiblePosition visPos = EndPositionForLine(c, mode);

      if (mode == LineEndpointComputationMode::UseLogicalOrdering)
      {
        // Make sure the end of line is at the same line as the given input position. For a wrapping line, the
        // logical end position for the not-last-2-lines might incorrectly hand back the logical beginning of
        // the next line. For example, <div contenteditable dir="rtl"
        // style="line-break:before-white-space">abcdefg abcdefg abcdefg a abcdefg abcdefg abcdefg abcdefg
        // abcdefg abcdefg abcdefg abcdefg abcdefg abcdefg </div> In this case, use the previous position of
        // the computed logical end position.
        if (!InSameLogicalLine(c, visPos))
        {
          visPos = visPos.Previous();
        }

        if (auto editableRoot = HighestEditableRoot(c.DeepEquivalent()))
        {
          if (!editableRoot->Contains(visPos.DeepEquivalent().GetContainerNode()))
          {
            VisiblePosition newPosition = LastPositionInNode(editableRoot.get());
            if (reachedBoundary)
            {
              *reachedBoundary = c == newPosition;
            }
            return newPosition;
          }
        }

        return c.HonorEditingBoundaryAtOrAfter(visPos, reachedBoundary);
      }

      // Make sure the end of line is at the same line as the given input position. Else use the previous
      // position to obtain end of line. This condition happens when the input position is before the space
      // character at the end of a soft-wrapped non-editable line. In this scenario, endPositionForLine would
      // incorrectly hand back a position in the next line instead. This fix is to account for the discrepancy
      // between lines with line-break: -internal-after-white-space style versus lines without that style,
      // which would break before a space by default.
      if (!InSameLine(c, visPos))
      {
        visPos = c.Previous();
        if (visPos.IsNull())
        {
          return VisiblePosition();
        }
        visPos = EndPositionForLine(visPos, LineEndpointComputationMode::UseInlineBoxOrdering);
      }

      return c.HonorEditingBoundaryAtOrAfter(visPos, reachedBoundary);
    }
  }

  // FIXME: Rename this function to reflect the fact it ignores bidi levels.
  VisiblePosition EndOfLine(const VisiblePosition &currentPosition) noexcept
  {
    return EndOfLine(currentPosition, LineEndpointComputationMode::UseInlineBoxOrdering, nullptr);
  }

  VisiblePosition LogicalEndOfLine(const VisiblePosition &currentPosition, bool *reachedBoundary) noexcept
  {
    return EndOfLine(currentPosition, LineEndpointComputationMode::UseLogicalOrdering, reachedBoundary);
  }

  bool InSameLine(const VisiblePosition &a, const VisiblePosition &b) noexcept
  {
    return a.IsNotNull() && StartOfLine(a) == StartOfLine(b);
  }

  bool IsStartOfLine(const VisiblePosition &p) noexcept
  {
    return p.IsNotNull() && p == StartOfLine(p);
  }

  bool IsEndOfLine(const VisiblePosition &p) noexcept
  {
    return p.IsNotNull() && p == EndOfLine(p);
  }

  bool IsLogicalEndOfLine(const VisiblePosition &p) noexcept
  {
    return p.IsNotNull() && p == LogicalEndOfLine(p);
  }

  namespace
  {
    KRYS_NODISCARD Element *RootEditableOrDocumentElement(Node &node, EditableType editableType) noexcept
    {
      if (HasEditableStyle(node, editableType))
      {
        return EditableRootForPosition(FirstPositionInOrBeforeNode(&node), editableType);
      }
      return node.NodeDocument().DocumentElement().get();
    }
  }

  VisiblePosition PreviousLinePosition(const VisiblePosition &visiblePosition, LayoutUnit lineDirectionPoint,
                                       EditableType editableType) noexcept
  {
    Position p = visiblePosition.DeepEquivalent();
    auto *node = p.DeprecatedNode();

    if (!node)
    {
      return VisiblePosition();
    }

    node->NodeDocument().UpdateLayoutIgnorePendingStylesheets();

    if (!RenderedStyleOf(*node))
    {
      return VisiblePosition();
    }

    RefPtr<const RenderedLine> line;
    if (auto leaf = RenderedLeafAt(p, visiblePosition.GetAffinity()).Leaf)
    {
      line = leaf.Line().Previous();
      // We want to skip zero height boxes.
      // This could happen in case it is a root inline box with trailing floats.
      if (line && !line->HasContent())
      {
        line = nullptr;
      }
    }

    if (!line)
    {
      Position position = PreviousLineCandidatePosition(node, visiblePosition, editableType);
      if (position.IsNotNull())
      {
        line = ShareRefPtr(RenderedPosition(VisiblePosition {position}).Line());
        if (!line)
        {
          return position;
        }
      }
    }

    if (line)
    {
      return line->PositionAt(lineDirectionPoint.ToFloat(), IsEditablePosition(p));
    }

    // Could not find a previous line. This means we must already be on the first line.
    // Move to the start of the content in this block, which effectively moves us
    // to the start of the line we're on.
    auto *rootElement = RootEditableOrDocumentElement(*node, editableType);
    if (!rootElement)
    {
      return VisiblePosition();
    }
    return FirstPositionInNode(rootElement);
  }

  VisiblePosition NextLinePosition(const VisiblePosition &visiblePosition, LayoutUnit lineDirectionPoint,
                                   EditableType editableType) noexcept
  {
    Position p = visiblePosition.DeepEquivalent();
    auto *node = p.DeprecatedNode();
    if (!node)
    {
      return VisiblePosition();
    }

    node->NodeDocument().UpdateLayoutIgnorePendingStylesheets();

    if (!RenderedStyleOf(*node))
    {
      return VisiblePosition();
    }

    RefPtr<const RenderedLine> line;
    if (auto leaf = RenderedLeafAt(p, visiblePosition.GetAffinity()).Leaf)
    {
      line = leaf.Line().Next();
      // We want to skip zero height boxes.
      // This could happen in case it is a root inline box with trailing floats.
      if (line && !line->HasContent())
      {
        line = nullptr;
      }
    }

    if (!line)
    {
      // FIXME: We need do the same in previousLinePosition.
      if (auto *child = dom::TreeTraversal::ChildAt(*node, static_cast<uint32>(p.DeprecatedEditingOffset())))
      {
        node = child;
      }
      else
      {
        node = dom::TreeTraversal::DeepLastChild(*node);
      }
      Position position = NextLineCandidatePosition(node, visiblePosition, editableType);
      if (position.IsNotNull())
      {
        line = ShareRefPtr(RenderedPosition(VisiblePosition {position}).Line());
        if (!line)
        {
          return position;
        }
      }
    }

    if (line)
    {
      return line->PositionAt(lineDirectionPoint.ToFloat(), IsEditablePosition(p));
    }

    // Could not find a next line. This means we must already be on the last line.
    // Move to the end of the content in this block, which effectively moves us
    // to the end of the line we're on.
    auto *rootElement = RootEditableOrDocumentElement(*node, editableType);
    if (!rootElement)
    {
      return VisiblePosition();
    }
    return LastPositionInNode(rootElement);
  }

  // ---------

  uint32 StartSentenceBoundary(utf8_stringview text, uint32, BoundarySearchContextAvailability,
                               bool &) noexcept
  {
    return text::SentenceBreakIterator(text).Preceding(static_cast<uint32>(text.size())).value_or(0);
  }

  VisiblePosition StartOfSentence(const VisiblePosition &position) noexcept
  {
    return PreviousBoundary(position, StartSentenceBoundary, NeedsContextAtParagraphStart::Yes);
  }

  uint32 EndSentenceBoundary(utf8_stringview text, uint32, BoundarySearchContextAvailability, bool &) noexcept
  {
    return text::SentenceBreakIterator(text).Next().value_or(static_cast<uint32>(text.size()));
  }

  VisiblePosition EndOfSentence(const VisiblePosition &position) noexcept
  {
    // FIXME: This includes the space after the punctuation that marks the end of the sentence.
    return NextBoundary(position, EndSentenceBoundary);
  }

  namespace
  {
    KRYS_NODISCARD uint32 PreviousSentencePositionBoundary(utf8_stringview text, uint32,
                                                           BoundarySearchContextAvailability, bool &) noexcept
    {
      // FIXME: This is identical to startSentenceBoundary. I'm pretty sure that's not right.
      return text::SentenceBreakIterator(text).Preceding(static_cast<uint32>(text.size())).value_or(0);
    }

    KRYS_NODISCARD uint32 NextSentencePositionBoundary(utf8_stringview text, uint32,
                                                       BoundarySearchContextAvailability, bool &) noexcept
    {
      // FIXME: This is identical to endSentenceBoundary.
      // That isn't right. This function needs to move to the equivalent position in the following sentence.
      return text::SentenceBreakIterator(text).Following(0).value_or(static_cast<uint32>(text.size()));
    }
  }

  VisiblePosition PreviousSentencePosition(const VisiblePosition &position) noexcept
  {
    return position.HonorEditingBoundaryAtOrBefore(
      PreviousBoundary(position, PreviousSentencePositionBoundary));
  }

  VisiblePosition NextSentencePosition(const VisiblePosition &position) noexcept
  {
    return position.HonorEditingBoundaryAtOrAfter(NextBoundary(position, NextSentencePositionBoundary));
  }

  RefPtr<Node> FindStartOfParagraph(Node *startNode, Node *highestRoot, Node *startBlock, int32 &offset,
                                    Position::AnchorType &type,
                                    EditingBoundaryCrossingRule boundaryCrossingRule) noexcept
  {
    Node *node = startNode;
    Node *n = startNode;
    bool startNodeIsEditable = startNode->HasEditableStyle();
    while (n)
    {
      if (boundaryCrossingRule == EditingBoundaryCrossingRule::CannotCrossEditingBoundary
          && !Position::NodeIsUserSelectAll(n) && n->HasEditableStyle() != startNodeIsEditable)
      {
        break;
      }
      if (boundaryCrossingRule == EditingBoundaryCrossingRule::CanSkipOverEditingBoundary)
      {
        while (n && n->HasEditableStyle() != startNodeIsEditable)
        {
          n = dom::TreeTraversal::PreviousPostOrder(*n, startBlock);
        }
        if (!n || !dom::TreeQueries::IsDescendant(*n, highestRoot))
        {
          break;
        }
      }
      const auto *style = RenderedStyleOf(*n);
      if (!style)
      {
        n = dom::TreeTraversal::PreviousPostOrder(*n, startBlock);
        continue;
      }
      if (style->Visibility() != css::computed::Visibility::Visible)
      {
        n = dom::TreeTraversal::PreviousPostOrder(*n, startBlock);
        continue;
      }

      if (IsRenderedLineBreak(*n) || IsBlock(*n))
      {
        break;
      }

      if (const auto *textNode = DynamicDowncast<Text>(*n); textNode && HasRenderedText(*textNode))
      {
        type = Position::AnchorType::PositionIsOffsetInAnchor;
        if (css::computed::PreservesNewlines(style->WhiteSpaceCollapse()))
        {
          const auto text = RenderedTextOf(*textNode).Characters;
          int32 i = static_cast<int32>(text.size());
          int32 o = offset;
          if (n == startNode && o < i)
          {
            i = std::max(0, o);
          }
          while (--i >= 0)
          {
            if (text[static_cast<size_t>(i)] == '\n')
            {
              offset = i + 1;
              return ShareRefPtr(n);
            }
          }
        }
        node = n;
        offset = 0;
        n = dom::TreeTraversal::PreviousPostOrder(*n, startBlock);
      }
      else if (EditingIgnoresContent(*n) || IsRenderedTable(n))
      {
        node = n;
        type = Position::AnchorType::PositionIsBeforeAnchor;
        n =
          n->PreviousSibling() ? n->PreviousSibling() : dom::TreeTraversal::PreviousPostOrder(*n, startBlock);
      }
      else
      {
        n = dom::TreeTraversal::PreviousPostOrder(*n, startBlock);
      }
    }

    return ShareRefPtr(node);
  }

  RefPtr<Node> FindEndOfParagraph(Node *startNode, Node *highestRoot, Node *stayInsideBlock, int32 &offset,
                                  Position::AnchorType &type,
                                  EditingBoundaryCrossingRule boundaryCrossingRule) noexcept
  {
    Node *node = startNode;
    Node *n = startNode;
    bool startNodeIsEditable = startNode->HasEditableStyle();
    while (n)
    {
      if (boundaryCrossingRule == EditingBoundaryCrossingRule::CannotCrossEditingBoundary
          && !Position::NodeIsUserSelectAll(n) && n->HasEditableStyle() != startNodeIsEditable)
      {
        break;
      }
      if (boundaryCrossingRule == EditingBoundaryCrossingRule::CanSkipOverEditingBoundary)
      {
        while (n && n->HasEditableStyle() != startNodeIsEditable)
        {
          n = dom::TreeQueries::Next(*n, stayInsideBlock);
        }
        if (!n || !dom::TreeQueries::IsDescendant(*n, highestRoot))
        {
          break;
        }
      }

      const auto *style = RenderedStyleOf(*n);
      if (!style)
      {
        n = dom::TreeQueries::Next(*n, stayInsideBlock);
        continue;
      }
      if (style->Visibility() != css::computed::Visibility::Visible)
      {
        n = dom::TreeQueries::Next(*n, stayInsideBlock);
        continue;
      }

      // FIXME: This is wrong when startNode is a block. We should return a position after the block.
      if (IsRenderedLineBreak(*n) || IsHTMLBRElement(*n) || IsBlock(*n))
      {
        break;
      }

      // FIXME: We avoid returning a position that can't take the caret.
      if (const auto *textNode = DynamicDowncast<Text>(*n); textNode && HasRenderedText(*textNode))
      {
        type = Position::AnchorType::PositionIsOffsetInAnchor;
        if (css::computed::PreservesNewlines(style->WhiteSpaceCollapse()))
        {
          const auto text = RenderedTextOf(*textNode).Characters;
          int32 o = n == startNode ? offset : 0;
          int32 length = static_cast<int32>(text.size());
          for (int32 i = o; i < length; ++i)
          {
            if (text[static_cast<size_t>(i)] == '\n')
            {
              offset = i;
              return ShareRefPtr(n);
            }
          }
        }
        node = n;
        offset = CaretMaxOffset(*n);
        n = dom::TreeQueries::Next(*n, stayInsideBlock);
      }
      else if (EditingIgnoresContent(*n) || IsRenderedTable(n))
      {
        node = n;
        type = Position::AnchorType::PositionIsAfterAnchor;
        n = dom::TreeTraversal::NextSkippingChildren(*n, stayInsideBlock);
      }
      else
      {
        n = dom::TreeQueries::Next(*n, stayInsideBlock);
      }
    }
    return ShareRefPtr(node);
  }

  namespace
  {
    KRYS_NODISCARD VisiblePosition PositionForParagraphNode(RefPtr<Node> &&node, int32 offset,
                                                            Position::AnchorType type) noexcept
    {
      if (auto *textNode = DynamicDowncast<Text>(node.get()))
      {
        return Position(ShareRefPtr(textNode), static_cast<uint32>(offset));
      }

      if (type == Position::AnchorType::PositionIsOffsetInAnchor)
      {
        return Position(krys::move(node), static_cast<uint32>(offset), type);
      }

      return Position(krys::move(node), type);
    }
  }

  VisiblePosition StartOfParagraph(const VisiblePosition &position,
                                   EditingBoundaryCrossingRule boundaryCrossingRule) noexcept
  {
    auto p = position.DeepEquivalent();
    auto *startNode = p.DeprecatedNode();

    if (!startNode)
    {
      return VisiblePosition();
    }

    if (IsRenderedAsNonInlineTableImageOrHR(startNode))
    {
      return PositionBeforeNode(startNode);
    }

    auto startBlock = EnclosingBlock(ShareRefPtr(startNode));

    auto highestRoot = HighestEditableRoot(p);
    int32 offset = p.DeprecatedEditingOffset();
    auto type = p.GetAnchorType();

    auto node = FindStartOfParagraph(startNode, highestRoot.get(), startBlock.get(), offset, type,
                                     boundaryCrossingRule);

    return PositionForParagraphNode(krys::move(node), offset, type);
  }

  VisiblePosition EndOfParagraph(const VisiblePosition &position,
                                 EditingBoundaryCrossingRule boundaryCrossingRule) noexcept
  {
    if (position.IsNull())
    {
      return VisiblePosition();
    }

    auto p = position.DeepEquivalent();
    auto *startNode = p.DeprecatedNode();

    if (IsRenderedAsNonInlineTableImageOrHR(startNode))
    {
      return PositionAfterNode(startNode);
    }

    auto stayInsideBlock = EnclosingBlock(ShareRefPtr(startNode));

    auto highestRoot = HighestEditableRoot(p);
    int32 offset = p.DeprecatedEditingOffset();
    auto type = p.GetAnchorType();

    auto node = FindEndOfParagraph(startNode, highestRoot.get(), stayInsideBlock.get(), offset, type,
                                   boundaryCrossingRule);

    return PositionForParagraphNode(krys::move(node), offset, type);
  }

  // FIXME: isStartOfParagraph(startOfNextParagraph(pos)) is not always true
  VisiblePosition StartOfNextParagraph(const VisiblePosition &visiblePosition) noexcept
  {
    VisiblePosition paragraphEnd(
      EndOfParagraph(visiblePosition, EditingBoundaryCrossingRule::CanSkipOverEditingBoundary));
    VisiblePosition afterParagraphEnd(
      paragraphEnd.Next(EditingBoundaryCrossingRule::CannotCrossEditingBoundary));
    // The position after the last position in the last cell of a table
    // is not the start of the next paragraph.
    if (IsFirstPositionAfterTable(afterParagraphEnd))
    {
      return afterParagraphEnd.Next(EditingBoundaryCrossingRule::CannotCrossEditingBoundary);
    }
    return afterParagraphEnd;
  }

  bool InSameParagraph(const VisiblePosition &a, const VisiblePosition &b,
                       EditingBoundaryCrossingRule boundaryCrossingRule) noexcept
  {
    return a.IsNotNull()
           && StartOfParagraph(a, boundaryCrossingRule) == StartOfParagraph(b, boundaryCrossingRule);
  }

  bool IsStartOfParagraph(const VisiblePosition &pos,
                          EditingBoundaryCrossingRule boundaryCrossingRule) noexcept
  {
    return pos.IsNotNull() && pos == StartOfParagraph(pos, boundaryCrossingRule);
  }

  bool IsEndOfParagraph(const VisiblePosition &pos, EditingBoundaryCrossingRule boundaryCrossingRule) noexcept
  {
    return pos.IsNotNull() && pos == EndOfParagraph(pos, boundaryCrossingRule);
  }

  bool IsBlankParagraph(const VisiblePosition &position) noexcept
  {
    return IsStartOfParagraph(position) && StartOfParagraph(position.Next()) != StartOfParagraph(position);
  }

  VisiblePosition PreviousParagraphPosition(const VisiblePosition &p, LayoutUnit x) noexcept
  {
    VisiblePosition pos = p;
    do
    {
      VisiblePosition n = PreviousLinePosition(pos, x);
      if (n.IsNull() || n == pos)
      {
        break;
      }
      pos = n;
    } while (InSameParagraph(p, pos));
    return pos;
  }

  VisiblePosition NextParagraphPosition(const VisiblePosition &p, LayoutUnit x) noexcept
  {
    VisiblePosition pos = p;
    do
    {
      VisiblePosition n = NextLinePosition(pos, x);
      if (n.IsNull() || n == pos)
      {
        break;
      }
      pos = n;
    } while (InSameParagraph(p, pos));
    return pos;
  }

  // ---------

  VisiblePosition StartOfBlock(const VisiblePosition &visiblePosition,
                               EditingBoundaryCrossingRule rule) noexcept
  {
    Position position = visiblePosition.DeepEquivalent();
    RefPtr<Element> startBlock;
    if (!position.GetContainerNode()
        || !(startBlock = EnclosingBlock(ShareRefPtr(position.GetContainerNode()), rule)))
    {
      return VisiblePosition();
    }
    return FirstPositionInNode(startBlock.get());
  }

  VisiblePosition EndOfBlock(const VisiblePosition &visiblePosition,
                             EditingBoundaryCrossingRule rule) noexcept
  {
    Position position = visiblePosition.DeepEquivalent();
    RefPtr<Element> endBlock;
    if (!position.GetContainerNode()
        || !(endBlock = EnclosingBlock(ShareRefPtr(position.GetContainerNode()), rule)))
    {
      return VisiblePosition();
    }
    return LastPositionInNode(endBlock.get());
  }

  bool InSameBlock(const VisiblePosition &a, const VisiblePosition &b) noexcept
  {
    return !a.IsNull()
           && EnclosingBlock(ShareRefPtr(a.DeepEquivalent().GetContainerNode()))
                == EnclosingBlock(ShareRefPtr(b.DeepEquivalent().GetContainerNode()));
  }

  bool IsStartOfBlock(const VisiblePosition &pos) noexcept
  {
    return pos.IsNotNull() && pos == StartOfBlock(pos, EditingBoundaryCrossingRule::CanCrossEditingBoundary);
  }

  bool IsEndOfBlock(const VisiblePosition &pos) noexcept
  {
    return pos.IsNotNull() && pos == EndOfBlock(pos, EditingBoundaryCrossingRule::CanCrossEditingBoundary);
  }

  // ---------

  VisiblePosition StartOfDocument(const Node *node) noexcept
  {
    if (!node || !node->NodeDocument().DocumentElement())
    {
      return VisiblePosition();
    }

    // The canonicalization of the position at (documentElement, 0) can turn the visible
    // position to null, even when there's a valid candidate to be had, because the root HTML element
    // is not content editable.  So we construct directly from the valid candidate.
    auto documentElement = node->NodeDocument().DocumentElement();
    Position firstCandidate = NextCandidate(CreateDeprecatedLegacyPosition(documentElement, 0));
    if (firstCandidate.IsNull())
    {
      return VisiblePosition();
    }
    return VisiblePosition(firstCandidate);
  }

  VisiblePosition StartOfDocument(const VisiblePosition &position) noexcept
  {
    return StartOfDocument(position.DeepEquivalent().DeprecatedNode());
  }

  VisiblePosition EndOfDocument(const Node *node) noexcept
  {
    if (!node || !node->NodeDocument().DocumentElement())
    {
      return VisiblePosition();
    }

    // (As above, in startOfDocument.)  The canonicalization can reject valid visible positions
    // when descending from the root element, so we construct the visible position directly from a
    // valid candidate.
    auto documentElement = node->NodeDocument().DocumentElement();
    Position lastPosition = CreateDeprecatedLegacyPosition(
      documentElement, static_cast<uint32>(dom::TreeQueries::CountChildNodes(*documentElement)));
    Position lastCandidate = PreviousCandidate(lastPosition);
    if (lastCandidate.IsNull())
    {
      return VisiblePosition();
    }
    return VisiblePosition(lastCandidate);
  }

  VisiblePosition EndOfDocument(const VisiblePosition &position) noexcept
  {
    return EndOfDocument(position.DeepEquivalent().DeprecatedNode());
  }

  bool IsStartOfDocument(const VisiblePosition &p) noexcept
  {
    return p.IsNotNull() && p.Previous(EditingBoundaryCrossingRule::CanCrossEditingBoundary).IsNull();
  }

  bool IsEndOfDocument(const VisiblePosition &p) noexcept
  {
    return p.IsNotNull() && p.Next(EditingBoundaryCrossingRule::CanCrossEditingBoundary).IsNull();
  }

  // ---------

  VisiblePosition StartOfEditableContent(const VisiblePosition &visiblePosition) noexcept
  {
    auto highestRoot = HighestEditableRoot(visiblePosition.DeepEquivalent());
    return highestRoot ? VisiblePosition(FirstPositionInNode(highestRoot.get())) : VisiblePosition {};
  }

  VisiblePosition EndOfEditableContent(const VisiblePosition &visiblePosition) noexcept
  {
    auto highestRoot = HighestEditableRoot(visiblePosition.DeepEquivalent());
    return highestRoot ? VisiblePosition(LastPositionInNode(highestRoot.get())) : VisiblePosition {};
  }

  bool IsEndOfEditableOrNonEditableContent(const VisiblePosition &p) noexcept
  {
    return p.IsNotNull() && p.Next().IsNull();
  }

  VisiblePosition LeftBoundaryOfLine(const VisiblePosition &position, text::TextDirection direction,
                                     bool *reachedBoundary) noexcept
  {
    return direction == text::TextDirection::LTR ? LogicalStartOfLine(position, reachedBoundary)
                                                 : LogicalEndOfLine(position, reachedBoundary);
  }

  VisiblePosition RightBoundaryOfLine(const VisiblePosition &position, text::TextDirection direction,
                                      bool *reachedBoundary) noexcept
  {
    return direction == text::TextDirection::LTR ? LogicalEndOfLine(position, reachedBoundary)
                                                 : LogicalStartOfLine(position, reachedBoundary);
  }
}
