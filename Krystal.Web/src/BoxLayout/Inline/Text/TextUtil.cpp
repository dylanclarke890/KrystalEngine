/*
 * Copyright (C) 2018-2024 Apple Inc. All rights reserved.
 * Copyright (C) 2014 Google Inc. All rights reserved.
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

#include "Krystal.Web/BoxLayout/Inline/Text/TextUtil.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Core/Strings/CodePointIterator.hpp"
#include "Krystal.Core/Strings/Unicode.hpp"
#include "Krystal.Text/Bidi.hpp"
#include "Krystal.Text/CaseMapping.hpp"
#include "Krystal.Text/CharacterProperties.hpp"
#include "Krystal.Text/UnicodeHelpers.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineTextItem.hpp"
#include "Krystal.Web/BoxLayout/Inline/Text/BreakablePositions.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Text/Computed/TabSize.hpp"
#include "Krystal.Web/CSS/Text/Used/HyphenateCharacter.hpp"
#include "Krystal.Web/CSS/WritingModes/Computed/UnicodeBidi.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include "Krystal.Web/Graphics/TextRuns/ComplexTextController.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"
#include "Krystal.Web/Rendering/SVG/RenderSVGInlineText.hpp"
#include <cmath>
#include <numeric>

namespace krys::web::layout
{
  namespace
  {
    KRYS_NODISCARD text::DecodedCodePoint DecodeAt(utf8_stringview text, size_t position) noexcept
    {
      return text::DecodeUTF8(Span<const char8>(text.data() + position, text.size() - position));
    }

    KRYS_NODISCARD inline InlineLayoutUnit SpaceWidth(const FontCascade &fontCascade,
                                                      bool canUseSimplifiedContentMeasuring) noexcept
    {
      if (canUseSimplifiedContentMeasuring)
      {
        return fontCascade.PrimaryFont()->SpaceWidth();
      }
      return fontCascade.WidthOfSpaceString();
    }

    void FallbackFontsForRun(TextUtil::FallbackFontList &fallbackFonts, const FontCascade &fontCascade,
                             const TextRun &run) noexcept
    {
      auto isRTL = run.Rtl();
      auto isSmallCaps = fontCascade.IsSmallCaps();
      Ref<const Font> primaryFont = fontCascade.PrimaryFont();

      for (auto it = text::CodePointIterator(run.Text); !it.AtEnd(); ++it)
      {
        auto addFallbackFontForCharacterIfApplicable = [&](char32 character)
        {
          if (isSmallCaps)
          {
            character = text::SimpleUppercase(character);
          }

          auto glyphData = fontCascade.GlyphDataForCharacter(character, isRTL);
          if (glyphData.Glyph && glyphData.Font && glyphData.Font.get() != primaryFont.get())
          {
            auto isNonSpacingMark =
              text::GetGeneralCategory(character) == text::GeneralCategory::NonspacingMark;

            // https://drafts.csswg.org/css-text-3/#white-space-processing
            // "Unsupported Default_ignorable characters must be ignored for text rendering."
            auto isIgnored = text::IsDefaultIgnorableCodePoint(character);

            if (isNonSpacingMark || glyphData.Font->WidthForGlyph(glyphData.Glyph))
            {
              if (!isIgnored)
              {
                fallbackFonts.insert(ShareRefPtr(glyphData.Font.get()));
              }
            }
          }
        };
        addFallbackFontForCharacterIfApplicable(*it);
      }
    }

    KRYS_NODISCARD TextUtil::EnclosingAscentDescent
      EnclosingGlyphBoundsForRun(const FontCascade &fontCascade, bool isRTL, utf8_stringview content) noexcept
    {
      auto enclosingAscent = Maybe<InlineLayoutUnit> {};
      auto enclosingDescent = Maybe<InlineLayoutUnit> {};
      auto isSmallCaps = fontCascade.IsSmallCaps();
      Ref<const Font> primaryFont = fontCascade.PrimaryFont();

      for (auto it = text::CodePointIterator(content); !it.AtEnd(); ++it)
      {
        auto computeTopAndBottomForCharacter = [&](char32 character)
        {
          if (isSmallCaps)
          {
            character = text::SimpleUppercase(character);
          }

          auto glyphData = fontCascade.GlyphDataForCharacter(character, isRTL);
          const Font &font = glyphData.Font ? *glyphData.Font : *primaryFont;
          auto bounds = font.BoundsForGlyph(glyphData.Glyph);

          enclosingAscent = std::min(enclosingAscent.value_or(bounds.Y()), bounds.Y());
          enclosingDescent = std::max(enclosingDescent.value_or(bounds.MaxY()), bounds.MaxY());
        };
        computeTopAndBottomForCharacter(*it);
      }
      return {enclosingAscent.value_or(0.f), enclosingDescent.value_or(0.f)};
    }

    // True if the character may need the Bidi reordering. If false, the
    // `Bidi_Class` of `ch` isn't `R`, `AL`, nor Bidi controls.
    // https://util.unicode.org/UnicodeJsps/list-unicodeset.jsp?a=%5B%5B%3Abc%3DR%3A%5D%5B%3Abc%3DAL%3A%5D%5D&g=bc
    // https://util.unicode.org/UnicodeJsps/list-unicodeset.jsp?a=[:Bidi_C:]
    KRYS_NODISCARD bool MayBeBidiRTL(char32 ch) noexcept
    {
      if (ch < 0x0590)
      {
        return false;
      }
      // General Punctuation such as curly quotes.
      if (ch >= 0x2010 && ch <= 0x2029)
      {
        return false;
      }
      // CJK etc., up to Surrogate Pairs.
      if (ch >= 0x206A && ch <= 0xD7FF)
      {
        return false;
      }
      // Common in CJK.
      if (ch >= 0xFF00 && ch <= 0xFFFF)
      {
        return false;
      }
      return true;
    }
  }

  InlineLayoutUnit
    TextUtil::Width(const InlineTextBox &inlineTextBox, const FontCascade &fontCascade, uint32 from,
                    uint32 to, InlineLayoutUnit contentLogicalLeft,
                    UseTrailingWhitespaceMeasuringOptimization useTrailingWhitespaceMeasuringOptimization,
                    text_spacing::SpacingState spacingState) noexcept
  {
    if (from == to)
    {
      return 0;
    }

    if (inlineTextBox.IsCombined())
    {
      return fontCascade.Size();
    }

    auto text = utf8_stringview {inlineTextBox.Content()};
    krys_debug_assert(to <= text.length());
    auto hasKerningOrLigatures = fontCascade.EnableKerning() || fontCascade.RequiresShaping();
    // The "non-whitespace" + "whitespace" pattern is very common for inline content and since most of the
    // "non-whitespace" runs end up with their "whitespace" pair on the line (notable exception is when
    // trailing whitespace is trimmed). Including the trailing whitespace here enables us to cut the number of
    // text measures when placing content on the line.
    auto extendedMeasuring =
      useTrailingWhitespaceMeasuringOptimization == UseTrailingWhitespaceMeasuringOptimization::Yes
      && hasKerningOrLigatures && to < text.length() && text[to] == u8' ';
    if (extendedMeasuring)
    {
      ++to;
    }
    auto width = 0.f;
    auto useSimplifiedContentMeasuring = inlineTextBox.CanUseSimplifiedContentMeasuring();
    auto view = text.substr(from, to - from);
    if (useSimplifiedContentMeasuring)
    {
      width = fontCascade.WidthForTextUsingSimplifiedMeasuring(view);
    }
    else
    {
      auto &style = inlineTextBox.Style();
      auto directionalOverride = IsOverride(style.UnicodeBidi());
      auto run = TextRun {
        .Text = view,
        .Direction = directionalOverride ? style.GetWritingMode().BidiDirection() : text::TextDirection::LTR,
        .DirectionalOverride = directionalOverride,
        .XPos = contentLogicalLeft,
        .TabSize =
          css::UsedTabSize(style.TabSize(), css::computed::CollapsesWhiteSpace(style.WhiteSpaceCollapse()),
                           style.UsedZoomForLength()),
        .TextSpacingState = spacingState};
      width = fontCascade.Width(run);
    }

    if (extendedMeasuring)
    {
      width -= (SpaceWidth(fontCascade, useSimplifiedContentMeasuring) + fontCascade.WordSpacing());
    }

    if (std::isnan(width) || std::isinf(width)) KRYS_UNLIKELY
    {
      return std::isnan(width) ? 0.0f : MaxInlineLayoutUnit();
    }
    return std::max(0.f, width);
  }

  InlineLayoutUnit TextUtil::Width(const InlineTextItem &inlineTextItem, const FontCascade &fontCascade,
                                   InlineLayoutUnit contentLogicalLeft) noexcept
  {
    return TextUtil::Width(inlineTextItem, fontCascade, inlineTextItem.Start(), inlineTextItem.End(),
                           contentLogicalLeft);
  }

  InlineLayoutUnit
    TextUtil::Width(const InlineTextItem &inlineTextItem, const FontCascade &fontCascade, uint32 from,
                    uint32 to, InlineLayoutUnit contentLogicalLeft,
                    UseTrailingWhitespaceMeasuringOptimization useTrailingWhitespaceMeasuringOptimization,
                    text_spacing::SpacingState spacingState) noexcept
  {
    krys_assert(from >= inlineTextItem.Start());
    krys_assert(to <= inlineTextItem.End());

    if (inlineTextItem.IsWhitespace())
    {
      auto &inlineTextBox = inlineTextItem.GetInlineTextBox();
      auto useSimplifiedContentMeasuring = inlineTextBox.CanUseSimplifiedContentMeasuring();
      // Collapsible whitespace is measured as a single space. Preserved whitespace is measured as is: it may
      // be a tab, whose width depends on its position.
      auto singleWhiteSpace = !TextUtil::ShouldPreserveSpacesAndTabs(inlineTextBox);

      if (singleWhiteSpace)
      {
        auto width = SpaceWidth(fontCascade, useSimplifiedContentMeasuring);
        if (std::isnan(width) || std::isinf(width)) KRYS_UNLIKELY
        {
          return std::isnan(width) ? 0.0f : MaxInlineLayoutUnit();
        }
        return std::max(0.f, width);
      }
    }
    return Width(inlineTextItem.GetInlineTextBox(), fontCascade, from, to, contentLogicalLeft,
                 useTrailingWhitespaceMeasuringOptimization, spacingState);
  }

  InlineLayoutUnit TextUtil::TrailingWhitespaceWidth(const InlineTextBox &inlineTextBox,
                                                     const FontCascade &fontCascade, size_t startPosition,
                                                     size_t endPosition) noexcept
  {
    krys_debug_assert(endPosition > startPosition + 1);
    krys_debug_assert(inlineTextBox.Content()[endPosition - 1] == u8' ');
    return Width(inlineTextBox, fontCascade, static_cast<uint32>(startPosition),
                 static_cast<uint32>(endPosition), {}, UseTrailingWhitespaceMeasuringOptimization::Yes)
           - Width(inlineTextBox, fontCascade, static_cast<uint32>(startPosition),
                   static_cast<uint32>(endPosition - 1), {}, UseTrailingWhitespaceMeasuringOptimization::No);
  }

  TextUtil::FallbackFontList TextUtil::FallbackFontsForText(utf8_stringview textContent,
                                                            const css::ComputedStyle &style,
                                                            IncludeHyphen includeHyphen) noexcept
  {
    TextUtil::FallbackFontList fallbackFonts;

    auto collectFallbackFonts = [&](const TextRun &textRun)
    {
      if (textRun.Text.empty())
      {
        return;
      }
      FallbackFontsForRun(fallbackFonts, style.GetFontCascade(), textRun);
    };

    if (includeHyphen == IncludeHyphen::Yes)
    {
      collectFallbackFonts(TextRun {.Text = css::used::HyphenateCharacter(style).View(),
                                    .Direction = style.GetWritingMode().BidiDirection()});
    }
    collectFallbackFonts(TextRun {.Text = textContent, .Direction = style.GetWritingMode().BidiDirection()});
    return fallbackFonts;
  }

  TextUtil::EnclosingAscentDescent TextUtil::EnclosingGlyphBoundsForText(
    utf8_stringview textContent, const css::ComputedStyle &style,
    ShouldUseSimpleGlyphOverflowCodePath shouldUseSimpleGlyphOverflowCodePath) noexcept
  {
    if (textContent.empty())
    {
      return {};
    }

    if (shouldUseSimpleGlyphOverflowCodePath == ShouldUseSimpleGlyphOverflowCodePath::No)
    {
      auto overflow = ComplexTextController::EnclosingGlyphBoundsForTextRun(style.GetFontCascade(),
                                                                            TextRun {.Text = textContent});
      return {overflow.first, overflow.second};
    }

    return EnclosingGlyphBoundsForRun(style.GetFontCascade(), style.GetWritingMode().IsBidiRTL(),
                                      textContent);
  }

  TextUtil::WordBreakLeft TextUtil::BreakWord(const InlineTextItem &inlineTextItem,
                                              const FontCascade &fontCascade, InlineLayoutUnit textWidth,
                                              InlineLayoutUnit availableWidth,
                                              InlineLayoutUnit contentLogicalLeft) noexcept
  {
    return BreakWord(inlineTextItem.GetInlineTextBox(), inlineTextItem.Start(), inlineTextItem.Length(),
                     textWidth, availableWidth, contentLogicalLeft, fontCascade);
  }

  TextUtil::WordBreakLeft TextUtil::BreakWord(const InlineTextBox &inlineTextBox, size_t startPosition,
                                              size_t length, InlineLayoutUnit textWidth,
                                              InlineLayoutUnit availableWidth,
                                              InlineLayoutUnit contentLogicalLeft,
                                              const FontCascade &fontCascade) noexcept
  {
    krys_debug_assert(availableWidth >= 0);
    krys_debug_assert(length);
    auto text = utf8_stringview {inlineTextBox.Content()};

    if (!textWidth) KRYS_UNLIKELY
    {
      krys_debug_assert(false);
      return {};
    }

    auto width = [&](size_t from, size_t to)
    {
      return TextUtil::Width(inlineTextBox, fontCascade, static_cast<uint32>(from), static_cast<uint32>(to),
                             contentLogicalLeft);
    };

    if (inlineTextBox.CanUseSimpleFontCodePath())
    {
      auto findBreakingPositionInSimpleText = [&]
      {
        auto userPerceivedCharacterBoundaryAlignedIndex = [&](size_t index) -> size_t
        {
          auto alignedStartIndex = index;
          while (alignedStartIndex > startPosition && alignedStartIndex < text.size()
                 && text::IsTrailingUTF8(text[alignedStartIndex]))
          {
            --alignedStartIndex;
          }
          krys_debug_assert(alignedStartIndex >= startPosition);
          return alignedStartIndex;
        };

        auto trySimplifiedBreakingPosition = [&](size_t start) -> Maybe<WordBreakLeft>
        {
          auto mayUseSimplifiedBreakingPositionForFixedPitch =
            fontCascade.IsFixedPitch() && inlineTextBox.CanUseSimplifiedContentMeasuring();
          if (!mayUseSimplifiedBreakingPositionForFixedPitch)
          {
            return {};
          }
          // FIXME: Check if we could bring webkit.org/b/221581 back for system monospace fonts.
          auto monospaceCharacterWidth = fontCascade.WidthOfSpaceString();
          auto estimatedCharacterCount =
            static_cast<size_t>(std::floor(availableWidth / monospaceCharacterWidth));
          auto end = userPerceivedCharacterBoundaryAlignedIndex(
            std::min(start + estimatedCharacterCount, start + length - 1));
          auto underflowWidth = width(start, end);
          if (underflowWidth > availableWidth || underflowWidth + monospaceCharacterWidth < availableWidth)
          {
            // This does not look like a real fixed pitch font. Let's just fall back to regular bisect.
            // In some edge cases (float precision) using monospaceCharacterWidth here may produce an
            // incorrect off-by-one visual overflow.
            return {};
          }
          return WordBreakLeft {end - start, underflowWidth};
        };
        if (auto leftSide = trySimplifiedBreakingPosition(startPosition))
        {
          return *leftSide;
        }

        auto tryEstimateBreakingPosition = [&](size_t start) -> Maybe<WordBreakLeft>
        {
          // Determine if the breaking position can be found within the range of [-1, 1] by using the average
          // width of the characters.
          auto averageCharacterWidth = InlineLayoutUnit {textWidth / static_cast<float>(length)};
          auto candidateLength = static_cast<size_t>(availableWidth / averageCharacterWidth);
          auto candidateEnd = userPerceivedCharacterBoundaryAlignedIndex(start + candidateLength);
          if (candidateEnd <= start || candidateEnd >= start + length)
          {
            return {};
          }
          auto contentWidthAtCandidatePosition = width(start, candidateEnd);
          if (contentWidthAtCandidatePosition == availableWidth)
          {
            return WordBreakLeft {candidateEnd - start, contentWidthAtCandidatePosition};
          }

          if (contentWidthAtCandidatePosition > availableWidth)
          {
            // Overshot.
            if (auto adjustedCandidateEnd = userPerceivedCharacterBoundaryAlignedIndex(candidateEnd - 1);
                adjustedCandidateEnd > start)
            {
              auto adjustedContentWidth = width(start, adjustedCandidateEnd);
              if (adjustedContentWidth <= availableWidth)
              {
                return WordBreakLeft {adjustedCandidateEnd - start, adjustedContentWidth};
              }
            }
          }
          else if (auto adjustedCandidateEnd = candidateEnd + DecodeAt(text, candidateEnd).Length;
                   adjustedCandidateEnd < start + length)
          {
            // Undershot.
            auto adjustedContentWidth = width(start, adjustedCandidateEnd);
            if (adjustedContentWidth > availableWidth)
            {
              return WordBreakLeft {candidateEnd - start, contentWidthAtCandidatePosition};
            }
            if (adjustedContentWidth == availableWidth)
            {
              return WordBreakLeft {adjustedCandidateEnd - start, adjustedContentWidth};
            }
          }
          return {};
        };
        if (auto leftSide = tryEstimateBreakingPosition(startPosition))
        {
          return *leftSide;
        }

        auto nextUserPerceivedCharacterIndex = [&](size_t index) -> size_t
        {
          return std::min(index + DecodeAt(text, index).Length, startPosition + length);
        };

        auto left = startPosition;
        auto right = left + length - 1;
        // Pathological case of (extremely)long string and narrow lines.
        // Adjust the range so that we can pick a reasonable midpoint.
        auto averageCharacterWidth = InlineLayoutUnit {textWidth / static_cast<float>(length)};
        // Overshot the midpoint so that biscection starts at the left side of the content.
        auto startOffset = static_cast<size_t>(2 * availableWidth / averageCharacterWidth);
        right = userPerceivedCharacterBoundaryAlignedIndex(std::min(left + startOffset, right));
        // Preserve the left width for the final split position so that we don't need to remeasure the left
        // side again.
        auto leftSideWidth = InlineLayoutUnit {0};
        while (left < right)
        {
          auto middle = userPerceivedCharacterBoundaryAlignedIndex(std::midpoint(left, right));
          krys_debug_assert(middle >= left && middle < right);
          auto endOfMiddleCharacter = nextUserPerceivedCharacterIndex(middle);
          auto middleWidth = width(startPosition, endOfMiddleCharacter);
          if (middleWidth < availableWidth)
          {
            left = endOfMiddleCharacter;
            leftSideWidth = middleWidth;
          }
          else if (middleWidth > availableWidth)
          {
            right = middle;
          }
          else
          {
            right = endOfMiddleCharacter;
            leftSideWidth = middleWidth;
            break;
          }
        }
        krys_assert(right >= startPosition);
        return WordBreakLeft {right - startPosition, leftSideWidth};
      };
      return findBreakingPositionInSimpleText();
    }

    auto graphemeClusterIterator =
      text::TextBreakIterator {text.substr(startPosition, length), text::TextBreakUnit::GraphemeCluster};
    auto leftSide = TextUtil::WordBreakLeft {};
    for (auto clusterStartPosition = graphemeClusterIterator.Next(); clusterStartPosition;
         clusterStartPosition = graphemeClusterIterator.Next())
    {
      auto clusterWidth = width(startPosition, startPosition + *clusterStartPosition);
      if (clusterWidth > availableWidth)
      {
        return leftSide;
      }
      leftSide = {*clusterStartPosition, clusterWidth};
    }
    // This content is not supposed to fit availableWidth.
    krys_debug_assert(false);
    return leftSide;
  }

  bool TextUtil::MayBreakInBetween(const InlineTextItem &previousInlineItem,
                                   const InlineTextItem &nextInlineItem) noexcept
  {
    // Check if these 2 adjacent non-whitespace inline items are connected at a breakable position.
    krys_debug_assert(!previousInlineItem.IsWhitespace() && !nextInlineItem.IsWhitespace());
    return MayBreakInBetween(previousInlineItem.GetInlineTextBox().Content(), previousInlineItem.Style(),
                             nextInlineItem.GetInlineTextBox().Content(), nextInlineItem.Style());
  }

  bool TextUtil::MayBreakInBetween(utf8_stringview previousContent,
                                   const krys::web::css::ComputedStyle &previousContentStyle,
                                   utf8_stringview nextContent,
                                   const krys::web::css::ComputedStyle &nextContentStyle) noexcept
  {
    // Now we need to collect at least 3 adjacent characters to be able to make a decision whether the
    // previous text item ends with breaking opportunity. [ex-][ample] <- second to last[x] last[-] current[a]
    // We need at least 1 character in the current inline text item and 2 more from previous inline items.
    auto lineBreakIteratorFactory =
      text::CachedLineBreakIteratorFactory {nextContent, nextContentStyle.ComputedLocale().GetPlatform(),
                                            TextUtil::LineBreakIteratorMode(nextContentStyle.LineBreak())};
    // FIXME: We should look into the entire uncommitted content for more text context.
    char32 lastCharacter = 0;
    char32 secondToLastCharacter = 0;
    if (!previousContent.empty())
    {
      auto lastCharacterStart = text::PreviousCodePointStart(previousContent, previousContent.size());
      lastCharacter = DecodeAt(previousContent, lastCharacterStart).CodePoint;
      if (lastCharacterStart)
      {
        secondToLastCharacter =
          DecodeAt(previousContent, text::PreviousCodePointStart(previousContent, lastCharacterStart))
            .CodePoint;
      }
    }
    if (lastCharacter == text::SoftHyphen && previousContentStyle.Hyphens() == css::computed::Hyphens::None)
    {
      return false;
    }
    lineBreakIteratorFactory.GetPriorContext().Set({secondToLastCharacter, lastCharacter});
    // Now check if we can break right at the inline item boundary.
    // With the [ex-ample], findNextBreakablePosition should return the startPosition (0).
    // FIXME: Check if there's a more correct way of finding breaking opportunities.
    return !FindNextBreakablePosition(lineBreakIteratorFactory, 0, nextContentStyle);
  }

  uint32 TextUtil::FindNextBreakablePosition(text::CachedLineBreakIteratorFactory &lineBreakIteratorFactory,
                                             uint32 startPosition,
                                             const krys::web::css::ComputedStyle &style) noexcept
  {
    using LineBreakRules = BreakablePositions::LineBreakRules;
    using WordBreakBehavior = BreakablePositions::WordBreakBehavior;
    using NoBreakSpaceBehavior = BreakablePositions::NoBreakSpaceBehavior;

    // No-break spaces only break with `nbsp-mode: space`, which isn't supported.
    auto wordBreak = style.WordBreak();
    if (wordBreak == css::computed::WordBreak::KeepAll)
    {
      return BreakablePositions::Next<LineBreakRules::Special, WordBreakBehavior::KeepAll,
                                      NoBreakSpaceBehavior::Normal>(lineBreakIteratorFactory, startPosition);
    }

    if (wordBreak == css::computed::WordBreak::AutoPhrase)
    {
      return BreakablePositions::Next<LineBreakRules::Special, WordBreakBehavior::AutoPhrase,
                                      NoBreakSpaceBehavior::Normal>(lineBreakIteratorFactory, startPosition);
    }

    if (lineBreakIteratorFactory.Mode() == text::TextBreakLineBehavior::Default)
    {
      return BreakablePositions::Next<LineBreakRules::Normal, WordBreakBehavior::Normal,
                                      NoBreakSpaceBehavior::Normal>(lineBreakIteratorFactory, startPosition);
    }

    return BreakablePositions::Next<LineBreakRules::Special, WordBreakBehavior::Normal,
                                    NoBreakSpaceBehavior::Normal>(lineBreakIteratorFactory, startPosition);
  }

  bool TextUtil::ShouldPreserveSpacesAndTabs(const Box &layoutBox) noexcept
  {
    // https://www.w3.org/TR/css-text-4/#white-space-collapsing
    return !css::computed::CollapsesWhiteSpace(layoutBox.Style().WhiteSpaceCollapse());
  }

  bool TextUtil::ShouldPreserveNewline(const Box &layoutBox) noexcept
  {
    // https://www.w3.org/TR/css-text-4/#white-space-collapsing
    return css::computed::PreservesNewlines(layoutBox.Style().WhiteSpaceCollapse());
  }

  bool TextUtil::StartsSVGTextChunk(const InlineTextBox &inlineTextBox, size_t position) noexcept
  {
    auto *svgText = DynamicDowncast<RenderSVGInlineText>(inlineTextBox.RendererForIntegration());
    return svgText && position < svgText->Text().size()
           && svgText->CharacterStartsNewTextChunk(static_cast<int32>(position));
  }

  bool TextUtil::IsWrappingAllowed(const krys::web::css::ComputedStyle &style) noexcept
  {
    // https://www.w3.org/TR/css-text-4/#text-wrap
    return style.TextWrapMode() != css::computed::TextWrapMode::NoWrap;
  }

  bool TextUtil::ShouldTrailingWhitespaceHang(const krys::web::css::ComputedStyle &style) noexcept
  {
    // https://www.w3.org/TR/css-text-4/#white-space-phase-2
    return (style.WhiteSpaceCollapse() == css::computed::WhiteSpaceCollapse::Preserve
            || style.WhiteSpaceCollapse() == css::computed::WhiteSpaceCollapse::PreserveSpaces)
           && style.TextWrapMode() != css::computed::TextWrapMode::NoWrap;
  }

  text::TextBreakLineBehavior TextUtil::LineBreakIteratorMode(css::computed::LineBreak lineBreak) noexcept
  {
    switch (lineBreak)
    {
      case css::computed::LineBreak::Auto:
      case css::computed::LineBreak::InternalAfterWhiteSpace:
      case css::computed::LineBreak::Anywhere:                return text::TextBreakLineBehavior::Default;
      case css::computed::LineBreak::Loose:                   return text::TextBreakLineBehavior::Loose;
      case css::computed::LineBreak::Normal:                  return text::TextBreakLineBehavior::Normal;
      case css::computed::LineBreak::Strict:                  return text::TextBreakLineBehavior::Strict;
    }
    krys_debug_assert(false);
    return text::TextBreakLineBehavior::Default;
  }

  TextUtil::ContentAnalysis TextUtil::GetContentAnalysis(css::computed::WordBreak wordBreak) noexcept
  {
    switch (wordBreak)
    {
      case css::computed::WordBreak::Normal:
      case css::computed::WordBreak::BreakAll:
      case css::computed::WordBreak::KeepAll:
      case css::computed::WordBreak::BreakWord:  return ContentAnalysis::Mechanical;
      case css::computed::WordBreak::AutoPhrase: return ContentAnalysis::Linguistic;
    }
    return ContentAnalysis::Mechanical;
  }

  bool TextUtil::IsStrongDirectionalityCharacter(char32 character) noexcept
  {
    if (!MayBeBidiRTL(character))
    {
      return false;
    }

    auto bidiCategory = text::GetBidiClass(character);
    return bidiCategory == text::BidiClass::RightToLeft || bidiCategory == text::BidiClass::RightToLeftArabic
           || bidiCategory == text::BidiClass::RightToLeftEmbedding
           || bidiCategory == text::BidiClass::RightToLeftOverride
           || bidiCategory == text::BidiClass::LeftToRightEmbedding
           || bidiCategory == text::BidiClass::LeftToRightOverride
           || bidiCategory == text::BidiClass::PopDirectionalFormat;
  }

  bool TextUtil::ContainsStrongDirectionalityText(utf8_stringview text) noexcept
  {
    if (text::IsASCII(text))
    {
      return false;
    }
    for (auto it = text::CodePointIterator(text); !it.AtEnd(); ++it)
    {
      if (IsStrongDirectionalityCharacter(*it))
      {
        return true;
      }
    }

    return false;
  }

  size_t TextUtil::FirstUserPerceivedCharacterLength(const InlineTextBox &inlineTextBox, size_t startPosition,
                                                     size_t length) noexcept
  {
    auto textContent = utf8_stringview {inlineTextBox.Content()};
    krys_assert(!textContent.empty());

    if (inlineTextBox.CanUseSimpleFontCodePath())
    {
      auto endOfCodePoint = startPosition + DecodeAt(textContent, startPosition).Length;
      krys_debug_assert(endOfCodePoint > startPosition);
      return endOfCodePoint - startPosition;
    }
    auto graphemeClustersIterator =
      text::TextBreakIterator {textContent, text::TextBreakUnit::GraphemeCluster};
    auto nextPosition = graphemeClustersIterator.Following(static_cast<uint32>(startPosition));
    if (!nextPosition)
    {
      return length;
    }
    return *nextPosition - startPosition;
  }

  size_t TextUtil::FirstUserPerceivedCharacterLength(const InlineTextItem &inlineTextItem) noexcept
  {
    auto length = FirstUserPerceivedCharacterLength(inlineTextItem.GetInlineTextBox(), inlineTextItem.Start(),
                                                    inlineTextItem.Length());
    return std::min<size_t>(inlineTextItem.Length(), length);
  }

  text::TextDirection TextUtil::DirectionForTextContent(utf8_stringview content) noexcept
  {
    return text::BaseTextDirection(content).value_or(text::TextDirection::LTR);
  }

  const StringAtom &TextUtil::EllipsisTextInInlineDirection(bool isHorizontal) noexcept
  {
    if (isHorizontal)
    {
      static const StringAtom horizontalEllipsisStr {u8"\u2026"};
      return horizontalEllipsisStr;
    }
    static const StringAtom verticalEllipsisStr {u8"\u22EE"};
    return verticalEllipsisStr;
  }

  InlineLayoutUnit TextUtil::HyphenWidth(const krys::web::css::ComputedStyle &style) noexcept
  {
    return std::max(0.f, style.GetFontCascade().Width(css::used::HyphenateCharacter(style).View()));
  }

  bool TextUtil::HasHangablePunctuationStart(const InlineTextItem &inlineTextItem,
                                             const krys::web::css::ComputedStyle &style) noexcept
  {
    if (!inlineTextItem.Length()
        || !style.HangingPunctuation().Contains(css::computed::HangingPunctuationValue::First))
    {
      return false;
    }
    auto leadingCharacter = DecodeAt(inlineTextItem.Content(), 0).CodePoint;
    return text::IsInGeneralCategory(leadingCharacter,
                                     text::GeneralCategorySet {text::GeneralCategory::OpenPunctuation,
                                                               text::GeneralCategory::InitialPunctuation,
                                                               text::GeneralCategory::FinalPunctuation});
  }

  float TextUtil::HangablePunctuationStartWidth(const InlineTextItem &inlineTextItem,
                                                const krys::web::css::ComputedStyle &style) noexcept
  {
    if (!HasHangablePunctuationStart(inlineTextItem, style))
    {
      return {};
    }
    krys_debug_assert(inlineTextItem.Length());
    auto leadingPosition = inlineTextItem.Start();
    auto leadingLength = DecodeAt(inlineTextItem.Content(), 0).Length;
    return Width(inlineTextItem, style.GetFontCascade(), leadingPosition, leadingPosition + leadingLength,
                 {});
  }

  bool TextUtil::HasHangablePunctuationEnd(const InlineTextItem &inlineTextItem,
                                           const krys::web::css::ComputedStyle &style) noexcept
  {
    if (!inlineTextItem.Length()
        || !style.HangingPunctuation().Contains(css::computed::HangingPunctuationValue::Last))
    {
      return false;
    }
    auto content = inlineTextItem.Content();
    auto trailingCharacter =
      DecodeAt(content, text::PreviousCodePointStart(content, content.size())).CodePoint;
    return text::IsInGeneralCategory(trailingCharacter,
                                     text::GeneralCategorySet {text::GeneralCategory::ClosePunctuation,
                                                               text::GeneralCategory::InitialPunctuation,
                                                               text::GeneralCategory::FinalPunctuation});
  }

  float TextUtil::HangablePunctuationEndWidth(const InlineTextItem &inlineTextItem,
                                              const krys::web::css::ComputedStyle &style) noexcept
  {
    if (!HasHangablePunctuationEnd(inlineTextItem, style))
    {
      return {};
    }
    krys_debug_assert(inlineTextItem.Length());
    auto content = inlineTextItem.Content();
    auto trailingPosition =
      inlineTextItem.Start() + static_cast<uint32>(text::PreviousCodePointStart(content, content.size()));
    return Width(inlineTextItem, style.GetFontCascade(), trailingPosition, inlineTextItem.End(), {});
  }

  bool TextUtil::HasHangableStopOrCommaEnd(const InlineTextItem &inlineTextItem,
                                           const krys::web::css::ComputedStyle &style) noexcept
  {
    if (!inlineTextItem.Length()
        || !style.HangingPunctuation().ContainsAny({css::computed::HangingPunctuationValue::AllowEnd,
                                                    css::computed::HangingPunctuationValue::ForceEnd}))
    {
      return false;
    }
    auto content = inlineTextItem.Content();
    auto trailingCharacter =
      DecodeAt(content, text::PreviousCodePointStart(content, content.size())).CodePoint;
    auto isHangableStopOrComma =
      trailingCharacter == 0x002C || trailingCharacter == 0x002E || trailingCharacter == 0x060C
      || trailingCharacter == 0x06D4 || trailingCharacter == 0x3001 || trailingCharacter == 0x3002
      || trailingCharacter == 0xFF0C || trailingCharacter == 0xFF0E || trailingCharacter == 0xFE50
      || trailingCharacter == 0xFE51 || trailingCharacter == 0xFE52 || trailingCharacter == 0xFF61
      || trailingCharacter == 0xFF64;
    return isHangableStopOrComma;
  }

  float TextUtil::HangableStopOrCommaEndWidth(const InlineTextItem &inlineTextItem,
                                              const krys::web::css::ComputedStyle &style) noexcept
  {
    if (!HasHangableStopOrCommaEnd(inlineTextItem, style))
    {
      return {};
    }
    krys_debug_assert(inlineTextItem.Length());
    auto content = inlineTextItem.Content();
    auto trailingPosition =
      inlineTextItem.Start() + static_cast<uint32>(text::PreviousCodePointStart(content, content.size()));
    return Width(inlineTextItem, style.GetFontCascade(), trailingPosition, inlineTextItem.End(), {});
  }

  bool TextUtil::CanUseSimplifiedTextMeasuring(utf8_stringview textContent, const FontCascade &fontCascade,
                                               bool whitespaceIsCollapsed,
                                               const krys::web::css::ComputedStyle *firstLineStyle) noexcept
  {
    krys_debug_assert(CharacterRangeCodePath(textContent) == FontCascade::CodePath::Simple);
    // FIXME: All these checks should be more fine-grained at the inline item level.
    if (fontCascade.WordSpacing() || fontCascade.LetterSpacing())
    {
      return false;
    }

    auto fontVariantCaps = fontCascade.GetFontDescription().Variants.Caps;
    if (fontVariantCaps == FontVariantCaps::Small || fontVariantCaps == FontVariantCaps::AllSmall
        || fontVariantCaps == FontVariantCaps::Petite || fontVariantCaps == FontVariantCaps::AllPetite)
    {
      return false;
    }

    // Additional check on the font codepath.
    auto run = TextRun {.Text = textContent, .CharacterScanForCodePath = false};
    if (fontCascade.GetCodePath(run) != FontCascade::CodePath::Simple)
    {
      return false;
    }

    if (firstLineStyle && fontCascade != firstLineStyle->GetFontCascade())
    {
      return false;
    }

    Ref<const Font> primaryFont = fontCascade.PrimaryFont();

    // Each ASCII character is only asked about once.
    Array<bool, 128> isKnown {};
    for (size_t position = 0; position < textContent.size();)
    {
      const auto [character, length, isValid] = DecodeAt(textContent, position);
      position += length;
      if (text::IsASCII(character) && std::exchange(isKnown[character], true))
      {
        continue;
      }
      if (!fontCascade.CanUseSimplifiedTextMeasuring(character, AutoVariant, whitespaceIsCollapsed,
                                                     *primaryFont))
      {
        return false;
      }
    }
    return true;
  }

  bool TextUtil::HasPositionDependentContentWidth(utf8_stringview textContent) noexcept
  {
    return textContent.contains(u8'\t');
  }

  char32 TextUtil::LastBaseCharacterFromText(utf8_stringview string) noexcept
  {
    for (auto position = string.size(); position > 0;)
    {
      position = text::PreviousCodePointStart(string, position);
      auto character = DecodeAt(string, position).CodePoint;
      if (!text::IsCombiningMark(character))
      {
        return character;
      }
    }
    return 0;
  }
}
