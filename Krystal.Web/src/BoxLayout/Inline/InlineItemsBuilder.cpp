/*
 * Copyright (C) 2021-2023 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/BoxLayout/Inline/InlineItemsBuilder.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Strings/CodePointIterator.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Strings/Unicode.hpp"
#include "Krystal.Text/Bidi.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineSoftLineBreakItem.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineTextItem.hpp"
#include "Krystal.Web/BoxLayout/Inline/Text/TextBreakingPositionCache.hpp"
#include "Krystal.Web/BoxLayout/Inline/Text/TextUtil.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/WritingModes/Computed/UnicodeBidi.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include "Krystal.Web/Text/TextSpacing.hpp"

namespace krys::web::layout
{
  namespace
  {
    struct WhitespaceContent
    {
      size_t Length {0};
      bool IsWordSeparator {true};
    };

    // The white space characters are ASCII, so this walks bytes.
    KRYS_NODISCARD Maybe<WhitespaceContent>
      MoveToNextNonWhitespacePosition(utf8_stringview characters, size_t startPosition, bool preserveNewline,
                                      bool preserveTab, bool stopAtWordSeparatorBoundary) noexcept
    {
      auto hasWordSeparatorCharacter = false;
      auto isWordSeparatorCharacter = false;
      auto isWhitespaceCharacter = [&](char8 character)
      {
        // white space processing in CSS affects only the document white space characters: spaces (U+0020),
        // tabs (U+0009), and segment breaks.
        auto isTreatedAsSpaceCharacter = character == u8' ' || (character == u8'\n' && !preserveNewline)
                                         || (character == u8'\t' && !preserveTab);
        isWordSeparatorCharacter = isTreatedAsSpaceCharacter;
        hasWordSeparatorCharacter = hasWordSeparatorCharacter || isWordSeparatorCharacter;
        return isTreatedAsSpaceCharacter || character == u8'\t';
      };
      auto nextNonWhiteSpacePosition = startPosition;
      while (nextNonWhiteSpacePosition < characters.size()
             && isWhitespaceCharacter(characters[nextNonWhiteSpacePosition]))
      {
        if (stopAtWordSeparatorBoundary && hasWordSeparatorCharacter && !isWordSeparatorCharacter)
          KRYS_UNLIKELY
        {
          break;
        }
        ++nextNonWhiteSpacePosition;
      }
      if (nextNonWhiteSpacePosition == startPosition)
      {
        return null;
      }
      return WhitespaceContent {nextNonWhiteSpacePosition - startPosition, hasWordSeparatorCharacter};
    }

    KRYS_NODISCARD uint32 MoveToNextBreakablePosition(
      uint32 startPosition, text::CachedLineBreakIteratorFactory &lineBreakIteratorFactory,
      const css::ComputedStyle &style) noexcept
    {
      auto textLength = static_cast<uint32>(lineBreakIteratorFactory.StringView().length());
      auto startPositionForNextBreakablePosition = startPosition;
      while (startPositionForNextBreakablePosition < textLength)
      {
        auto nextBreakablePosition = TextUtil::FindNextBreakablePosition(
          lineBreakIteratorFactory, startPositionForNextBreakablePosition, style);
        // Oftentimes the next breakable position comes back as the start position (most notably hyphens).
        if (nextBreakablePosition != startPosition)
        {
          return nextBreakablePosition - startPosition;
        }
        auto text = lineBreakIteratorFactory.StringView();
        startPositionForNextBreakablePosition +=
          text::DecodeUTF8(Span<const char8>(text.data() + startPositionForNextBreakablePosition,
                                             text.size() - startPositionForNextBreakablePosition))
            .Length;
      }
      return textLength - startPosition;
    }

    /// @brief Whether the text before @p endPosition ends with a soft hyphen (two bytes in UTF-8).
    KRYS_NODISCARD bool EndsWithSoftHyphen(utf8_stringview text, size_t endPosition) noexcept
    {
      static_assert(text::SoftHyphen == 0x00AD);
      return endPosition >= 2 && text[endPosition - 2] == char8 {0xC2}
             && text[endPosition - 1] == char8 {0xAD};
    }

    KRYS_NODISCARD inline bool IsTextOrLineBreak(const Box &layoutBox) noexcept
    {
      return layoutBox.IsInFlow()
             && (layoutBox.IsInlineTextBox()
                 || (layoutBox.IsLineBreakBox() && !layoutBox.IsWordBreakOpportunity()));
    }

    KRYS_NODISCARD bool RequiresVisualReordering(const Box &layoutBox) noexcept
    {
      if (auto *inlineTextBox = DynamicDowncast<InlineTextBox>(layoutBox))
      {
        return inlineTextBox->HasStrongDirectionalityContent();
      }
      if (layoutBox.IsInlineBox() && layoutBox.IsInFlow())
      {
        auto &style = layoutBox.Style();
        return style.GetWritingMode().IsBidiRTL()
               || style.UnicodeBidi() != css::computed::UnicodeBidi::Normal;
      }
      return false;
    }

    void ReplaceNonPreservedNewLineAndTabCharactersAndAppend(utf8_stringview textContent,
                                                             StringBuilder &paragraphContentBuilder) noexcept
    {
      // ubidi prefers non-preserved new lines/tabs as space characters.
      auto contentLength = textContent.length();
      size_t nonReplacedContentStartPosition = 0;
      // New lines and tabs are ASCII, so they can't be part of a longer UTF-8 sequence.
      for (size_t position = 0; position < contentLength; ++position)
      {
        auto isNewLineOrTabCharacter = textContent[position] == u8'\n' || textContent[position] == u8'\t';
        if (!isNewLineOrTabCharacter)
        {
          continue;
        }

        if (nonReplacedContentStartPosition < position)
        {
          paragraphContentBuilder.AppendSubstring(textContent, nonReplacedContentStartPosition,
                                                  position - nonReplacedContentStartPosition);
        }
        paragraphContentBuilder.Append(text::Space);
        nonReplacedContentStartPosition = position + 1;
      }
      if (nonReplacedContentStartPosition < contentLength)
      {
        paragraphContentBuilder.AppendSubstring(textContent, nonReplacedContentStartPosition,
                                                contentLength - nonReplacedContentStartPosition);
      }
    }

    struct BidiContext
    {
      css::computed::UnicodeBidi UnicodeBidi;
      bool IsLeftToRightDirection {false};
      bool IsBlockLevel {false};
    };

    using BidiContextStack = List<BidiContext>;

    enum class EnterExitType : uint8
    {
      EnteringBlock,
      ExitingBlock,
      EnteringInlineBox,
      ExitingInlineBox,
    };

    inline void HandleEnterExitBidiContext(StringBuilder &paragraphContentBuilder,
                                           css::computed::UnicodeBidi unicodeBidi, bool isLTR,
                                           EnterExitType enterExitType,
                                           BidiContextStack &bidiContextStack) noexcept
    {
      if (enterExitType == EnterExitType::ExitingInlineBox && bidiContextStack.size() == 1)
      {
        // Refuse to pop the initial block entry off of the stack. It indicates unbalanced InlineBoxStart/End
        // pairs.
        krys_debug_assert(false);
        return;
      }

      auto isEnteringBidi =
        enterExitType == EnterExitType::EnteringBlock || enterExitType == EnterExitType::EnteringInlineBox;
      switch (unicodeBidi)
      {
        case css::computed::UnicodeBidi::Normal:
          // The box does not open an additional level of embedding with respect to the bidirectional
          // algorithm. For inline boxes, implicit reordering works across box boundaries.
          break;
        case css::computed::UnicodeBidi::Embed:
          // Isolate and embed values are enforced by default and redundant on the block level boxes.
          if (enterExitType == EnterExitType::EnteringBlock)
          {
            break;
          }
          paragraphContentBuilder.Append(isEnteringBidi
                                           ? (isLTR ? text::LeftToRightEmbed : text::RightToLeftEmbed)
                                           : text::PopDirectionalFormatting);
          break;
        case css::computed::UnicodeBidi::Override:
          paragraphContentBuilder.Append(isEnteringBidi
                                           ? (isLTR ? text::LeftToRightOverride : text::RightToLeftOverride)
                                           : text::PopDirectionalFormatting);
          break;
        case css::computed::UnicodeBidi::Isolate:
          // Isolate and embed values are enforced by default and redundant on the block level boxes.
          if (enterExitType == EnterExitType::EnteringBlock)
          {
            break;
          }
          paragraphContentBuilder.Append(isEnteringBidi
                                           ? (isLTR ? text::LeftToRightIsolate : text::RightToLeftIsolate)
                                           : text::PopDirectionalIsolate);
          break;
        case css::computed::UnicodeBidi::Plaintext:
          paragraphContentBuilder.Append(isEnteringBidi ? text::FirstStrongIsolate
                                                        : text::PopDirectionalIsolate);
          break;
        case css::computed::UnicodeBidi::IsolateOverride:
          if (isEnteringBidi)
          {
            paragraphContentBuilder.Append(text::FirstStrongIsolate);
            paragraphContentBuilder.Append(isLTR ? text::LeftToRightOverride : text::RightToLeftOverride);
          }
          else
          {
            paragraphContentBuilder.Append(text::PopDirectionalFormatting);
            paragraphContentBuilder.Append(text::PopDirectionalIsolate);
          }
          break;
        default: krys_debug_assert(false);
      }

      if (isEnteringBidi)
      {
        bidiContextStack.push_back({unicodeBidi, isLTR, enterExitType == EnterExitType::EnteringBlock});
      }
      else
      {
        bidiContextStack.pop_back();
      }
    }

    inline void UnwindBidiContextStack(StringBuilder &paragraphContentBuilder,
                                       BidiContextStack &bidiContextStack,
                                       const BidiContextStack &copyOfBidiStack,
                                       size_t &blockLevelBidiContextIndex) noexcept
    {
      if (bidiContextStack.empty())
      {
        krys_debug_assert(false);
        return;
      }
      // Unwind all the way up to the block entry.
      size_t unwindingIndex = bidiContextStack.size() - 1;
      while (unwindingIndex && !copyOfBidiStack[unwindingIndex].IsBlockLevel)
      {
        HandleEnterExitBidiContext(paragraphContentBuilder, copyOfBidiStack[unwindingIndex].UnicodeBidi,
                                   copyOfBidiStack[unwindingIndex].IsLeftToRightDirection,
                                   EnterExitType::ExitingInlineBox, bidiContextStack);
        --unwindingIndex;
      }
      blockLevelBidiContextIndex = unwindingIndex;
      // and unwind the block entries as well.
      do
      {
        krys_debug_assert(copyOfBidiStack[unwindingIndex].IsBlockLevel);
        HandleEnterExitBidiContext(paragraphContentBuilder, copyOfBidiStack[unwindingIndex].UnicodeBidi,
                                   copyOfBidiStack[unwindingIndex].IsLeftToRightDirection,
                                   EnterExitType::ExitingBlock, bidiContextStack);
      } while (unwindingIndex--);
    }

    inline void RewindBidiContextStack(StringBuilder &paragraphContentBuilder,
                                       BidiContextStack &bidiContextStack,
                                       const BidiContextStack &copyOfBidiStack,
                                       size_t blockLevelBidiContextIndex) noexcept
    {
      if (copyOfBidiStack.empty())
      {
        krys_debug_assert(false);
        return;
      }

      for (size_t blockLevelIndex = 0; blockLevelIndex <= blockLevelBidiContextIndex; ++blockLevelIndex)
      {
        HandleEnterExitBidiContext(paragraphContentBuilder, copyOfBidiStack[blockLevelIndex].UnicodeBidi,
                                   copyOfBidiStack[blockLevelIndex].IsLeftToRightDirection,
                                   EnterExitType::EnteringBlock, bidiContextStack);
      }

      for (size_t inlineLevelIndex = blockLevelBidiContextIndex + 1;
           inlineLevelIndex < copyOfBidiStack.size(); ++inlineLevelIndex)
      {
        HandleEnterExitBidiContext(paragraphContentBuilder, copyOfBidiStack[inlineLevelIndex].UnicodeBidi,
                                   copyOfBidiStack[inlineLevelIndex].IsLeftToRightDirection,
                                   EnterExitType::EnteringInlineBox, bidiContextStack);
      }
    }

    using InlineItemOffsetList = List<Maybe<size_t>>;

    /// @param inlineItemOffsetList Given the offset of the item that starts the paragraph, if there is one.
    inline void HandleBidiParagraphStart(StringBuilder &paragraphContentBuilder,
                                         InlineItemOffsetList *inlineItemOffsetList,
                                         BidiContextStack &bidiContextStack) noexcept
    {
      // Bidi handling requires us to close all the nested bidi contexts at the end of the line triggered by
      // forced line breaks and re-open it for the content on the next line (i.e. paragraph handling).
      auto copyOfBidiStack = bidiContextStack;

      size_t blockLevelBidiContextIndex = 0;
      UnwindBidiContextStack(paragraphContentBuilder, bidiContextStack, copyOfBidiStack,
                             blockLevelBidiContextIndex);

      if (inlineItemOffsetList)
      {
        inlineItemOffsetList->emplace_back(paragraphContentBuilder.Length());
      }
      paragraphContentBuilder.Append(text::NewlineCharacter);

      RewindBidiContextStack(paragraphContentBuilder, bidiContextStack, copyOfBidiStack,
                             blockLevelBidiContextIndex);
    }

    /// @param textChunkStarts Where SVG's text chunks start, each of which is reordered by itself.
    inline void BuildBidiParagraph(const css::ComputedStyle &rootStyle, const InlineItemList &inlineItemList,
                                   const TextChunkStarts &textChunkStarts,
                                   StringBuilder &paragraphContentBuilder,
                                   InlineItemOffsetList &inlineItemOffsetList) noexcept
    {
      auto bidiContextStack = BidiContextStack {};
      HandleEnterExitBidiContext(paragraphContentBuilder, rootStyle.UnicodeBidi(),
                                 rootStyle.GetWritingMode().IsBidiLTR(), EnterExitType::EnteringBlock,
                                 bidiContextStack);

      const Box *lastInlineTextBox = nullptr;
      size_t inlineTextBoxOffset = 0;
      for (size_t index = 0; index < inlineItemList.size(); ++index)
      {
        auto &inlineItem = inlineItemList[index];
        auto &layoutBox = inlineItem.LayoutBox();

        if (inlineItem.IsText() || inlineItem.IsSoftLineBreak())
        {
          auto *inlineTextBox = DynamicDowncast<InlineTextBox>(layoutBox);
          auto hasTextChunkStart = textChunkStarts.contains(inlineTextBox);
          auto mayAppendTextContentAsOneEntry =
            inlineTextBox && !TextUtil::ShouldPreserveNewline(*inlineTextBox) && !hasTextChunkStart;
          if (mayAppendTextContentAsOneEntry)
          {
            // Append the entire InlineTextBox content and keep track of individual inline item positions as
            // we process them.
            if (lastInlineTextBox != &layoutBox)
            {
              inlineTextBoxOffset = paragraphContentBuilder.Length();
              ReplaceNonPreservedNewLineAndTabCharactersAndAppend(inlineTextBox->Content(),
                                                                  paragraphContentBuilder);
              lastInlineTextBox = &layoutBox;
            }
            auto *inlineTextItem = DynamicDowncast<InlineTextItem>(inlineItem);
            inlineItemOffsetList.emplace_back(
              inlineTextBoxOffset
              + (inlineTextItem ? inlineTextItem->Start()
                                : Downcast<InlineSoftLineBreakItem>(inlineItem).Position()));
          }
          else if (auto *inlineTextItem = DynamicDowncast<InlineTextItem>(inlineItem))
          {
            if (hasTextChunkStart && inlineTextItem->StartsTextChunk() && !paragraphContentBuilder.IsEmpty())
            {
              HandleBidiParagraphStart(paragraphContentBuilder, nullptr, bidiContextStack);
            }
            inlineItemOffsetList.emplace_back(paragraphContentBuilder.Length());
            if (TextUtil::ShouldPreserveNewline(*inlineTextBox))
            {
              paragraphContentBuilder.Append(inlineTextItem->Content());
            }
            else
            {
              ReplaceNonPreservedNewLineAndTabCharactersAndAppend(inlineTextItem->Content(),
                                                                  paragraphContentBuilder);
            }
          }
          else if (Is<InlineSoftLineBreakItem>(inlineItem))
          {
            HandleBidiParagraphStart(paragraphContentBuilder, &inlineItemOffsetList, bidiContextStack);
          }
          else
          {
            krys_debug_assert(false);
          }
        }
        else if (inlineItem.IsAtomicInlineBox())
        {
          inlineItemOffsetList.emplace_back(paragraphContentBuilder.Length());
          paragraphContentBuilder.Append(text::ObjectReplacementCharacter);
        }
        else if (inlineItem.IsInlineBoxStartOrEnd())
        {
          // https://drafts.csswg.org/css-writing-modes/#unicode-bidi
          auto &style = inlineItem.Style();
          auto initiatesControlCharacter = style.UnicodeBidi() != css::computed::UnicodeBidi::Normal;
          if (!initiatesControlCharacter)
          {
            // Opaque items do not have position in the bidi paragraph. They inherit their bidi level from the
            // next inline item.
            inlineItemOffsetList.emplace_back();
            continue;
          }
          inlineItemOffsetList.emplace_back(paragraphContentBuilder.Length());
          auto isEnteringBidi = inlineItem.IsInlineBoxStart();
          HandleEnterExitBidiContext(
            paragraphContentBuilder, style.UnicodeBidi(), style.GetWritingMode().IsBidiLTR(),
            isEnteringBidi ? EnterExitType::EnteringInlineBox : EnterExitType::ExitingInlineBox,
            bidiContextStack);
        }
        // NOLINTBEGIN(bugprone-branch-clone): one branch per kind of item.
        else if (inlineItem.IsHardLineBreak())
        {
          HandleBidiParagraphStart(paragraphContentBuilder, &inlineItemOffsetList, bidiContextStack);
        }
        else if (inlineItem.IsWordBreakOpportunity())
        {
          // Soft wrap opportunity markers are opaque to bidi.
          inlineItemOffsetList.emplace_back();
        }
        else if (inlineItem.IsFloat())
        {
          // Floats are not part of the inline content which make them opaque to bidi.
          inlineItemOffsetList.emplace_back();
        }
        else if (inlineItem.IsOpaque())
        {
          if (inlineItem.LayoutBox().IsOutOfFlowPositioned())
          {
            // Out of flow boxes participate in inflow layout as if they were static positioned.
            inlineItemOffsetList.emplace_back(paragraphContentBuilder.Length());
            paragraphContentBuilder.Append(text::ObjectReplacementCharacter);
          }
          else
          {
            // truly opaque items are also opaque to bidi.
            inlineItemOffsetList.emplace_back();
          }
        }
        else if (inlineItem.IsBlock())
        {
          HandleBidiParagraphStart(paragraphContentBuilder, &inlineItemOffsetList, bidiContextStack);
        }
        else
        {
          krys_debug_assert(false);
        }
        // NOLINTEND(bugprone-branch-clone)
      }
    }

    KRYS_NODISCARD inline bool CanCacheMeasuredWidthOnInlineTextItem(const InlineTextBox &inlineTextBox,
                                                                     bool isWhitespace) noexcept
    {
      // Do not cache when:
      // 1. first-line style's unique font properties may produce non-matching width values.
      // 2. position dependent content is present (preserved tab character atm).
      if (&inlineTextBox.Style() != &inlineTextBox.FirstLineStyle()
          && !inlineTextBox.Style().FontCascadeEqual(inlineTextBox.FirstLineStyle()))
      {
        return false;
      }
      if (!isWhitespace || !TextUtil::ShouldPreserveSpacesAndTabs(inlineTextBox))
      {
        return true;
      }
      return !inlineTextBox.HasPositionDependentContentWidth();
    }

    void HandleTextSpacing(text_spacing::SpacingState &spacingState,
                           TrimmableTextSpacings &trimmableTextSpacings, const InlineTextItem &inlineTextItem,
                           size_t inlineItemIndex) noexcept
    {
      auto autospace = inlineTextItem.Style().TextAutospace();
      if (!autospace.IsNoAutospace())
      {
        // We need to store information about spacing added between inline text items since it needs to be
        // trimmed during line breaking if the consecutive items are placed on different lines
        auto content = inlineTextItem.Content();
        auto characterClass = text_spacing::GetCharacterClass(text::CodePointAt(content, 0));
        if (autospace.ShouldApplySpacing(spacingState.LastCharacterClassFromPreviousRun, characterClass))
        {
          trimmableTextSpacings.try_emplace(
            inlineItemIndex,
            TextAutospace::TextAutospaceSize(*inlineTextItem.Style().GetFontCascade().PrimaryFont()));
        }

        auto lastCharacterFromPreviousRun = TextUtil::LastBaseCharacterFromText(content);
        spacingState.LastCharacterClassFromPreviousRun =
          text_spacing::GetCharacterClass(lastCharacterFromPreviousRun);
      }
      else
      {
        spacingState.LastCharacterClassFromPreviousRun = text_spacing::CharacterClass::Undefined;
      }
    }
  }

  InlineItemsBuilder::InlineItemsBuilder(InlineContentCache &inlineContentCache, const ElementBox &root,
                                         bool isForFirstLine) noexcept
      : _inlineContentCache(inlineContentCache), _root(root),
        _hasTextAutospace(!root.Style().TextAutospace().IsNoAutospace()), _isForFirstLine(isForFirstLine)
  {
  }

  void InlineItemsBuilder::Build(InlineItemPosition startPosition) noexcept
  {
    InlineItemList inlineItemList;
    CollectInlineItems(inlineItemList, startPosition);

    if (Root().GetWritingMode().IsBidiRTL() || ContentRequiresVisualReordering())
    {
      // FIXME: Add support for partial, yet paragraph level bidi content handling.
      BreakAndComputeBidiLevels(inlineItemList);
    }

    auto &inlineItemCache = GetInlineContentCache().GetInlineItems();
    auto contentAttributes = ComputeContentAttributesAndInlineTextItemWidths(inlineItemList, startPosition,
                                                                             inlineItemCache.Content());
    auto adjustInlineContentCacheWithNewInlineItems = [&]
    {
      krys_debug_assert(!startPosition || startPosition.Index < inlineItemCache.Content().size());
      auto isPopulatedFromCache = _textContentPopulatedFromCache && *_textContentPopulatedFromCache
                                    ? InlineContentCache::InlineItems::IsPopulatedFromCache::Yes
                                    : InlineContentCache::InlineItems::IsPopulatedFromCache::No;
      if (!startPosition || startPosition.Index >= inlineItemCache.Content().size())
      {
        return inlineItemCache.Set(krys::move(inlineItemList), contentAttributes, isPopulatedFromCache);
      }
      inlineItemCache.Replace(startPosition.Index, krys::move(inlineItemList), contentAttributes,
                              isPopulatedFromCache);
    };
    adjustInlineContentCacheWithNewInlineItems();

#if KRYS_DEBUG
    // Check if we've got matching inline box start/end pairs and unique inline level items (non-text,
    // non-inline box items).
    size_t inlineBoxStart = 0;
    size_t inlineBoxEnd = 0;
    auto inlineLevelItems = HashSet<const Box *> {};
    for (auto &inlineItem : GetInlineContentCache().GetInlineItems().Content())
    {
      if (inlineItem.IsInlineBoxStart())
      {
        ++inlineBoxStart;
      }
      else if (inlineItem.IsInlineBoxEnd())
      {
        ++inlineBoxEnd;
      }
      else
      {
        auto hasToBeUniqueLayoutBox =
          inlineItem.IsAtomicInlineBox() || inlineItem.IsFloat() || inlineItem.IsHardLineBreak();
        if (hasToBeUniqueLayoutBox)
        {
          krys_debug_assert(inlineLevelItems.insert(&inlineItem.LayoutBox()).second);
        }
      }
    }
    krys_debug_assert(inlineBoxStart == inlineBoxEnd);
#endif
  }

  void InlineItemsBuilder::BuildPart(const Box &first, size_t offset, const Box *end,
                                     size_t endOffset) noexcept
  {
    InlineItemList items;
    for (const auto *box = &first; box; box = box->NextSibling())
    {
      if (box == end && !endOffset)
      {
        break;
      }
      if (const auto *text = DynamicDowncast<InlineTextBox>(*box))
      {
        _textEnd = box == end ? Maybe(endOffset) : null;
        HandleTextContent(*text, items, box == &first ? offset : 0);
        _textEnd = null;
      }
      else
      {
        HandleInlineLevelBox(*box, items);
      }
      if (box == end)
      {
        break;
      }
    }
    const auto attributes = ComputeContentAttributesAndInlineTextItemWidths(items, {}, {});
    GetInlineContentCache().GetInlineItems().Set(krys::move(items), attributes,
                                                 InlineContentCache::InlineItems::IsPopulatedFromCache::No);
  }

  void InlineItemsBuilder::ComputeInlineBoxBoundaryTextSpacings(const InlineItemList &inlineItemList) noexcept
  {
    krys_debug_assert(_hasTextAutospace);
    char32 lastCharacterFromPreviousRun = 0;
    size_t lastCharacterDepth = 0;
    size_t currentCharacterDepth = 0;
    InlineBoxBoundaryTextSpacings spacings;
    List<size_t> inlineBoxStartIndexesOnInlineItemsList;
    bool processInlineBoxBoundary = false;
    for (size_t inlineItemIndex = 0; inlineItemIndex < inlineItemList.size(); ++inlineItemIndex)
    {
      auto &inlineItem = inlineItemList[inlineItemIndex];
      if (inlineItem.IsInlineBoxStart())
      {
        inlineBoxStartIndexesOnInlineItemsList.push_back(inlineItemIndex);
        ++currentCharacterDepth;
        continue;
      }
      if (inlineItem.IsInlineBoxEnd())
      {
        if (!currentCharacterDepth--)
        {
          krys_debug_assert(false);
          // Skip unbalanced inline box start/end pairs.
          processInlineBoxBoundary = false;
          currentCharacterDepth = 0;
          continue;
        }
        processInlineBoxBoundary = true;
        continue;
      }
      auto *inlineTextItem = DynamicDowncast<InlineTextItem>(inlineItem);
      if (!inlineTextItem)
      {
        continue;
      }

      auto content = inlineTextItem->Content();
      if (!processInlineBoxBoundary || !lastCharacterFromPreviousRun)
      {
        lastCharacterFromPreviousRun = TextUtil::LastBaseCharacterFromText(content);
        lastCharacterDepth = currentCharacterDepth;
        processInlineBoxBoundary = false;
        continue;
      }

      size_t boundaryDepth = std::min(currentCharacterDepth, lastCharacterDepth);
      size_t inlineBoxStartOnBoundaryIndex =
        inlineBoxStartIndexesOnInlineItemsList.size() - 1 - (currentCharacterDepth - boundaryDepth);
      size_t boundaryIndex = inlineBoxStartIndexesOnInlineItemsList[inlineBoxStartOnBoundaryIndex];
      const css::ComputedStyle &boundaryOwnerStyle =
        inlineItemList[boundaryIndex].LayoutBox().Parent().Style();
      auto boundaryTextAutospace = boundaryOwnerStyle.TextAutospace();
      if (!boundaryTextAutospace.IsNoAutospace() && !content.empty()
          && boundaryTextAutospace.ShouldApplySpacing(text::CodePointAt(content, 0),
                                                      lastCharacterFromPreviousRun))
      {
        spacings.try_emplace(boundaryIndex, TextAutospace::TextAutospaceSize(
                                              *boundaryOwnerStyle.GetFontCascade().PrimaryFont()));
      }

      lastCharacterFromPreviousRun = TextUtil::LastBaseCharacterFromText(content);
      lastCharacterDepth = currentCharacterDepth;
      processInlineBoxBoundary = false;
    }
    if (!spacings.empty())
    {
      GetInlineContentCache().SetInlineBoxBoundaryTextSpacings(krys::move(spacings));
    }
  }

  InlineItemsBuilder::LayoutQueue
    InlineItemsBuilder::TraverseUntilDamaged(const Box &firstDamagedLayoutBox) noexcept
  {
    LayoutQueue queue;

    auto appendAndCheckForDamage = [&](const Box &layoutBox)
    {
      queue.push_back(&layoutBox);
      _contentRequiresVisualReordering =
        _contentRequiresVisualReordering || RequiresVisualReordering(layoutBox);
      return &layoutBox == &firstDamagedLayoutBox;
    };

    if (appendAndCheckForDamage(*Root().FirstChild()))
    {
      return queue;
    }

    while (!queue.empty())
    {
      while (true)
      {
        auto *layoutBox = queue.back();
        auto isInlineBoxWithInlineContent = layoutBox->IsInlineBox() && !layoutBox->IsInlineTextBox()
                                            && !layoutBox->IsLineBreakBox()
                                            && !layoutBox->IsOutOfFlowPositioned();
        if (!isInlineBoxWithInlineContent)
        {
          break;
        }
        auto *firstChild = Downcast<ElementBox>(*layoutBox).FirstChild();
        if (!firstChild)
        {
          break;
        }
        if (appendAndCheckForDamage(*firstChild))
        {
          return queue;
        }
      }

      while (!queue.empty())
      {
        auto *last = queue.back();
        queue.pop_back();
        if (auto *nextSibling = last->NextSibling())
        {
          if (appendAndCheckForDamage(*nextSibling))
          {
            return queue;
          }
          break;
        }
      }
    }
    // How did we miss the damaged box?
    krys_debug_assert(false);
    queue.push_back(Root().FirstChild());
    return queue;
  }

  InlineItemsBuilder::LayoutQueue
    InlineItemsBuilder::InitializeLayoutQueue(InlineItemPosition startPosition) noexcept
  {
    auto &root = Root();
    if (!root.FirstChild())
    {
      // There should always be at least one inflow child in this inline formatting context.
      krys_debug_assert(false);
      return {};
    }

    if (!startPosition)
    {
      return {root.FirstChild()};
    }

    // For partial layout we need to build the layout queue up to the point where the new content is in order
    // to be able to produce non-content type of trailing inline items.
    // e.g <div><span<span>text</span></span> produces
    // [inline box start][inline box start][text][inline box end][inline box end]
    // and inserting new content after text
    // <div><span><span>text more_text</span></span> should produce
    // [inline box start][inline box start][text][ ][more_text][inline box end][inline box end]
    // where we start processing the content at the new layout box and continue with whatever we have on the
    // stack (layout queue).
    auto &existingInlineItems = GetInlineContentCache().GetInlineItems().Content();
    if (startPosition.Index >= existingInlineItems.size())
    {
      krys_debug_assert(false);
      return {root.FirstChild()};
    }

    auto &firstDamagedLayoutBox = existingInlineItems[startPosition.Index].LayoutBox();
    return TraverseUntilDamaged(firstDamagedLayoutBox);
  }

  void InlineItemsBuilder::CollectInlineItems(InlineItemList &inlineItemList,
                                              InlineItemPosition startPosition) noexcept
  {
    // Traverse the tree and create inline items out of inline boxes and leaf nodes. This essentially turns
    // the tree inline structure into a flat one. <span>text<span></span><img></span> ->
    // [InlineBoxStart][InlineLevelBox][InlineBoxStart][InlineBoxEnd][InlineLevelBox][InlineBoxEnd]
    auto layoutQueue = InitializeLayoutQueue(startPosition);
    auto &inlineItemCache = GetInlineContentCache().GetInlineItems();

    auto partialContentOffset = [&](const InlineTextBox &inlineTextBox) -> Maybe<size_t>
    {
      if (!startPosition)
      {
        return {};
      }
      auto &currentInlineItems = inlineItemCache.Content();
      if (startPosition.Index >= currentInlineItems.size())
      {
        krys_debug_assert(false);
        return {};
      }
      auto &damagedInlineItem = currentInlineItems[startPosition.Index];
      if (&inlineTextBox != &damagedInlineItem.LayoutBox())
      {
        return {};
      }
      if (auto *inlineTextItem = DynamicDowncast<InlineTextItem>(damagedInlineItem))
      {
        return inlineTextItem->Start();
      }
      if (auto *inlineSoftLineBreakItem = DynamicDowncast<InlineSoftLineBreakItem>(damagedInlineItem))
      {
        return inlineSoftLineBreakItem->Position();
      }
      krys_debug_assert(false);
      return {};
    };

    while (!layoutQueue.empty())
    {
      while (true)
      {
        auto *layoutBox = layoutQueue.back();
        auto isInlineBoxWithInlineContent = layoutBox->IsInlineBox() && !layoutBox->IsInlineTextBox()
                                            && !layoutBox->IsLineBreakBox()
                                            && !layoutBox->IsOutOfFlowPositioned();
        if (!isInlineBoxWithInlineContent)
        {
          break;
        }
        // This is the start of an inline box (e.g. <span>).
        HandleInlineBoxStart(*layoutBox, inlineItemList);
        auto &inlineBox = Downcast<ElementBox>(*layoutBox);
        if (!inlineBox.HasChild())
        {
          break;
        }
        layoutQueue.push_back(inlineBox.FirstChild());
      }

      while (!layoutQueue.empty())
      {
        auto *layoutBox = layoutQueue.back();
        layoutQueue.pop_back();
        if (layoutBox->IsOutOfFlowPositioned())
        {
          inlineItemList.emplace_back(*layoutBox, InlineItem::Type::Opaque);
        }
        else if (auto *inlineTextBox = DynamicDowncast<InlineTextBox>(*layoutBox))
        {
          const auto *firstLineText = _isForFirstLine ? inlineTextBox->FirstLineText() : nullptr;
          HandleTextContent(firstLineText ? *firstLineText : *inlineTextBox, inlineItemList,
                            partialContentOffset(*inlineTextBox));
        }
        else if (layoutBox->IsAtomicInlineBox() || layoutBox->IsLineBreakBox())
        {
          HandleInlineLevelBox(*layoutBox, inlineItemList);
        }
        else if (layoutBox->IsInlineBox())
        {
          HandleInlineBoxEnd(*layoutBox, inlineItemList);
        }
        else if (layoutBox->IsFloatingPositioned())
        {
          inlineItemList.emplace_back(*layoutBox, InlineItem::Type::Float);
        }
        else if (layoutBox->IsBlockLevelBox())
        {
          inlineItemList.emplace_back(*layoutBox, InlineItem::Type::Block);
        }
        else
        {
          krys_debug_assert(false);
        }

        if (auto *nextSibling = layoutBox->NextSibling())
        {
          layoutQueue.push_back(nextSibling);
          break;
        }
      }
    }
  }

  void InlineItemsBuilder::BreakAndComputeBidiLevels(InlineItemList &inlineItemList) noexcept
  {
    krys_debug_assert(!inlineItemList.empty());

    StringBuilder paragraphContentBuilder;
    InlineItemOffsetList inlineItemOffsets;
    inlineItemOffsets.reserve(inlineItemList.size());
    BuildBidiParagraph(Root().Style(), inlineItemList, GetInlineContentCache().GetTextChunkStarts(),
                       paragraphContentBuilder, inlineItemOffsets);
    if (paragraphContentBuilder.IsEmpty())
    {
      // Style may trigger visual reordering even on a completely empty content.
      // e.g. <div><span style="direction:rtl"></span></div>
      // Let's not try to do bidi handling when there's no content to reorder.
      return;
    }
    auto mayNotUseBlockDirection = Root().Style().UnicodeBidi() == css::computed::UnicodeBidi::Plaintext;
    if (!ContentRequiresVisualReordering() && mayNotUseBlockDirection
        && TextUtil::DirectionForTextContent(paragraphContentBuilder.View()) == text::TextDirection::LTR)
    {
      // UnicodeBidi::Plaintext makes directionality calculated without taking parent direction property into
      // account.
      return;
    }
    krys_debug_assert(inlineItemOffsets.size() == inlineItemList.size());
    // Resolve the paragraph's bidi level runs, then set each run's level on its inline items, splitting them
    // at run boundaries as needed.
    text::BidiLevel rootBidiLevel = text::DefaultLeftToRightBidiLevel;
    bool useHeuristicBaseDirection = Root().Style().UnicodeBidi() == css::computed::UnicodeBidi::Plaintext;
    if (!useHeuristicBaseDirection)
    {
      rootBidiLevel = static_cast<text::BidiLevel>(
        Root().GetWritingMode().IsBidiLTR() ? text::LeftToRightBidiLevel : text::RightToLeftBidiLevel);
    }

    krys_debug_assert(!paragraphContentBuilder.View().empty());
    auto bidiRuns = text::ResolveBidiLevelRuns(paragraphContentBuilder.View(), rootBidiLevel);
    if (bidiRuns.empty())
    {
      krys_debug_assert(false);
      return;
    }

    size_t inlineItemIndex = 0;
    auto hasSeenOpaqueItem = false;
    for (auto &bidiRun : bidiRuns)
    {
      auto setBidiLevelOnRange = [&](size_t bidiEnd, text::BidiLevel bidiLevelForRange)
      {
        // We should always have inline item(s) associated with a bidi range.
        krys_debug_assert(inlineItemIndex < inlineItemOffsets.size());
        // Start of the range is always where we left off (bidi ranges do not have gaps).
        for (; inlineItemIndex < inlineItemOffsets.size(); ++inlineItemIndex)
        {
          auto offset = inlineItemOffsets[inlineItemIndex];
          auto &inlineItem = inlineItemList[inlineItemIndex];
          if (!offset)
          {
            // This is an opaque item. Let's post-process it.
            hasSeenOpaqueItem = true;
            inlineItem.SetBidiLevel(bidiLevelForRange);
            continue;
          }
          if (*offset >= bidiEnd)
          {
            // This inline item is outside of the bidi range.
            break;
          }
          inlineItem.SetBidiLevel(bidiLevelForRange);
          auto *inlineTextItem = DynamicDowncast<InlineTextItem>(inlineItem);
          if (!inlineTextItem)
          {
            continue;
          }
          // Check if this text item is on bidi boundary and needs splitting.
          auto itemEndPosition = *offset + inlineTextItem->Length();
          if (itemEndPosition > bidiEnd)
          {
            auto rightSide = inlineTextItem->Split(bidiEnd - *offset);
            inlineItemList.insert(inlineItemList.begin() + static_cast<ptrdiff_t>(inlineItemIndex + 1),
                                  rightSide);
            // Right side is going to be processed at the next bidi range.
            inlineItemOffsets.insert(inlineItemOffsets.begin() + static_cast<ptrdiff_t>(inlineItemIndex + 1),
                                     bidiEnd);
            ++inlineItemIndex;
            break;
          }
        }
      };
      setBidiLevelOnRange(bidiRun.End, bidiRun.Level);
    }

    auto setBidiLevelForOpaqueInlineItems = [&]
    {
      if (!hasSeenOpaqueItem)
      {
        return;
      }
      // Let's not confuse ubidi with non-content entries.
      // Opaque runs are excluded from the visual list (ie. only empty inline boxes should be kept around as
      // bidi content -to figure out their visual order).
      enum class InlineBoxHasContent : bool
      {
        No,
        Yes,
      };
      List<InlineBoxHasContent> inlineBoxContentFlagStack;
      inlineBoxContentFlagStack.reserve(inlineItemList.size());
      for (auto index = inlineItemList.size(); index--;)
      {
        auto &inlineItem = inlineItemList[index];
        auto &style = inlineItem.Style();
        auto initiatesControlCharacter = style.UnicodeBidi() != css::computed::UnicodeBidi::Normal;

        if (inlineItem.IsInlineBoxStart())
        {
          krys_debug_assert(!inlineBoxContentFlagStack.empty());
          auto hasContent = inlineBoxContentFlagStack.back();
          inlineBoxContentFlagStack.pop_back();
          if (hasContent == InlineBoxHasContent::Yes)
          {
            if (!initiatesControlCharacter)
            {
              inlineItemList[index].SetBidiLevel(InlineItem::OpaqueBidiLevel);
            }
          }
          continue;
        }
        if (inlineItem.IsInlineBoxEnd())
        {
          inlineBoxContentFlagStack.push_back(InlineBoxHasContent::No);
          if (!initiatesControlCharacter)
          {
            inlineItem.SetBidiLevel(InlineItem::OpaqueBidiLevel);
          }
          continue;
        }
        if (inlineItem.IsWordBreakOpportunity())
        {
          inlineItem.SetBidiLevel(InlineItem::OpaqueBidiLevel);
          continue;
        }

        auto isContentfulInlineItem = [&]
        {
          if (auto *inlineTextItem = DynamicDowncast<InlineTextItem>(inlineItem))
          {
            return !inlineTextItem->IsWhitespace()
                   || TextUtil::ShouldPreserveSpacesAndTabs(inlineTextItem->LayoutBox());
          }
          return inlineItem.IsAtomicInlineBox() || inlineItem.IsLineBreak()
                 || (inlineItem.IsOpaque() && inlineItem.LayoutBox().IsOutOfFlowPositioned());
        };
        if (isContentfulInlineItem())
        {
          // Mark the inline box stack with "content yes", when we come across a content type of inline item
          // so that we can mark the inline box as opaque and let the content drive visual ordering.
          std::fill(inlineBoxContentFlagStack.begin(), inlineBoxContentFlagStack.end(),
                    InlineBoxHasContent::Yes);
        }
      }
    };
    setBidiLevelForOpaqueInlineItems();
  }

  InlineContentCache::InlineItems::ContentAttributes
    InlineItemsBuilder::ComputeContentAttributesAndInlineTextItemWidths(
      InlineItemList &inlineItemList, InlineItemPosition damagePosition,
      const InlineItemList &damagedItemList) noexcept
  {
    if (inlineItemList.empty() && !damagePosition)
    {
      return {};
    }

    bool isTextAndForcedLineBreakOnlyContent = true;
    size_t inlineBoxCount = 0;

    auto computeContentAttributesUpToDamage = [&]
    {
      if (!damagePosition)
      {
        return;
      }
      // ContentAttributes::requiresVisualReordering is not handled here as we don't support partial layout
      // with bidi content.
      krys_debug_assert(damagePosition.Index < damagedItemList.size());
      for (size_t index = 0; index < damagePosition.Index && index < damagedItemList.size(); ++index)
      {
        auto &inlineItem = damagedItemList[index];
        if (inlineItem.IsText())
        {
          continue;
        }

        if (inlineItem.IsInlineBoxStart())
        {
          ++inlineBoxCount;
          continue;
        }

        if (!inlineItem.IsInlineBoxEnd())
        {
          isTextAndForcedLineBreakOnlyContent =
            isTextAndForcedLineBreakOnlyContent && IsTextOrLineBreak(inlineItem.LayoutBox());
        }
      }
    };
    computeContentAttributesUpToDamage();

    if (_hasTextAutospace)
    {
      ComputeInlineBoxBoundaryTextSpacings(inlineItemList);
    }

    text_spacing::SpacingState spacingState;
    TrimmableTextSpacings trimmableTextSpacings;
    auto &inlineBoxBoundaryTextSpacings = GetInlineContentCache().GetInlineBoxBoundaryTextSpacings();
    for (size_t inlineItemIndex = 0; inlineItemIndex < inlineItemList.size(); ++inlineItemIndex)
    {
      auto extraInlineTextSpacing = 0.f;
      auto &inlineItem = inlineItemList[inlineItemIndex];

      if (auto *inlineTextItem = DynamicDowncast<InlineTextItem>(inlineItem))
      {
        auto needsMeasuring = inlineTextItem->Length() && !inlineTextItem->IsZeroWidthSpaceSeparator()
                              && CanCacheMeasuredWidthOnInlineTextItem(inlineTextItem->GetInlineTextBox(),
                                                                       inlineTextItem->IsWhitespace());
        if (needsMeasuring)
        {
          auto start = inlineTextItem->Start();
          if (inlineItemIndex)
          {
            // Box boudary text spacing is potentially registered for inline box start items which appear
            // logically before an inline text item
            auto potentialInlineBoxStartIndex = inlineItemIndex - 1;
            if (auto inlineBoxBoundaryTextSpacing =
                  inlineBoxBoundaryTextSpacings.find(potentialInlineBoxStartIndex);
                inlineBoxBoundaryTextSpacing != inlineBoxBoundaryTextSpacings.end())
            {
              extraInlineTextSpacing = inlineBoxBoundaryTextSpacing->second;
            }
          }
          inlineTextItem->SetWidth(TextUtil::Width(*inlineTextItem, inlineTextItem->Style().GetFontCascade(),
                                                   start, start + inlineTextItem->Length(), {},
                                                   TextUtil::UseTrailingWhitespaceMeasuringOptimization::Yes,
                                                   spacingState)
                                   + extraInlineTextSpacing);
          HandleTextSpacing(spacingState, trimmableTextSpacings, *inlineTextItem, inlineItemIndex);
        }
        continue;
      }
      spacingState.LastCharacterClassFromPreviousRun = text_spacing::CharacterClass::Undefined;

      if (inlineItem.IsInlineBoxStart())
      {
        ++inlineBoxCount;
        continue;
      }

      if (!inlineItem.IsInlineBoxEnd())
      {
        isTextAndForcedLineBreakOnlyContent =
          isTextAndForcedLineBreakOnlyContent && IsTextOrLineBreak(inlineItem.LayoutBox());
      }
    }
    GetInlineContentCache().SetTrimmableTextSpacings(krys::move(trimmableTextSpacings));

    return {_contentRequiresVisualReordering, isTextAndForcedLineBreakOnlyContent, _hasTextAutospace,
            inlineBoxCount};
  }

  bool InlineItemsBuilder::BuildInlineItemListForTextFromBreakingPositionsCache(
    const InlineTextBox &inlineTextBox, InlineItemList &inlineItemList) noexcept
  {
    auto text = utf8_stringview {inlineTextBox.Content()};
    auto *breakingPositions = TextBreakingPositionCache::Singleton().Get(
      {inlineTextBox.Content(), TextBreakingPositionContext {inlineTextBox.Style()}});
    if (!breakingPositions)
    {
      return false;
    }

    auto shouldPreserveNewline = TextUtil::ShouldPreserveNewline(inlineTextBox);
    auto shouldPreserveSpacesAndTabs = TextUtil::ShouldPreserveSpacesAndTabs(inlineTextBox);

    auto initialSize = inlineItemList.size();
    auto contentLength = text.length();
    krys_debug_assert(contentLength);

    inlineItemList.reserve(inlineItemList.size() + breakingPositions->size());
    size_t previousPosition = 0;
    for (auto endPosition : *breakingPositions)
    {
      auto startPosition = std::exchange(previousPosition, endPosition);
      if (endPosition > contentLength || startPosition >= endPosition)
      {
        krys_debug_assert(false);
        // Revert.
        inlineItemList.erase(inlineItemList.begin() + static_cast<ptrdiff_t>(initialSize),
                             inlineItemList.end());
        return false;
      }

      auto character = text[startPosition];
      auto start = static_cast<uint32>(startPosition);
      auto length = static_cast<uint32>(endPosition - startPosition);
      if (character == u8'\n' && shouldPreserveNewline)
      {
        inlineItemList.push_back(InlineSoftLineBreakItem::CreateSoftLineBreakItem(inlineTextBox, start));
        continue;
      }

      auto isWhitespaceCharacter = character == u8' ' || character == u8'\n' || character == u8'\t';
      if (isWhitespaceCharacter)
      {
        auto isWordSeparator = character != u8'\t' || !shouldPreserveSpacesAndTabs;
        inlineItemList.push_back(InlineTextItem::CreateWhitespaceItem(
          inlineTextBox, start, length, text::DefaultLeftToRightBidiLevel, isWordSeparator, {}));
        continue;
      }

      krys_debug_assert(endPosition);
      auto hasTrailingSoftHyphen = EndsWithSoftHyphen(text, endPosition);
      inlineItemList.push_back(InlineTextItem::CreateNonWhitespaceItem(
        inlineTextBox, start, length, text::DefaultLeftToRightBidiLevel, hasTrailingSoftHyphen, {}));
    }
    return true;
  }

  void InlineItemsBuilder::HandleTextContent(const InlineTextBox &inlineTextBox,
                                             InlineItemList &inlineItemList,
                                             Maybe<size_t> partialContentOffset) noexcept
  {
    auto text = utf8_stringview {inlineTextBox.Content()};
    auto contentLength = text.length();
    if (!contentLength)
    {
      return inlineItemList.push_back(InlineTextItem::CreateEmptyItem(inlineTextBox));
    }

    _contentRequiresVisualReordering =
      _contentRequiresVisualReordering || RequiresVisualReordering(inlineTextBox);

    if (inlineTextBox.IsCombined())
    {
      return inlineItemList.push_back(InlineTextItem::CreateNonWhitespaceItem(
        inlineTextBox, {}, static_cast<uint32>(contentLength), text::DefaultLeftToRightBidiLevel, false, {}));
    }

    // SVG text splits its items at text chunks, which the cache doesn't know about.
    auto *renderer = inlineTextBox.RendererForIntegration();
    auto isSVGTextRenderer = renderer && renderer->IsRenderSVGInlineText();
    const auto &textChunkStarts = GetInlineContentCache().GetTextChunkStarts();
    auto chunkStarts = textChunkStarts.find(&inlineTextBox);
    auto hasChunkStarts = chunkStarts != textChunkStarts.end();
    if (!partialContentOffset && !isSVGTextRenderer && !hasChunkStarts
        && BuildInlineItemListForTextFromBreakingPositionsCache(inlineTextBox, inlineItemList))
    {
      if (!_textContentPopulatedFromCache)
      {
        _textContentPopulatedFromCache = true;
      }
      return;
    }

    _textContentPopulatedFromCache = false;
    auto &style = inlineTextBox.Style();
    auto shouldPreserveSpacesAndTabs = TextUtil::ShouldPreserveSpacesAndTabs(inlineTextBox);
    auto shouldPreserveNewline = TextUtil::ShouldPreserveNewline(inlineTextBox);
    auto lineBreakIteratorFactory = text::CachedLineBreakIteratorFactory {
      text, style.ComputedLocale().GetPlatform(), TextUtil::LineBreakIteratorMode(style.LineBreak())};
    auto currentPosition = partialContentOffset.value_or(0);
    krys_debug_assert(currentPosition <= contentLength);

    // Each SVG text chunk starts an item (and so a text box) of its own.
    auto startsTextChunk = [&](size_t position)
    {
      return hasChunkStarts ? std::ranges::binary_search(chunkStarts->second, position)
                            : isSVGTextRenderer && TextUtil::StartsSVGTextChunk(inlineTextBox, position);
    };
    auto endBeforeNextSVGTextChunk = [&](size_t start, size_t end)
    {
      if (hasChunkStarts)
      {
        auto next = std::ranges::upper_bound(chunkStarts->second, start);
        return next != chunkStarts->second.end() ? std::min(*next, end) : end;
      }
      if (isSVGTextRenderer)
      {
        for (auto position = start + 1; position < end; ++position)
        {
          if (startsTextChunk(position))
          {
            return position;
          }
        }
      }
      return end;
    };
    auto append = [&](InlineTextItem item)
    {
      item._startsTextChunk = startsTextChunk(item.Start());
      inlineItemList.push_back(item);
    };

    auto handleSegmentBreak = [&]
    {
      // Segment breaks with preserve new line style (white-space: pre, pre-wrap, break-spaces and pre-line)
      // compute to forced line break.
      auto isSegmentBreakCandidate = text[currentPosition] == u8'\n';
      if (!isSegmentBreakCandidate || !shouldPreserveNewline)
      {
        return false;
      }
      inlineItemList.push_back(InlineSoftLineBreakItem::CreateSoftLineBreakItem(
        inlineTextBox, static_cast<uint32>(currentPosition++)));
      return true;
    };
    auto handleWhitespace = [&]
    {
      auto stopAtWordSeparatorBoundary = shouldPreserveSpacesAndTabs && style.GetFontCascade().WordSpacing();
      auto whitespaceContent =
        MoveToNextNonWhitespacePosition(text, currentPosition, shouldPreserveNewline,
                                        shouldPreserveSpacesAndTabs, stopAtWordSeparatorBoundary);
      if (!whitespaceContent)
      {
        return false;
      }

      krys_debug_assert(whitespaceContent->Length);
      whitespaceContent->Length =
        endBeforeNextSVGTextChunk(currentPosition, currentPosition + whitespaceContent->Length)
        - currentPosition;
      if (style.WhiteSpaceCollapse() == css::computed::WhiteSpaceCollapse::BreakSpaces)
      {
        // https://www.w3.org/TR/css-text-3/#white-space-phase-1
        // For break-spaces, a soft wrap opportunity exists after every space and every tab.
        // FIXME: if this turns out to be a perf hit with too many individual whitespace inline items, we
        // should transition this logic to line breaking.
        for (size_t offset = 0; offset < whitespaceContent->Length; ++offset)
        {
          append(InlineTextItem::CreateWhitespaceItem(
            inlineTextBox, static_cast<uint32>(currentPosition + offset), 1,
            text::DefaultLeftToRightBidiLevel, whitespaceContent->IsWordSeparator, {}));
        }
      }
      else
      {
        append(InlineTextItem::CreateWhitespaceItem(
          inlineTextBox, static_cast<uint32>(currentPosition), static_cast<uint32>(whitespaceContent->Length),
          text::DefaultLeftToRightBidiLevel, whitespaceContent->IsWordSeparator, {}));
      }
      currentPosition += whitespaceContent->Length;
      return true;
    };
    auto handleNonWhitespace = [&]
    {
      auto startPosition = static_cast<uint32>(currentPosition);
      auto endPosition = startPosition;
      auto hasTrailingSoftHyphen = false;
      if (style.Hyphens() == css::computed::Hyphens::None)
      {
        // Let's merge candidate InlineTextItems separated by soft hyphen when the style says so.
        do
        {
          endPosition += MoveToNextBreakablePosition(endPosition, lineBreakIteratorFactory, style);
          krys_debug_assert(startPosition < endPosition);
        } while (endPosition < contentLength && EndsWithSoftHyphen(text, endPosition));
      }
      else
      {
        endPosition += MoveToNextBreakablePosition(startPosition, lineBreakIteratorFactory, style);
        krys_debug_assert(startPosition < endPosition);
        hasTrailingSoftHyphen = EndsWithSoftHyphen(text, endPosition);
      }
      krys_debug_assert(style.Hyphens() != css::computed::Hyphens::None || !hasTrailingSoftHyphen);
      if (auto chunkEnd = static_cast<uint32>(endBeforeNextSVGTextChunk(startPosition, endPosition));
          chunkEnd != endPosition)
      {
        endPosition = chunkEnd;
        hasTrailingSoftHyphen = false;
      }
      append(InlineTextItem::CreateNonWhitespaceItem(
        inlineTextBox, startPosition, endPosition - startPosition, text::DefaultLeftToRightBidiLevel,
        hasTrailingSoftHyphen, {}));
      currentPosition = endPosition;
      return true;
    };
    const auto end = _textEnd.value_or(contentLength);
    while (currentPosition < end)
    {
      if (handleSegmentBreak())
      {
        continue;
      }
      if (handleWhitespace())
      {
        continue;
      }
      if (handleNonWhitespace())
      {
        continue;
      }
      // Unsupported content?
      krys_debug_assert(false);
    }
  }

  void InlineItemsBuilder::HandleInlineBoxStart(const Box &inlineBox, InlineItemList &inlineItemList) noexcept
  {
    inlineItemList.emplace_back(inlineBox, InlineItem::Type::InlineBoxStart);
    _contentRequiresVisualReordering |= RequiresVisualReordering(inlineBox);
    _hasTextAutospace |= !inlineBox.Style().TextAutospace().IsNoAutospace();
  }

  void InlineItemsBuilder::HandleInlineBoxEnd(const Box &inlineBox, InlineItemList &inlineItemList) noexcept
  {
    inlineItemList.emplace_back(inlineBox, InlineItem::Type::InlineBoxEnd);
    // Inline box end item itself can not trigger bidi content.
    krys_debug_assert(ContentRequiresVisualReordering() || inlineBox.GetWritingMode().IsBidiLTR()
                      || inlineBox.Style().UnicodeBidi() == css::computed::UnicodeBidi::Normal);
  }

  void InlineItemsBuilder::HandleInlineLevelBox(const Box &layoutBox, InlineItemList &inlineItemList) noexcept
  {
    if (layoutBox.IsRubyAnnotationBox())
    {
      inlineItemList.emplace_back(layoutBox, InlineItem::Type::Opaque);
      return;
    }

    if (layoutBox.IsAtomicInlineBox())
    {
      inlineItemList.emplace_back(layoutBox, InlineItem::Type::AtomicInlineBox);
      return;
    }

    if (layoutBox.IsLineBreakBox())
    {
      inlineItemList.emplace_back(layoutBox, layoutBox.IsWordBreakOpportunity()
                                               ? InlineItem::Type::WordBreakOpportunity
                                               : InlineItem::Type::HardLineBreak);
      return;
    }

    krys_debug_assert(false);
  }

  void InlineItemsBuilder::PopulateBreakingPositionCache(const InlineItemList &inlineItemList) noexcept
  {
    if (inlineItemList.size() < TextBreakingPositionCache::MinimumRequiredContentBreaks)
    {
      return;
    }

    auto inlineTextBoxContentSpan =
      [](const InlineItemList &inlineItemList, size_t index, const InlineTextBox *inlineTextBox)
    {
      size_t length = 0;
      for (auto i = index; i < inlineItemList.size(); ++i)
      {
        if (&inlineItemList[i].LayoutBox() != inlineTextBox)
        {
          break;
        }
        ++length;
      }
      return Span<const InlineItem>(inlineItemList.data() + index, length);
    };

    // Preserve breaking positions across content mutation.
    auto &breakingPositionCache = TextBreakingPositionCache::Singleton();
    size_t index = 0;
    while (index < inlineItemList.size())
    {
      auto *inlineTextBox = DynamicDowncast<InlineTextBox>(inlineItemList[index].LayoutBox());
      if (!inlineTextBox)
      {
        ++index;
        continue;
      }

      auto span = inlineTextBoxContentSpan(inlineItemList, index, inlineTextBox);
      if (span.size() < TextBreakingPositionCache::MinimumRequiredContentBreaks)
      {
        // Inline text box content's span is too short.
        index += span.size();
        continue;
      }

      auto isInlineTextBoxEligibleForBreakingPositionCache =
        inlineTextBox->Content().length()
        >= TextBreakingPositionCache::MinimumRequiredTextLengthForContentBreakCache;
      if (!isInlineTextBoxEligibleForBreakingPositionCache)
      {
        // Text is too short.
        index += span.size();
        continue;
      }

      auto key = TextBreakingPositionCache::Key {inlineTextBox->Content(),
                                                 TextBreakingPositionContext {inlineTextBox->Style()}};
      if (breakingPositionCache.Get(key))
      {
        // Cache is already populated.
        index += span.size();
        continue;
      }

      TextBreakingPositionCache::List breakingPositionList;
      breakingPositionList.reserve(span.size());
      for (auto &inlineItem : span)
      {
        if (auto *inlineTextItem = DynamicDowncast<InlineTextItem>(inlineItem))
        {
          breakingPositionList.push_back(inlineTextItem->End());
        }
        else if (auto *softLineBreakItem = DynamicDowncast<InlineSoftLineBreakItem>(inlineItem))
        {
          breakingPositionList.push_back(softLineBreakItem->Position() + 1);
        }
        else
        {
          krys_debug_assert(false);
          breakingPositionList.clear();
          break;
        }
      }

      krys_debug_assert(!breakingPositionList.empty());
      if (breakingPositionList.size() >= TextBreakingPositionCache::MinimumRequiredContentBreaks)
      {
        breakingPositionCache.Set(key, krys::move(breakingPositionList));
      }
      index += span.size();
    }
  }
}
