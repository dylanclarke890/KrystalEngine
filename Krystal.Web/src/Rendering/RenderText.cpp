/*
 * (C) 1999 Lars Knoll (knoll@kde.org)
 * (C) 2000 Dirk Mueller (mueller@kde.org)
 * Copyright (C) 2004-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2015 Google Inc. All rights reserved.
 * Copyright (C) 2006 Andrew Wellington (proton@wiretapped.net)
 * Copyright (C) 2006 Graham Dennis (graham.dennis@gmail.com)
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 *
 */

#include "Krystal.Web/Rendering/RenderText.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Core/Strings/CodePointIterator.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Strings/Unicode.hpp"
#include "Krystal.Maths/Geometry/Quad.hpp"
#include "Krystal.Text/CaseMapping.hpp"
#include "Krystal.Text/CharacterProperties.hpp"
#include "Krystal.Text/Hyphenation.hpp"
#include "Krystal.Text/TextBreakIterator.hpp"
#include "Krystal.Web/Accessibility/AXObjectCache.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Text/Computed/TabSize.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextQueries.hpp"
#include "Krystal.Web/CSS/Text/Used/HyphenateCharacter.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Editing/Selection/VisiblePosition.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Inline/Text/TextUtil.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorLineBox.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorLogicalOrderTraversal.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorSVGTextBox.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorTextBox.hpp"
#include "Krystal.Web/Layout/Integration/Inline/LayoutIntegrationLineLayout.hpp"
#include "Krystal.Web/Layout/Integration/Inline/LineSelection.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/FrameViewLayoutContext.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestSource.hpp"
#include "Krystal.Web/Rendering/Line/BreakablePositions.hpp"
#include "Krystal.Web/Rendering/Line/WordTrailingSpace.hpp"
#include "Krystal.Web/Rendering/MathML/MathVariant.hpp"
#include "Krystal.Web/Rendering/RenderBlockFlow.hpp"
#include "Krystal.Web/Rendering/RenderCombineText.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include "Krystal.Web/Rendering/SVG/RenderSVGInlineText.hpp"
#include <algorithm>
#include <array>
#include <bitset>
#include <limits>
#include <string>

namespace krys::web
{
  namespace
  {
    /// @brief The byte offset where the code point at @p offset ends.
    KRYS_NODISCARD size_t CodePointEnd(utf8_stringview text, size_t offset) noexcept
    {
      return offset + text::DecodeUTF8(Span<const char8>(text.data() + offset, text.size() - offset)).Length;
    }

    /// @brief Appends @p codePoint, title-cased, to @p output.
    void AppendTitleCase(char32 codePoint, StringBuilder &output) noexcept
    {
      for (auto character : text::ToTitlecase(codePoint))
      {
        output.Append(character);
      }
    }

    // Capitalizes the code point at startOffset into output, and returns the number of bytes of textContent
    // it consumed (none if it's left as it is).
    KRYS_NODISCARD size_t CapitalizeCharacter(utf8_stringview textContent, size_t startOffset,
                                              StringBuilder &output) noexcept
    {
      if (startOffset >= textContent.size())
      {
        krys_debug_assert(false);
        return 0;
      }

      auto end = CodePointEnd(textContent, startOffset);
      auto character =
        text::DecodeUTF8(Span<const char8>(textContent.data() + startOffset, end - startOffset)).CodePoint;
      if (end - startOffset == 1)
      {
        if ((character >= 'A' && character <= 'Z') || character == ' ')
        {
          return 0;
        }
        if (character <= 'z')
        {
          output.Append(text::SimpleTitlecase(character));
          return 1;
        }
      }

      AppendTitleCase(character, output);
      return end - startOffset;
    }

    // https://www.w3.org/TR/css-text-3/#valdef-text-transform-full-width
    KRYS_NODISCARD utf8_string ConvertToFullWidth(utf8_stringview string) noexcept
    {
      StringBuilder result;
      for (text::CodePointIterator it(string); !it.AtEnd(); ++it)
      {
        result.Append(text::FullWidthForm(*it));
      }
      return krys::move(result).ToString();
    }

    // https://www.w3.org/TR/css-text-3/#small-kana
    KRYS_NODISCARD utf8_string ConvertToFullSizeKana(utf8_stringview string) noexcept
    {
      constexpr static auto kanasMap = std::to_array<std::pair<char32, char32>>({
        {0x3041, 0x3042},  {0x3043, 0x3044},  {0x3045, 0x3046},  {0x3047, 0x3048},  {0x3049, 0x304A},
        {0x3063, 0x3064},  {0x3083, 0x3084},  {0x3085, 0x3086},  {0x3087, 0x3088},  {0x308E, 0x308F},
        {0x3095, 0x304B},  {0x3096, 0x3051},  {0x30A1, 0x30A2},  {0x30A3, 0x30A4},  {0x30A5, 0x30A6},
        {0x30A7, 0x30A8},  {0x30A9, 0x30AA},  {0x30C3, 0x30C4},  {0x30E3, 0x30E4},  {0x30E5, 0x30E6},
        {0x30E7, 0x30E8},  {0x30EE, 0x30EF},  {0x30F5, 0x30AB},  {0x30F6, 0x30B1},  {0x31F0, 0x30AF},
        {0x31F1, 0x30B7},  {0x31F2, 0x30B9},  {0x31F3, 0x30C8},  {0x31F4, 0x30CC},  {0x31F5, 0x30CF},
        {0x31F6, 0x30D2},  {0x31F7, 0x30D5},  {0x31F8, 0x30D8},  {0x31F9, 0x30DB},  {0x31FA, 0x30E0},
        {0x31FB, 0x30E9},  {0x31FC, 0x30EA},  {0x31FD, 0x30EB},  {0x31FE, 0x30EC},  {0x31FF, 0x30ED},
        {0xFF67, 0xFF71},  {0xFF68, 0xFF72},  {0xFF69, 0xFF73},  {0xFF6A, 0xFF74},  {0xFF6B, 0xFF75},
        {0xFF6C, 0xFF94},  {0xFF6D, 0xFF95},  {0xFF6E, 0xFF96},  {0xFF6F, 0xFF82},  {0x1B132, 0x3053},
        {0x1B150, 0x3090}, {0x1B151, 0x3091}, {0x1B152, 0x3092}, {0x1B155, 0x30B3}, {0x1B164, 0x30F0},
        {0x1B165, 0x30F1}, {0x1B166, 0x30F2}, {0x1B167, 0x30F3},
      });

      auto find = [](char32 character) -> const std::pair<char32, char32> *
      {
        auto it = std::ranges::lower_bound(kanasMap, character, {}, &std::pair<char32, char32>::first);
        return it != kanasMap.end() && it->first == character ? &*it : nullptr;
      };

      bool needsConversion = false;
      for (text::CodePointIterator it(string); !it.AtEnd(); ++it)
      {
        if (find(*it))
        {
          needsConversion = true;
          break;
        }
      }
      if (!needsConversion)
      {
        return utf8_string(string);
      }

      StringBuilder result;
      for (text::CodePointIterator it(string); !it.AtEnd(); ++it)
      {
        if (auto *found = find(*it))
        {
          result.Append(found->second);
        }
        else
        {
          result.Append(*it);
        }
      }
      return krys::move(result).ToString();
    }

    // https://w3c.github.io/mathml-core/#math-auto-transform
    KRYS_NODISCARD utf8_string ConvertToMathAuto(utf8_stringview string) noexcept
    {
      if (!string.empty())
      {
        auto decoded = text::DecodeUTF8(Span<const char8>(string.data(), string.size()));
        if (decoded.IsValid && decoded.Length == string.size())
        {
          char32 transformedCodePoint = MathVariantMapCodePoint(decoded.CodePoint, MathVariant::Italic);
          if (transformedCodePoint != decoded.CodePoint)
          {
            StringBuilder result;
            result.Append(transformedCodePoint);
            return krys::move(result).ToString();
          }
        }
      }
      return utf8_string(string);
    }

    KRYS_NODISCARD bool IsInlineFlowOrEmptyText(const RenderObject &renderer) noexcept
    {
      if (Is<RenderInline>(renderer))
      {
        return true;
      }
      auto *textRenderer = DynamicDowncast<RenderText>(renderer);
      return textRenderer && textRenderer->Text().empty();
    }
  }

  utf8_string Capitalize(utf8_stringview string, utf8_stringview previousCharacter) noexcept
  {
    // Replace NO BREAK SPACE with a normal spaces since ICU does not treat it as a word separator. It takes
    // two bytes in UTF-8, so it becomes two spaces, which keeps the offsets.
    auto replaceNoBreakSpaces = [](utf8_stringview text, utf8_string &output)
    {
      for (size_t i = 0; i < text.size(); ++i)
      {
        if (text[i] == 0xC2 && i + 1 < text.size() && text[i + 1] == 0xA0)
        {
          output += u8"  ";
          ++i;
          continue;
        }
        output.push_back(text[i]);
      }
    };
    utf8_string stringWithPrevious;
    replaceNoBreakSpaces(previousCharacter, stringWithPrevious);
    replaceNoBreakSpaces(string, stringWithPrevious);
    auto previousCharacterLength = static_cast<int32>(previousCharacter.size());

    auto breakIterator = text::WordBreakIterator(stringWithPrevious);
    if (!breakIterator)
    {
      return utf8_string(string);
    }

    StringBuilder result;

    auto startOfWord = static_cast<int32>(breakIterator.First());
    for (auto nextBoundary = breakIterator.Next(); nextBoundary;
         startOfWord = static_cast<int32>(*nextBoundary), nextBoundary = breakIterator.Next())
    {
      auto endOfWord = static_cast<int32>(*nextBoundary);
      // Do not try to titlecase the previous content.
      if (startOfWord >= previousCharacterLength)
      {
        auto capitalizedContentLength =
          CapitalizeCharacter(string, static_cast<size_t>(startOfWord - previousCharacterLength), result);
        auto from = static_cast<size_t>(startOfWord - previousCharacterLength) + capitalizedContentLength;
        auto to = static_cast<size_t>(endOfWord - previousCharacterLength);
        if (from < to)
        {
          result.Append(string.substr(from, to - from));
        }
      }
      else
      {
        // This is previous and continous non-titlecased current content. Only append current content.
        if (endOfWord > previousCharacterLength)
        {
          result.Append(string.substr(0, static_cast<size_t>(endOfWord - previousCharacterLength)));
        }
      }
    }
    return krys::move(result).ToString();
  }

  utf8_string TransformWhiteSpace(const css::ComputedStyle &style, utf8_string text) noexcept
  {
    if (style.WhiteSpaceCollapse() == css::computed::WhiteSpaceCollapse::PreserveSpaces)
    {
      std::ranges::replace_if(
        text, [](char8 character)
        { return character == u8'\t' || character == u8'\n' || character == u8'\r'; }, u8' ');
    }
    return text;
  }

  utf8_string ApplyTextTransform(const css::ComputedStyle &style, utf8_string text,
                                 utf8_stringview previousCharacter) noexcept
  {
    auto transform = style.TextTransform();

    if (transform.IsNone())
    {
      return text;
    }

    // https://w3c.github.io/csswg-drafts/css-text/#text-transform-order
    auto modified = krys::move(text);
    if (transform.Contains(css::computed::TextTransformValue::Capitalize))
    {
      modified = Capitalize(modified, previousCharacter); // FIXME: Need to take locale into account.
    }
    else if (transform.Contains(css::computed::TextTransformValue::Uppercase))
    {
      modified = text::ToUppercase(modified, style.ComputedLocale().GetPlatform().View());
    }
    else if (transform.Contains(css::computed::TextTransformValue::Lowercase))
    {
      modified = text::ToLowercase(modified, style.ComputedLocale().GetPlatform().View());
    }

    if (transform.Contains(css::computed::TextTransformValue::FullWidth))
    {
      modified = ConvertToFullWidth(modified);
    }

    if (transform.Contains(css::computed::TextTransformValue::FullSizeKana))
    {
      modified = ConvertToFullSizeKana(modified);
    }

    if (transform.Contains(css::computed::TextTransformValue::MathAuto))
    {
      modified = ConvertToMathAuto(modified);
    }

    return modified;
  }

  RenderText::RenderText(Type type, Node &node, utf8_string text) noexcept
      : RenderObject(type, node, TypeFlag::IsText, {}), _text(krys::move(text)),
        _containsOnlyASCII(text::IsASCII(utf8_stringview {_text}))
  {
    ComputeFontCodePath();
    krys_debug_assert(IsRenderText());
  }

  RenderText::RenderText(Type type, web::Text &textNode, utf8_string text) noexcept
      : RenderText(type, static_cast<Node &>(textNode), krys::move(text))
  {
  }

  RenderText::RenderText(Type type, Document &document, utf8_string text) noexcept
      : RenderText(type, static_cast<Node &>(document), krys::move(text))
  {
  }

  RenderText::~RenderText() noexcept = default;

  utf8_stringview RenderText::RenderName() const noexcept
  {
    return u8"RenderText";
  }

  layout::InlineTextBox *RenderText::LayoutBox() noexcept
  {
    return Downcast<layout::InlineTextBox>(RenderObject::LayoutBox());
  }

  const layout::InlineTextBox *RenderText::LayoutBox() const noexcept
  {
    return Downcast<layout::InlineTextBox>(RenderObject::LayoutBox());
  }

  void RenderText::InitiateFontLoadingByAccessingGlyphDataAndComputeCanUseSimplifiedTextMeasuring(
    utf8_stringview textContent) noexcept
  {
    const auto &style = Style();
    const auto &fontCascade = style.GetFontCascade();
    // See webkit.org/b/252668
    auto fontVariant = AutoVariant;
    _canUseSimplifiedTextMeasuring = CanUseSimpleFontCodePath();

    auto fontVariantCaps = fontCascade.GetFontDescription().Variants.Caps;
    if (fontVariantCaps == FontVariantCaps::Small || fontVariantCaps == FontVariantCaps::AllSmall
        || fontVariantCaps == FontVariantCaps::Petite || fontVariantCaps == FontVariantCaps::AllPetite)
    {
      // This matches the behavior of ComplexTextController::collectComplexTextRuns(): that function doesn't
      // perform font fallback on the capitalized characters when small caps is enabled, so we shouldn't here
      // either.
      fontVariant = NormalVariant;
      _canUseSimplifiedTextMeasuring = false;
    }

    auto whitespaceIsCollapsed = css::computed::CollapsesWhiteSpace(style.WhiteSpaceCollapse());
    Ref<const Font> primaryFont = fontCascade.PrimaryFont();
    _canUseSimplifiedTextMeasuring =
      *_canUseSimplifiedTextMeasuring && !fontCascade.WordSpacing() && !fontCascade.LetterSpacing()
      && (&FirstLineStyle() == &style || &fontCascade == &FirstLineStyle().GetFontCascade());

    if (*_canUseSimplifiedTextMeasuring)
    {
      // Additional check on the font codepath.
      auto run = TextRun {.Text = textContent, .CharacterScanForCodePath = false};
      _canUseSimplifiedTextMeasuring = fontCascade.GetCodePath(run) == FontCascade::CodePath::Simple;
    }

    _hasPositionDependentContentWidth = false;
    _hasStrongDirectionalityContent = false;
    auto mayHaveStrongDirectionalityContent = !text::IsASCII(textContent);
    // FIXME: Pre-warm glyph loading in FontCascade with the most common range.
    std::bitset<256> hasSeen;
    for (auto it = text::CodePointIterator(textContent); !it.AtEnd(); ++it)
    {
      auto character = *it;
      if (character < 256)
      {
        if (hasSeen.test(character))
        {
          continue;
        }
        hasSeen.set(character);
      }

      _canUseSimplifiedTextMeasuring = *_canUseSimplifiedTextMeasuring
                                       && fontCascade.CanUseSimplifiedTextMeasuring(
                                         character, fontVariant, whitespaceIsCollapsed, *primaryFont);
      _hasPositionDependentContentWidth =
        *_hasPositionDependentContentWidth || character == text::TabCharacter;
      _hasStrongDirectionalityContent = *_hasStrongDirectionalityContent
                                        || (mayHaveStrongDirectionalityContent
                                            && layout::TextUtil::IsStrongDirectionalityCharacter(character));
    }
  }

  void RenderText::ComputeFontCodePath() noexcept
  {
    if (_containsOnlyASCII)
    {
      _fontCodePath = FontCascade::CodePath::Simple;
      return;
    }
    _fontCodePath = CharacterRangeCodePath(_text);
  }

  web::Text *RenderText::TextNode() const noexcept
  {
    return Downcast<web::Text>(GetNode());
  }

  bool RenderText::ComputeUseBackslashAsYenSymbol() const noexcept
  {
    // Only the font decides: documents are UTF-8, and no encoding shows backslashes as yen signs.
    return Style().GetFontCascade().UseBackslashAsYenSymbol();
  }

  void RenderText::StyleDidChange(css::StyleDifference diff, const css::ComputedStyle *oldStyle) noexcept
  {
    // There is no need to ever schedule repaints from a style change of a text run, since
    // we already did this for the parent of the text run.
    // We do have to schedule layouts, though, since a style change can force us to
    // need to relayout.
    if (diff == css::StyleDifferenceResult::Layout)
    {
      SetNeedsLayoutAndPreferredWidthsUpdate();
      _knownToHaveNoOverflowAndNoFallbackFonts = false;
    }

    const auto &newStyle = Style();
    if (!oldStyle)
    {
      InitiateFontLoadingByAccessingGlyphDataAndComputeCanUseSimplifiedTextMeasuring(_text);
    }
    if (oldStyle && !oldStyle->FontCascadeEqual(newStyle))
    {
      _canUseSimplifiedTextMeasuring = null;
    }

    bool needsResetText = false;
    if (!oldStyle)
    {
      _useBackslashAsYenSymbol = ComputeUseBackslashAsYenSymbol();
      needsResetText = _useBackslashAsYenSymbol;
    }
    else if (oldStyle->GetFontCascade().UseBackslashAsYenSymbol()
             != newStyle.GetFontCascade().UseBackslashAsYenSymbol())
    {
      _useBackslashAsYenSymbol = ComputeUseBackslashAsYenSymbol();
      needsResetText = true;
    }

    auto transformsWhiteSpace = [](const css::ComputedStyle &style)
    {
      return style.WhiteSpaceCollapse() == css::computed::WhiteSpaceCollapse::PreserveSpaces;
    };
    needsResetText |= transformsWhiteSpace(newStyle) != (oldStyle && transformsWhiteSpace(*oldStyle));

    auto oldTransform =
      oldStyle ? oldStyle->TextTransform() : css::computed::TextTransform {css::keywords::None {}};
    auto oldSecurity = oldStyle ? oldStyle->TextSecurity() : css::computed::TextSecurity::None;
    if (needsResetText || oldTransform != newStyle.TextTransform() || oldSecurity != newStyle.TextSecurity())
    {
      RenderText::SetText(OriginalText(), true);
    }

    // FIXME: First line change on the block comes in as equal on text.
    auto needsLayoutBoxStyleUpdate =
      LayoutBox()
      && (diff >= css::StyleDifferenceResult::RecompositeLayer || (&Style() != &FirstLineStyle()));
    if (needsLayoutBoxStyleUpdate)
    {
      layout_integration::LineLayout::UpdateStyle(*this);
    }

    SetHorizontalWritingMode(newStyle.GetWritingMode().IsHorizontal());
  }

  void RenderText::WillBeDestroyed() noexcept
  {
    // FIXME: The secure text timer.

    SetInlineWrapperForDisplayContents(nullptr);

    RenderObject::WillBeDestroyed();
  }

  utf8_string RenderText::OriginalText() const noexcept
  {
    return _originalText ? *_originalText : _text;
  }

  bool RenderText::ContainsOnlyCollapsibleWhitespace() const noexcept
  {
    const auto &style = Style();
    return std::ranges::all_of(
      _text, [&](char8 character)
      { return css::computed::IsCollapsibleWhiteSpace(style, static_cast<char16_t>(character)); });
  }

  bool RenderText::ContainsOnlyCSSWhitespace(size_t from, size_t length) const noexcept
  {
    krys_debug_assert(from <= _text.size());
    krys_debug_assert(length <= _text.size());
    krys_debug_assert(from + length <= _text.size());
    return std::all_of(_text.begin() + from, _text.begin() + from + length, [](char8 character)
                       { return character == '\n' || character == ' ' || character == '\t'; });
  }

  utf8_string RenderText::PreviousCharacter() const noexcept
  {
    const RenderObject *previousText = this;
    while ((previousText = previousText->PreviousInPreOrder()))
    {
      if (!previousText->IsInFlow())
      {
        continue;
      }
      if (!IsInlineFlowOrEmptyText(*previousText))
      {
        break;
      }
    }
    auto *renderText = DynamicDowncast<RenderText>(previousText);
    if (!renderText)
    {
      return u8" ";
    }
    const auto &previousString = renderText->Text();
    auto start = previousString.size();
    while (start > 0)
    {
      --start;
      if ((previousString[start] & 0xC0) != 0x80)
      {
        break;
      }
    }
    return previousString.substr(start);
  }

  void RenderText::SetRenderedText(utf8_string newText) noexcept
  {
    auto originalText = OriginalText();

    _text = krys::move(newText);

    if (_useBackslashAsYenSymbol)
    {
      StringBuilder builder;
      for (auto character : _text)
      {
        if (character == u8'\\')
        {
          builder.Append(text::YenSign);
        }
        else
        {
          builder.Append(character);
        }
      }
      _text = krys::move(builder).ToString();
    }

    const auto &style = Style();
    _text = TransformWhiteSpace(style, krys::move(_text));
    if (!style.TextTransform().IsNone())
    {
      _text = ApplyTextTransform(style, krys::move(_text), PreviousCharacter());
    }

    // At rendering time, if certain fonts are used, these characters get swapped out with higher-quality PUA
    // characters. See RenderBlock::updateSecurityDiscCharacters().
    if (style.TextSecurity() == css::computed::TextSecurity::Disc)
    {
      SecureText(text::Bullet);
    }

    _containsOnlyASCII = text::IsASCII(utf8_stringview {_text});
    ComputeFontCodePath();
    _canUseSimplifiedTextMeasuring = null;
    _hasPositionDependentContentWidth = null;
    _hasStrongDirectionalityContent = null;

    if (_text != originalText)
    {
      _originalText = krys::move(originalText);
    }
    else
    {
      _originalText = null;
    }
  }

  void RenderText::SecureText(char32 maskingCharacter) noexcept
  {
    // This hides the text by replacing all the characters with the masking character.
    // FIXME: Revealing the last typed character (the secure text timer).
    StringBuilder masked;
    for (text::CodePointIterator it(utf8_stringview {_text}); !it.AtEnd(); ++it)
    {
      masked.Append(maskingCharacter);
    }
    _text = krys::move(masked).ToString();
  }

  namespace
  {
    void InvalidateLineLayoutPathOnContentChangeIfNeeded(RenderText &renderer, Maybe<size_t> offset,
                                                         size_t oldLength) noexcept
    {
      auto *container = layout_integration::LineLayout::BlockContainer(renderer);
      if (!container)
      {
        return;
      }

      auto *inlineLayout = container->InlineLayout();
      if (!inlineLayout)
      {
        return;
      }

      if (layout_integration::LineLayout::ShouldInvalidateLineLayoutAfterContentChange(*container, renderer,
                                                                                       *inlineLayout))
      {
        container->InvalidateLineLayout(RenderBlockFlow::InvalidationReason::ContentChange);
        return;
      }
      if (!inlineLayout->UpdateTextContent(renderer, offset, oldLength))
      {
        container->InvalidateLineLayout(RenderBlockFlow::InvalidationReason::ContentChange);
      }
    }
  }

  void RenderText::SetTextInternal(utf8_string text, bool force) noexcept
  {
    if (!force && text == OriginalText())
    {
      return;
    }

    _text = text;
    _originalText = null;

    SetRenderedText(krys::move(text));

    SetNeedsLayoutAndPreferredWidthsUpdate();
    if (auto *cache = GetDocument().ExistingAXObjectCache())
    {
      cache->DeferTextChangedIfNeeded(TextNode());
    }
  }

  void RenderText::SetText(utf8_string newContent, bool force) noexcept
  {
    auto isDifferent = newContent != _text;
    SetTextInternal(krys::move(newContent), force);
    if (isDifferent || force)
    {
      InvalidateLineLayoutPathOnContentChangeIfNeeded(*this, {}, {});
    }
  }

  void RenderText::SetTextWithOffset(utf8_string newText, uint32 offset) noexcept
  {
    if (_text == newText)
    {
      return;
    }

    auto oldLength = _text.size();
    SetTextInternal(krys::move(newText), false);
    InvalidateLineLayoutPathOnContentChangeIfNeeded(*this, offset, oldLength);
  }

  utf8_string RenderText::TextWithoutConvertingBackslashToYenSymbol() const noexcept
  {
    if (!_useBackslashAsYenSymbol || Style().TextSecurity() != css::computed::TextSecurity::None)
    {
      return _text;
    }

    if (Style().TextTransform().IsNone())
    {
      return OriginalText();
    }

    return ApplyTextTransform(Style(), OriginalText(), PreviousCharacter());
  }

  void RenderText::SetInlineWrapperForDisplayContents(RenderInline *wrapper) noexcept
  {
    _inlineWrapperForDisplayContents = wrapper;
  }

  namespace
  {
    struct DecodedCodePoint
    {
      char32 CodePoint {0};
      size_t Length {0};
    };

    KRYS_NODISCARD inline DecodedCodePoint DecodeCodePointAt(utf8_stringview text, size_t offset) noexcept
    {
      auto decoded = text::DecodeUTF8(Span<const char8>(text.data() + offset, text.size() - offset));
      return {decoded.CodePoint, static_cast<size_t>(decoded.Length)};
    }

    KRYS_NODISCARD inline bool IsHangablePunctuationAtLineStart(char32 character) noexcept
    {
      return text::IsInGeneralCategory(character,
                                       text::GeneralCategorySet {text::GeneralCategory::OpenPunctuation,
                                                                 text::GeneralCategory::InitialPunctuation,
                                                                 text::GeneralCategory::FinalPunctuation});
    }

    KRYS_NODISCARD inline bool IsHangablePunctuationAtLineEnd(char32 character) noexcept
    {
      return text::IsInGeneralCategory(character,
                                       text::GeneralCategorySet {text::GeneralCategory::ClosePunctuation,
                                                                 text::GeneralCategory::InitialPunctuation,
                                                                 text::GeneralCategory::FinalPunctuation});
    }

    // -webkit-nbsp-mode was dropped, so only a space is a space.
    KRYS_NODISCARD inline bool IsSpaceAccordingToStyle(char32 character) noexcept
    {
      return character == ' ';
    }

    KRYS_NODISCARD inline bool IsCollapsibleWhiteSpace(char32 character,
                                                       const css::ComputedStyle &style) noexcept
    {
      return character <= 0xFFFF
             && css::computed::IsCollapsibleWhiteSpace(style, static_cast<char16_t>(character));
    }

    KRYS_NODISCARD inline float HyphenWidth(const css::ComputedStyle &style, const FontCascade &font) noexcept
    {
      return font.Width(RenderBlock::ConstructTextRun(css::used::HyphenateCharacter(style).View(), style));
    }

    template <typename TMeasureTextCallback>
    KRYS_NODISCARD float
      MeasureTextConsideringPossibleTrailingSpace(bool currentCharacterIsSpace, size_t startIndex,
                                                  size_t wordLength, WordTrailingSpace &wordTrailingSpace,
                                                  HashSet<RefPtr<const Font>> &fallbackFonts,
                                                  TMeasureTextCallback callback) noexcept
    {
      Maybe<float> wordTrailingSpaceWidth;
      if (currentCharacterIsSpace)
      {
        wordTrailingSpaceWidth = wordTrailingSpace.Width(fallbackFonts);
      }
      if (wordTrailingSpaceWidth)
      {
        return callback(startIndex, wordLength + 1) - *wordTrailingSpaceWidth;
      }
      return callback(startIndex, wordLength);
    }
  }

  auto RenderText::LocalRectsForRepaint(RepaintOutlineBounds) const noexcept -> RepaintRects
  {
    LayoutRect overflowRect = LayoutRect(LinesBoundingBox());
    // FIXME: layoutDelta needs to be applied in parts before/after transforms and
    // repaint containers. https://bugs.webkit.org/show_bug.cgi?id=23308
    overflowRect.Move(View().FrameView().LayoutContext().LayoutDelta());

    return RepaintRects {overflowRect};
  }

  namespace
  {
    KRYS_NODISCARD uint32 OffsetForPositionInRun(const inline_iterator::TextBox &textBox, float x) noexcept
    {
      if (textBox.IsLineBreak())
      {
        return 0;
      }

      auto runPosition = x - textBox.LogicalLeftIgnoringInlineDirection();
      if (runPosition > textBox.LogicalWidth())
      {
        return textBox.IsInlineFlipped() ? 0 : textBox.Length();
      }
      if (runPosition < 0)
      {
        return textBox.IsInlineFlipped() ? textBox.Length() : 0;
      }

      if (!textBox.GetWritingMode().IsLogicalLeftLineLeft())
      {
        runPosition = textBox.LogicalWidth() - runPosition;
      }
      return static_cast<uint32>(textBox.GetFontCascade().OffsetForPosition(
        textBox.GetTextRun(inline_iterator::TextRunMode::Editing), runPosition, true));
    }

    enum class ShouldAffinityBeDownstream : uint8
    {
      AlwaysDownstream,
      AlwaysUpstream,
      UpstreamIfPositionIsNotAtStart,
    };

    KRYS_NODISCARD bool
      LineDirectionPointFitsInBox(int32 pointLineDirection, const inline_iterator::TextBoxIterator &textRun,
                                  ShouldAffinityBeDownstream &shouldAffinityBeDownstream) noexcept
    {
      shouldAffinityBeDownstream = ShouldAffinityBeDownstream::AlwaysDownstream;

      // the x coordinate is equal to the left edge of this box
      // the affinity must be downstream so the position doesn't jump back to the previous line
      // except when box is the first box in the line
      if (pointLineDirection <= textRun->LogicalLeft())
      {
        shouldAffinityBeDownstream = !textRun->NextLogicalLeftwardOnLine()
                                       ? ShouldAffinityBeDownstream::UpstreamIfPositionIsNotAtStart
                                       : ShouldAffinityBeDownstream::AlwaysDownstream;
        return true;
      }

      // and the x coordinate is to the left of the right edge of this box
      // check to see if position goes in this box
      if (pointLineDirection < textRun->LogicalRight())
      {
        shouldAffinityBeDownstream = ShouldAffinityBeDownstream::UpstreamIfPositionIsNotAtStart;
        return true;
      }

      // box is first on line
      // and the x coordinate is to the left of the first text box left edge
      if (!textRun->NextLogicalLeftwardOnLineIgnoringLineBreak()
          && pointLineDirection < textRun->LogicalLeft())
      {
        return true;
      }

      if (!textRun->NextLogicalRightwardOnLineIgnoringLineBreak())
      {
        // box is last on line
        // and the x coordinate is to the right of the last text box right edge
        // generate VisiblePosition, use Affinity::Upstream affinity if possible
        shouldAffinityBeDownstream = ShouldAffinityBeDownstream::UpstreamIfPositionIsNotAtStart;
        return true;
      }

      return false;
    }

    KRYS_NODISCARD PositionWithAffinity
      CreatePositionWithAffinityForBox(const inline_iterator::BoxIterator &run, uint32 offset,
                                       ShouldAffinityBeDownstream shouldAffinityBeDownstream) noexcept
    {
      auto affinity = VisiblePosition::DefaultAffinity;
      switch (shouldAffinityBeDownstream)
      {
        case ShouldAffinityBeDownstream::AlwaysDownstream: affinity = Affinity::Downstream; break;
        case ShouldAffinityBeDownstream::AlwaysUpstream:   affinity = Affinity::Upstream; break;
        case ShouldAffinityBeDownstream::UpstreamIfPositionIsNotAtStart:
          affinity = offset > run->MinimumCaretOffset() ? Affinity::Upstream : Affinity::Downstream;
          break;
      }
      return run->Renderer().CreatePositionWithAffinity(static_cast<int32>(offset), affinity);
    }

    KRYS_NODISCARD PositionWithAffinity CreatePositionWithAffinityAfterAdjustingOffsetForBiDi(
      const inline_iterator::TextBoxIterator &run, uint32 offset,
      ShouldAffinityBeDownstream shouldAffinityBeDownstream) noexcept
    {
      if (offset && offset < run->Length())
      {
        return CreatePositionWithAffinityForBox(run, run->Start() + offset, shouldAffinityBeDownstream);
      }

      bool positionIsAtStartOfBox = !offset;
      if (positionIsAtStartOfBox == run->IsLeftToRightDirection())
      {
        // offset is on the left edge

        auto previousRun = run->NextLineLeftwardOnLineIgnoringLineBreak();
        if ((previousRun && previousRun->BidiLevel() == run->BidiLevel())
            || run->Renderer().ContainingBlock()->GetWritingMode().BidiDirection()
                 == run->Direction()) // FIXME: left on 12CBA
        {
          return CreatePositionWithAffinityForBox(run, run->LeftmostCaretOffset(),
                                                  shouldAffinityBeDownstream);
        }

        if (previousRun && previousRun->BidiLevel() > run->BidiLevel())
        {
          // e.g. left of B in aDC12BAb
          auto leftmostRun = previousRun;
          for (; previousRun; previousRun.TraverseLineLeftwardOnLineIgnoringLineBreak())
          {
            if (previousRun->BidiLevel() <= run->BidiLevel())
            {
              break;
            }
            leftmostRun = previousRun;
          }
          return CreatePositionWithAffinityForBox(leftmostRun, leftmostRun->RightmostCaretOffset(),
                                                  shouldAffinityBeDownstream);
        }

        if (!previousRun || previousRun->BidiLevel() < run->BidiLevel())
        {
          // e.g. left of D in aDC12BAb
          inline_iterator::LeafBoxIterator rightmostRun = run;
          for (auto nextRun = run->NextLineRightwardOnLineIgnoringLineBreak(); nextRun;
               nextRun.TraverseLineRightwardOnLineIgnoringLineBreak())
          {
            if (nextRun->BidiLevel() < run->BidiLevel())
            {
              break;
            }
            rightmostRun = nextRun;
          }
          return CreatePositionWithAffinityForBox(rightmostRun,
                                                  run->IsLeftToRightDirection()
                                                    ? rightmostRun->MaximumCaretOffset()
                                                    : rightmostRun->MinimumCaretOffset(),
                                                  shouldAffinityBeDownstream);
        }

        return CreatePositionWithAffinityForBox(run, run->RightmostCaretOffset(), shouldAffinityBeDownstream);
      }

      auto nextRun = run->NextLineRightwardOnLineIgnoringLineBreak();
      if ((nextRun && nextRun->BidiLevel() == run->BidiLevel())
          || run->Renderer().ContainingBlock()->GetWritingMode().BidiDirection() == run->Direction())
      {
        return CreatePositionWithAffinityForBox(run, run->RightmostCaretOffset(), shouldAffinityBeDownstream);
      }

      // offset is on the right edge
      if (nextRun && nextRun->BidiLevel() > run->BidiLevel())
      {
        // e.g. right of C in aDC12BAb
        auto rightmostRun = nextRun;
        for (; nextRun; nextRun.TraverseLineRightwardOnLineIgnoringLineBreak())
        {
          if (nextRun->BidiLevel() <= run->BidiLevel())
          {
            break;
          }
          rightmostRun = nextRun;
        }

        return CreatePositionWithAffinityForBox(rightmostRun, rightmostRun->LeftmostCaretOffset(),
                                                shouldAffinityBeDownstream);
      }

      if (!nextRun || nextRun->BidiLevel() < run->BidiLevel())
      {
        // e.g. right of A in aDC12BAb
        inline_iterator::LeafBoxIterator leftmostRun = run;
        for (auto previousRun = run->NextLineLeftwardOnLineIgnoringLineBreak(); previousRun;
             previousRun.TraverseLineLeftwardOnLineIgnoringLineBreak())
        {
          if (previousRun->BidiLevel() < run->BidiLevel())
          {
            break;
          }
          leftmostRun = previousRun;
        }

        return CreatePositionWithAffinityForBox(leftmostRun,
                                                run->IsLeftToRightDirection()
                                                  ? leftmostRun->MinimumCaretOffset()
                                                  : leftmostRun->MaximumCaretOffset(),
                                                shouldAffinityBeDownstream);
      }

      return CreatePositionWithAffinityForBox(run, run->LeftmostCaretOffset(), shouldAffinityBeDownstream);
    }
  }

  PositionWithAffinity RenderText::PositionForPoint(const LayoutPoint &point, HitTestSource,
                                                    const RenderFragmentContainer * /*fragment*/) noexcept
  {
    auto firstRun = inline_iterator::LineLeftmostTextBoxFor(*this);

    if (!firstRun || Text().empty())
    {
      return CreatePositionWithAffinity(0, Affinity::Downstream);
    }

    auto logicalPoint =
      firstRun->IsHorizontal() ? LayoutPoint {point.X(), point.Y()} : LayoutPoint {point.Y(), point.X()};
    bool blocksAreFlipped = GetWritingMode().IsBlockFlipped();

    inline_iterator::TextBoxIterator lastRun;
    for (auto run = firstRun; run; run.TraverseNextTextBox())
    {
      if (run->IsLineBreak() && !run->NextLineLeftwardOnLine() && run->NextLineRightwardOnLine()
          && !run->NextLineRightwardOnLine()->IsLineBreak())
      {
        run.TraverseNextTextBox();
      }

      auto lineBox = run->GetLineBox();
      auto top =
        LayoutUnit {std::min(inline_iterator::PreviousLineBoxContentBottomOrBorderAndPadding(*lineBox),
                             lineBox->ContentLogicalTop())};
      if (logicalPoint.Y() > top || (!blocksAreFlipped && logicalPoint.Y() == top))
      {
        auto bottom = LayoutUnit {LineSelection::LogicalBottom(*lineBox)};
        if (auto nextLineBox = lineBox->Next())
        {
          bottom = std::min(bottom, LayoutUnit {nextLineBox->ContentLogicalTop()});
        }

        if (logicalPoint.Y() < bottom || (blocksAreFlipped && logicalPoint.Y() == bottom))
        {
          ShouldAffinityBeDownstream shouldAffinityBeDownstream;
          if (LineDirectionPointFitsInBox(logicalPoint.X().ToInt(), run, shouldAffinityBeDownstream))
          {
            return CreatePositionWithAffinityAfterAdjustingOffsetForBiDi(
              run, OffsetForPositionInRun(*run, logicalPoint.X()), shouldAffinityBeDownstream);
          }
        }
      }
      lastRun = run;
    }

    if (lastRun)
    {
      ShouldAffinityBeDownstream shouldAffinityBeDownstream;
      (void)LineDirectionPointFitsInBox(logicalPoint.X().ToInt(), lastRun, shouldAffinityBeDownstream);
      return CreatePositionWithAffinityAfterAdjustingOffsetForBiDi(
        lastRun, OffsetForPositionInRun(*lastRun, logicalPoint.X()) + lastRun->Start(),
        shouldAffinityBeDownstream);
    }
    return CreatePositionWithAffinity(0, Affinity::Downstream);
  }

  int32 RenderText::CaretMinOffset() const noexcept
  {
    auto first = inline_iterator::LineLeftmostTextBoxFor(*this);
    if (!first)
    {
      return 0;
    }

    int32 minOffset = static_cast<int32>(first->Start());
    for (auto box = first; box.TraverseNextTextBox();)
    {
      minOffset = std::min<int32>(minOffset, static_cast<int32>(box->Start()));
    }

    return minOffset;
  }

  int32 RenderText::CaretMaxOffset() const noexcept
  {
    auto first = inline_iterator::LineLeftmostTextBoxFor(*this);
    if (!first)
    {
      return static_cast<int32>(Text().length());
    }

    int32 maxOffset = static_cast<int32>(first->End());
    for (auto box = first; box.TraverseNextTextBox();)
    {
      maxOffset = std::max<int32>(maxOffset, static_cast<int32>(box->End()));
    }

    return maxOffset;
  }

  uint32 RenderText::CountRenderedCharacterOffsetsUntil(uint32 offset) const noexcept
  {
    uint32 result = 0;
    for (auto &run : inline_iterator::TextBoxesFor(*this))
    {
      auto start = run.Start();
      auto length = run.Length();
      if (offset < start)
      {
        return result;
      }
      if (offset <= start + length)
      {
        result += offset - start;
        return result;
      }
      result += length;
    }
    return result;
  }

  namespace
  {
    enum class OffsetType : bool
    {
      Character,
      Caret,
    };

    KRYS_NODISCARD bool ContainsOffset(const RenderText &text, uint32 offset, OffsetType type) noexcept
    {
      for (auto [box, orderCache] = inline_iterator::FirstTextBoxInLogicalOrderFor(text); box;
           box = inline_iterator::NextTextBoxInLogicalOrder(box, orderCache))
      {
        auto start = box->Start();
        if (offset < start)
        {
          return false;
        }
        auto end = box->End();
        if (offset >= start && offset <= end)
        {
          if (offset == end && (type == OffsetType::Character || box->IsLineBreak()))
          {
            continue;
          }
          if (type == OffsetType::Character)
          {
            return true;
          }
          // Return false for offsets inside composed characters.
          return !offset
                 || static_cast<int32>(offset)
                      == text.NextOffset(text.PreviousOffset(static_cast<int32>(offset)));
        }
      }
      return false;
    }
  }

  bool RenderText::ContainsRenderedCharacterOffset(uint32 offset) const noexcept
  {
    return ContainsOffset(*this, offset, OffsetType::Character);
  }

  bool RenderText::ContainsCaretOffset(uint32 offset) const noexcept
  {
    return ContainsOffset(*this, offset, OffsetType::Caret);
  }

  int32 RenderText::PreviousOffset(int32 current) const noexcept
  {
    if (_containsOnlyASCII)
    {
      return current - 1;
    }

    text::TextBreakIterator iterator(_text, text::TextBreakUnit::GraphemeCluster);
    auto preceding = iterator.Preceding(static_cast<uint32>(current));
    return preceding ? static_cast<int32>(*preceding) : current - 1;
  }

  int32 RenderText::PreviousOffsetForBackwardDeletion(int32 current) const noexcept
  {
    text::TextBreakIterator iterator(_text, text::TextBreakUnit::GraphemeCluster);
    auto preceding = iterator.Preceding(static_cast<uint32>(current));
    return preceding ? static_cast<int32>(*preceding) : 0;
  }

  int32 RenderText::NextOffset(int32 current) const noexcept
  {
    if (_containsOnlyASCII)
    {
      return current + 1;
    }

    text::TextBreakIterator iterator(_text, text::TextBreakUnit::GraphemeCluster);
    auto following = iterator.Following(static_cast<uint32>(current));
    return following ? static_cast<int32>(*following) : current + 1;
  }

  RectI RenderText::LinesBoundingBox() const noexcept
  {
    auto firstTextBox = inline_iterator::LineLeftmostTextBoxFor(*this);
    if (!firstTextBox)
    {
      return {};
    }

    auto boundingBox = firstTextBox->VisualRectIgnoringBlockDirection();
    for (auto textBox = firstTextBox; ++textBox;)
    {
      boundingBox.UniteEvenIfEmpty(textBox->VisualRectIgnoringBlockDirection());
    }

    return EnclosingRectI(boundingBox);
  }

  PointI RenderText::FirstRunLocation() const noexcept
  {
    auto first = inline_iterator::LineLeftmostTextBoxFor(*this);
    if (!first)
    {
      return {};
    }
    return PointI {first->VisualRectIgnoringBlockDirection().Location()};
  }

  namespace
  {
    /// @brief Combined text's width: one em.
    KRYS_NODISCARD Maybe<float> CombineTextWidth(const RenderText &renderer, const FontCascade &fontCascade,
                                                 const css::ComputedStyle &style) noexcept
    {
      if (style.TextCombine() == css::computed::TextCombineUpright::None)
      {
        return null;
      }
      auto *combineTextRenderer = DynamicDowncast<RenderCombineText>(renderer);
      if (!combineTextRenderer || !combineTextRenderer->IsCombined())
      {
        return null;
      }
      return combineTextRenderer->CombinedTextWidth(fontCascade);
    }
  }

  float RenderText::WidthFromCache(const FontCascade &fontCascade, size_t start, size_t length, float xPos,
                                   HashSet<RefPtr<const Font>> *fallbackFonts, GlyphOverflow *glyphOverflow,
                                   const css::ComputedStyle &style) const noexcept
  {
    if (auto width = CombineTextWidth(*this, fontCascade, style))
    {
      return *width;
    }
    auto run = RenderBlock::ConstructTextRun(*this, start, length, style);
    run.CharacterScanForCodePath = !CanUseSimpleFontCodePath();
    run.TabSize =
      css::UsedTabSize(style.TabSize(), css::computed::CollapsesWhiteSpace(style.WhiteSpaceCollapse()),
                       style.UsedZoomForLength());
    run.XPos = xPos;
    return fontCascade.Width(run, fallbackFonts, glyphOverflow);
  }

  float RenderText::WidthFromCacheConsideringPossibleTrailingSpace(
    const css::ComputedStyle &style, const FontCascade &font, size_t startIndex, size_t wordLength,
    float xPos, bool currentCharacterIsSpace, WordTrailingSpace &wordTrailingSpace,
    HashSet<RefPtr<const Font>> &fallbackFonts, GlyphOverflow &glyphOverflow) const noexcept
  {
    return MeasureTextConsideringPossibleTrailingSpace(
      currentCharacterIsSpace, startIndex, wordLength, wordTrailingSpace, fallbackFonts,
      [&](size_t from, size_t length)
      { return WidthFromCache(font, from, length, xPos, &fallbackFonts, &glyphOverflow, style); });
  }

  float RenderText::HangablePunctuationStartWidth(size_t index) const noexcept
  {
    if (index >= _text.size())
    {
      return 0;
    }

    auto [character, characterLength] = DecodeCodePointAt(_text, index);
    if (!IsHangablePunctuationAtLineStart(character))
    {
      return 0;
    }

    auto &style = Style();
    return WidthFromCache(style.GetFontCascade(), index, characterLength, 0, nullptr, nullptr, style);
  }

  float RenderText::HangablePunctuationEndWidth(size_t index) const noexcept
  {
    if (index >= _text.size())
    {
      return 0;
    }

    auto [character, characterLength] = DecodeCodePointAt(_text, index);
    if (!IsHangablePunctuationAtLineEnd(character))
    {
      return 0;
    }

    auto &style = Style();
    return WidthFromCache(style.GetFontCascade(), index, characterLength, 0, nullptr, nullptr, style);
  }

  size_t RenderText::FirstCharacterIndexStrippingSpaces() const noexcept
  {
    if (!css::computed::CollapsesWhiteSpace(Style().WhiteSpaceCollapse()))
    {
      return 0;
    }

    size_t i = 0;
    for (auto length = _text.size(); i < length; ++i)
    {
      if (_text[i] != ' '
          && (_text[i] != '\n' || css::computed::PreservesNewlines(Style().WhiteSpaceCollapse()))
          && _text[i] != '\t')
      {
        break;
      }
    }
    return i;
  }

  bool RenderText::IsHangableStopOrComma(char32 c) noexcept
  {
    return c == 0x002C || c == 0x002E || c == 0x060C || c == 0x06D4 || c == 0x3001 || c == 0x3002
           || c == 0xFF0C || c == 0xFF0E || c == 0xFE50 || c == 0xFE51 || c == 0xFE52 || c == 0xFF61
           || c == 0xFF64;
  }

  size_t RenderText::LastCharacterIndexStrippingSpaces() const noexcept
  {
    if (_text.empty())
    {
      return 0;
    }

    if (!css::computed::CollapsesWhiteSpace(Style().WhiteSpaceCollapse()))
    {
      // The start of the last code point.
      auto position = _text.size() - 1;
      while (position && text::IsTrailingUTF8(_text[position]))
      {
        --position;
      }
      return position;
    }

    auto i = static_cast<ptrdiff_t>(_text.size()) - 1;
    for (; i >= 0; --i)
    {
      if (_text[i] != ' '
          && (_text[i] != '\n' || css::computed::PreservesNewlines(Style().WhiteSpaceCollapse()))
          && _text[i] != '\t')
      {
        break;
      }
    }
    // The start of that code point.
    while (i > 0 && text::IsTrailingUTF8(_text[i]))
    {
      --i;
    }
    return static_cast<size_t>(std::max<ptrdiff_t>(i, 0));
  }

  RenderText::Widths RenderText::TrimmedPreferredWidths(float leadWidth, bool &stripFrontSpaces) noexcept
  {
    auto &style = Style();
    bool collapseWhiteSpace = css::computed::CollapsesWhiteSpace(style.WhiteSpaceCollapse());

    if (!collapseWhiteSpace)
    {
      stripFrontSpaces = false;
    }

    if (_hasTab || NeedsPreferredLogicalWidthsUpdate() || !_minWidth || !_maxWidth)
    {
      ComputePreferredLogicalWidths(leadWidth, !_minWidth || !_maxWidth);
    }

    Widths widths;

    widths.BeginWS = !stripFrontSpaces && _hasBeginWS;
    widths.EndWS = _hasEndWS;

    auto length = _text.size();

    if (!length
        || (stripFrontSpaces
            && std::ranges::all_of(_text,
                                   [](char8 character) { return text::IsASCIIWhitespace(character); })))
    {
      return widths;
    }

    widths.EndZeroSpace = text::LastCodePoint(_text) == text::ZeroWidthSpace;

    widths.Min = _minWidth.value_or(-1);
    widths.Max = _maxWidth.value_or(-1);

    widths.BeginMin = _beginMinWidth;
    widths.EndMin = _endMinWidth;

    widths.HasBreakableChar = _hasBreakableChar;
    widths.HasBreak = _hasBreak;
    widths.EndsWithBreak = _hasBreak && _text[length - 1] == '\n';

    if (_text[0] == ' ' || (_text[0] == '\n' && !css::computed::PreservesNewlines(style.WhiteSpaceCollapse()))
        || _text[0] == '\t')
    {
      auto &font = style.GetFontCascade(); // FIXME: This ignores first-line.
      if (stripFrontSpaces)
      {
        widths.Max -= font.Width(RenderBlock::ConstructTextRun(u8" ", style));
      }
      else
      {
        widths.Max += font.WordSpacing();
      }
    }

    stripFrontSpaces = collapseWhiteSpace && _hasEndWS;

    if (style.TextWrapMode() == css::computed::TextWrapMode::NoWrap || widths.Min > widths.Max)
    {
      widths.Min = widths.Max;
    }

    // Compute our max widths by scanning the string for newlines.
    if (widths.HasBreak)
    {
      auto &font = style.GetFontCascade(); // FIXME: This ignores first-line.
      bool firstLine = true;
      widths.BeginMax = widths.Max;
      widths.EndMax = widths.Max;
      for (size_t i = 0; i < length; i++)
      {
        size_t lineLength = 0;
        while (i + lineLength < length && _text[i + lineLength] != '\n')
        {
          lineLength++;
        }

        if (lineLength)
        {
          widths.EndMax =
            WidthFromCache(font, i, lineLength, leadWidth + widths.EndMax, nullptr, nullptr, style);
          if (firstLine)
          {
            firstLine = false;
            leadWidth = 0;
            widths.BeginMax = widths.EndMax;
          }
          i += lineLength;
        }
        else if (firstLine)
        {
          widths.BeginMax = 0;
          firstLine = false;
          leadWidth = 0;
        }

        if (i == length - 1)
        {
          // A <pre> run that ends with a newline, as in, e.g.,
          // <pre>Some text\n\n<span>More text</pre>
          widths.EndMax = 0;
        }
      }
    }

    return widths;
  }

  float RenderText::MinLogicalWidth() const noexcept
  {
    if (NeedsPreferredLogicalWidthsUpdate() || !_minWidth)
    {
      const_cast<RenderText &>(*this).ComputePreferredLogicalWidths(0, !NeedsPreferredLogicalWidthsUpdate());
    }

    return *_minWidth;
  }

  float RenderText::MaxLogicalWidth() const noexcept
  {
    if (NeedsPreferredLogicalWidthsUpdate() || !_maxWidth)
    {
      const_cast<RenderText &>(*this).ComputePreferredLogicalWidths(0, !NeedsPreferredLogicalWidthsUpdate());
    }

    return *_maxWidth;
  }

  void RenderText::ComputePreferredLogicalWidths(float leadWidth, bool forcedMinMaxWidthComputation) noexcept
  {
    HashSet<RefPtr<const Font>> fallbackFonts;
    GlyphOverflow glyphOverflow;
    ComputePreferredLogicalWidths(leadWidth, fallbackFonts, glyphOverflow, forcedMinMaxWidthComputation);
    if (fallbackFonts.empty() && glyphOverflow.IsEmpty())
    {
      _knownToHaveNoOverflowAndNoFallbackFonts = true;
    }
  }

  float RenderText::MaxWordFragmentWidth(const css::ComputedStyle &style, const FontCascade &font,
                                         utf8_stringview word, size_t minimumPrefixLength,
                                         size_t minimumSuffixLength, bool currentCharacterIsSpace,
                                         size_t characterIndex, float xPos, float entireWordWidth,
                                         WordTrailingSpace &wordTrailingSpace,
                                         HashSet<RefPtr<const Font>> &fallbackFonts,
                                         GlyphOverflow &glyphOverflow) noexcept
  {
    size_t suffixStart = 0;
    if (word.size() <= minimumSuffixLength)
    {
      return entireWordWidth;
    }

    List<size_t> hyphenLocations;
    krys_debug_assert(word.size() >= minimumSuffixLength);
    auto hyphenLocation = word.size() - minimumSuffixLength;
    auto locale = style.ComputedLocale().GetPlatform();
    while ((hyphenLocation = text::LastHyphenLocation(word, hyphenLocation, locale))
           >= std::max<size_t>(minimumPrefixLength, 1))
    {
      hyphenLocations.push_back(hyphenLocation);
    }

    if (hyphenLocations.empty())
    {
      return entireWordWidth;
    }

    std::ranges::reverse(hyphenLocations);

    // Consider the word "ABC-DEF-GHI" (where the '-' characters are hyphenation opportunities). We want to
    // measure the width of "ABC-" and "DEF-", but not "GHI-". Instead, we should measure "GHI" the same way
    // we measure regular unhyphenated words (by using wordTrailingSpace). Therefore, this function is split
    // up into two parts - one that measures each prefix, and one that measures the single last suffix.

    // FIXME: Breaking the string at these places in the middle of words doesn't work with complex text.
    float minimumFragmentWidthToConsider = font.Size() * 5 / 4 + HyphenWidth(style, font);
    float maxFragmentWidth = 0;
    for (auto location : hyphenLocations)
    {
      auto fragmentLength = location - suffixStart;
      auto fragmentWithHyphen = utf8_string {word.substr(suffixStart, fragmentLength)};
      fragmentWithHyphen += css::used::HyphenateCharacter(style).View();

      auto run = RenderBlock::ConstructTextRun(fragmentWithHyphen, style);
      run.CharacterScanForCodePath = !CanUseSimpleFontCodePath();
      float fragmentWidth = font.Width(run, &fallbackFonts, &glyphOverflow);

      // Narrow prefixes are ignored.
      if (fragmentWidth <= minimumFragmentWidthToConsider)
      {
        continue;
      }

      suffixStart += fragmentLength;
      maxFragmentWidth = std::max(maxFragmentWidth, fragmentWidth);
    }

    if (!suffixStart)
    {
      // We didn't find any hyphenation opportunities that we're willing to actually use.
      // Therefore, the width of the maximum fragment is just ... the width of the entire word.
      return entireWordWidth;
    }

    auto suffixWidth = WidthFromCacheConsideringPossibleTrailingSpace(
      style, font, characterIndex + suffixStart, word.size() - suffixStart, xPos, currentCharacterIsSpace,
      wordTrailingSpace, fallbackFonts, glyphOverflow);
    return std::max(maxFragmentWidth, suffixWidth);
  }

  void RenderText::ComputePreferredLogicalWidths(float leadWidth, HashSet<RefPtr<const Font>> &fallbackFonts,
                                                 GlyphOverflow &glyphOverflow, bool) noexcept
  {
    _minWidth = 0.f;
    _beginMinWidth = 0;
    _endMinWidth = 0;
    _maxWidth = 0.f;

    float currMaxWidth = 0;
    _hasBreakableChar = false;
    _hasBreak = false;
    _hasTab = false;
    _hasBeginWS = false;
    _hasEndWS = false;

    auto &style = Style();
    auto &font = style.GetFontCascade(); // FIXME: This ignores first-line.
    float wordSpacing = font.WordSpacing();
    auto string = utf8_stringview {_text};
    auto length = string.size();
    auto iteratorMode = layout::TextUtil::LineBreakIteratorMode(style.LineBreak());
    auto contentAnalysis = layout::TextUtil::GetContentAnalysis(style.WordBreak());
    text::CachedLineBreakIteratorFactory lineBreakIteratorFactory(
      string, style.ComputedLocale().GetPlatform(), iteratorMode);
    bool needsWordSpacing = false;
    bool ignoringSpaces = false;
    bool isSpace = false;
    bool firstWord = true;
    bool firstLine = true;
    Maybe<uint32> nextBreakable;
    size_t lastWordBoundary = 0;

    WordTrailingSpace wordTrailingSpace(style);
    // If automatic hyphenation is allowed, we keep track of the width of the widest word (or word
    // fragment) encountered so far, and only try hyphenating words that are wider.
    float maxWordWidth = std::numeric_limits<float>::max();
    size_t minimumPrefixLength = 0;
    size_t minimumSuffixLength = 0;
    if (style.Hyphens() == css::computed::Hyphens::Auto
        && text::CanHyphenate(style.ComputedLocale().GetPlatform()))
    {
      maxWordWidth = 0;

      // Map `auto` before and after limits (`hyphenate-limit-chars`) to 2.
      auto before = style.HyphenateLimitChars().Before.TryValue();
      minimumPrefixLength = before ? static_cast<size_t>(before->Value) : 2;
      auto after = style.HyphenateLimitChars().After.TryValue();
      minimumSuffixLength = after ? static_cast<size_t>(after->Value) : 2;
    }

    Maybe<LayoutUnit> firstGlyphLeftOverflow;

    // -webkit-nbsp-mode was dropped, so no-break spaces never break.
    bool breakNBSP = false;

    bool breakAnywhere = style.LineBreak() == css::computed::LineBreak::Anywhere
                         && style.TextWrapMode() != css::computed::TextWrapMode::NoWrap;
    // Note the deliberate omission of word-wrap/overflow-wrap's break-word value from this breakAll check.
    // Those do not affect minimum preferred sizes. Note that break-word is a non-standard value for
    // word-break, but we support it as though it means break-all.
    bool breakAll = (style.WordBreak() == css::computed::WordBreak::BreakAll
                     || style.WordBreak() == css::computed::WordBreak::BreakWord
                     || style.OverflowWrap() == css::computed::OverflowWrap::Anywhere)
                    && style.TextWrapMode() != css::computed::TextWrapMode::NoWrap;
    bool keepAllWords = style.WordBreak() == css::computed::WordBreak::KeepAll;
    bool canUseLineBreakShortcut = iteratorMode == text::TextBreakLineBehavior::Default
                                   && contentAnalysis == layout::TextUtil::ContentAnalysis::Mechanical;

    size_t i = 0;
    while (i < length)
    {
      auto [c, characterLength] = DecodeCodePointAt(string, i);

      bool previousCharacterIsSpace = isSpace;

      bool isNewline = false;
      if (c == '\n')
      {
        if (css::computed::PreservesNewlines(style.WhiteSpaceCollapse()))
        {
          _hasBreak = true;
          isNewline = true;
          isSpace = false;
        }
        else
        {
          isSpace = true;
        }
      }
      else if (c == '\t')
      {
        if (!css::computed::CollapsesWhiteSpace(style.WhiteSpaceCollapse()))
        {
          _hasTab = true;
          isSpace = false;
        }
        else
        {
          isSpace = true;
        }
      }
      else
      {
        isSpace = c == ' ';
      }

      if ((isSpace || isNewline) && !i)
      {
        _hasBeginWS = true;
      }
      if ((isSpace || isNewline) && i + characterLength == length)
      {
        _hasEndWS = true;
      }

      ignoringSpaces |=
        css::computed::CollapsesWhiteSpace(style.WhiteSpaceCollapse()) && previousCharacterIsSpace && isSpace;
      ignoringSpaces &= isSpace;

      // Ignore spaces and soft hyphens
      if (ignoringSpaces)
      {
        krys_debug_assert(lastWordBoundary == i);
        lastWordBoundary += characterLength;
        i += characterLength;
        continue;
      }
      if (c == text::SoftHyphen && style.Hyphens() != css::computed::Hyphens::None)
      {
        krys_debug_assert(i >= lastWordBoundary);
        currMaxWidth += WidthFromCache(font, lastWordBoundary, i - lastWordBoundary, leadWidth + currMaxWidth,
                                       &fallbackFonts, &glyphOverflow, style);
        if (!firstGlyphLeftOverflow)
        {
          firstGlyphLeftOverflow = glyphOverflow.Left;
        }
        lastWordBoundary = i + characterLength;
        i += characterLength;
        continue;
      }

      bool hasBreak =
        breakAll
        || BreakablePositions::IsBreakable(lineBreakIteratorFactory, static_cast<uint32>(i), nextBreakable,
                                           breakNBSP, canUseLineBreakShortcut, keepAllWords, breakAnywhere);
      bool betweenWords = true;
      auto j = i;
      while (c != '\n' && !IsSpaceAccordingToStyle(c) && c != '\t' && c != text::ZeroWidthSpace
             && (c != text::SoftHyphen || style.Hyphens() == css::computed::Hyphens::None))
      {
        auto previousCharacter = c;
        j += DecodeCodePointAt(string, j).Length;
        if (j == length)
        {
          break;
        }
        c = DecodeCodePointAt(string, j).CodePoint;
        if (BreakablePositions::IsBreakable(lineBreakIteratorFactory, static_cast<uint32>(j), nextBreakable,
                                            breakNBSP, canUseLineBreakShortcut, keepAllWords, breakAnywhere)
            && previousCharacter != text::SoftHyphen)
        {
          break;
        }
        if (breakAll)
        {
          // FIXME: This code is ultra wrong.
          // The spec says "word-break: break-all: Any typographic letter units are treated as ID(“ideographic
          // characters”) for the purpose of line-breaking." The spec describes how a "typographic letter
          // unit" is a cluster, not a code point:
          // https://drafts.csswg.org/css-text-3/#typographic-character-unit
          betweenWords = false;
          break;
        }
      }

      auto wordLength = j - i;
      if (wordLength)
      {
        float currMinWidth = 0;
        bool isTrailingSpace = (j < length) && IsSpaceAccordingToStyle(c);
        float w = WidthFromCacheConsideringPossibleTrailingSpace(
          style, font, i, wordLength, leadWidth + currMaxWidth, isTrailingSpace, wordTrailingSpace,
          fallbackFonts, glyphOverflow);
        if (c == text::SoftHyphen && style.Hyphens() != css::computed::Hyphens::None)
        {
          currMinWidth = HyphenWidth(style, font);
        }

        if (w > maxWordWidth)
        {
          auto maxFragmentWidth = MaxWordFragmentWidth(
            style, font, string.substr(i, wordLength), minimumPrefixLength, minimumSuffixLength,
            isTrailingSpace, i, leadWidth + currMaxWidth, w, wordTrailingSpace, fallbackFonts, glyphOverflow);
          // This, when combined with "currMinWidth += w" below, has the effect of executing
          // "currMinWidth += maxFragmentWidth" instead.
          currMinWidth += maxFragmentWidth - w;
          maxWordWidth = std::max(maxWordWidth, maxFragmentWidth);
        }

        if (!firstGlyphLeftOverflow)
        {
          firstGlyphLeftOverflow = glyphOverflow.Left;
        }
        currMinWidth += w;
        if (betweenWords)
        {
          if (lastWordBoundary == i)
          {
            currMaxWidth += w;
          }
          else
          {
            krys_debug_assert(j >= lastWordBoundary);
            currMaxWidth += WidthFromCache(font, lastWordBoundary, j - lastWordBoundary,
                                           leadWidth + currMaxWidth, &fallbackFonts, &glyphOverflow, style);
          }
          lastWordBoundary = j;
        }

        bool isCollapsibleWhiteSpace = (j < length) && IsCollapsibleWhiteSpace(c, style);
        if (j < length && style.TextWrapMode() != css::computed::TextWrapMode::NoWrap)
        {
          _hasBreakableChar = true;
        }

        // Add in wordSpacing to our currMaxWidth, but not if this is the last word on a line or the
        // last word in the run.
        if ((isTrailingSpace || isCollapsibleWhiteSpace) && !ContainsOnlyCSSWhitespace(j, length - j))
        {
          currMaxWidth += wordSpacing;
        }

        if (firstWord)
        {
          firstWord = false;
          // If the first character in the run is breakable, then we consider ourselves to have a beginning
          // minimum width of 0, since a break could occur right before our run starts, preventing us from
          // ever being appended to a previous text run when considering the total minimum width of the
          // containing block.
          if (hasBreak)
          {
            _hasBreakableChar = true;
          }
          _beginMinWidth = hasBreak ? 0 : currMinWidth;
        }
        _endMinWidth = currMinWidth;

        _minWidth = std::max(currMinWidth, *_minWidth);

        i = j;
      }
      else
      {
        // Nowrap can never be broken, so don't bother setting the
        // breakable character boolean. Pre can only be broken if we encounter a newline.
        if (style.TextWrapMode() != css::computed::TextWrapMode::NoWrap || isNewline)
        {
          _hasBreakableChar = true;
        }

        if (isNewline)
        {
          // Only set if preserveNewline was true and we saw a newline.
          if (firstLine)
          {
            firstLine = false;
            leadWidth = 0;
            if (style.TextWrapMode() == css::computed::TextWrapMode::NoWrap)
            {
              _beginMinWidth = currMaxWidth;
            }
          }

          if (currMaxWidth > *_maxWidth)
          {
            _maxWidth = currMaxWidth;
          }
          currMaxWidth = 0;
        }
        else
        {
          auto run = RenderBlock::ConstructTextRun(*this, i, characterLength, style);
          run.TabSize =
            css::UsedTabSize(style.TabSize(), css::computed::CollapsesWhiteSpace(style.WhiteSpaceCollapse()),
                             style.UsedZoomForLength());
          run.XPos = leadWidth + currMaxWidth;

          currMaxWidth += font.Width(run, &fallbackFonts);
          glyphOverflow.Right = 0_lu;
          needsWordSpacing = isSpace && !previousCharacterIsSpace && i + characterLength == length;
        }
        krys_debug_assert(lastWordBoundary == i);
        lastWordBoundary += characterLength;
        i += characterLength;
      }
    }

    glyphOverflow.Left = firstGlyphLeftOverflow.value_or(glyphOverflow.Left);

    if ((needsWordSpacing && length > 1) || (ignoringSpaces && !firstWord))
    {
      currMaxWidth += wordSpacing;
    }

    _maxWidth = std::max(currMaxWidth, *_maxWidth);

    if (style.TextWrapMode() == css::computed::TextWrapMode::NoWrap)
    {
      _minWidth = _maxWidth;
    }

    if ((style.WhiteSpaceCollapse() == css::computed::WhiteSpaceCollapse::Preserve
         || style.WhiteSpaceCollapse() == css::computed::WhiteSpaceCollapse::PreserveSpaces)
        && style.TextWrapMode() == css::computed::TextWrapMode::NoWrap)
    {
      if (firstLine)
      {
        _beginMinWidth = *_maxWidth;
      }
      _endMinWidth = currMaxWidth;
    }

    ClearNeedsPreferredWidthsUpdate();
  }

  float RenderText::Width(size_t from, size_t length, float xPos, bool firstLine,
                          HashSet<RefPtr<const Font>> *fallbackFonts,
                          GlyphOverflow *glyphOverflow) const noexcept
  {
    if (from >= _text.size())
    {
      return 0;
    }

    if (from + length > _text.size())
    {
      length = _text.size() - from;
    }

    auto &lineStyle = firstLine ? FirstLineStyle() : Style();
    return Width(from, length, lineStyle.GetFontCascade(), xPos, fallbackFonts, glyphOverflow);
  }

  float RenderText::Width(size_t from, size_t length, const FontCascade &fontCascade, float xPos,
                          HashSet<RefPtr<const Font>> *fallbackFonts,
                          GlyphOverflow *glyphOverflow) const noexcept
  {
    krys_debug_assert(from + length <= _text.size());
    if (_text.empty() || !length)
    {
      return 0.f;
    }

    auto &style = Style();
    if (auto width = CombineTextWidth(*this, fontCascade, style))
    {
      return *width;
    }

    if (length == 1 && _text[from] == ' ')
    {
      return fontCascade.WidthOfSpaceString();
    }

    float width = 0.f;
    if (&fontCascade == &style.GetFontCascade())
    {
      if (!css::computed::PreservesNewlines(style.WhiteSpaceCollapse()) && !from && length == _text.size()
          && (!glyphOverflow || !glyphOverflow->ComputeBounds))
      {
        if (fallbackFonts)
        {
          krys_debug_assert(glyphOverflow);
          if (NeedsPreferredLogicalWidthsUpdate() || !_knownToHaveNoOverflowAndNoFallbackFonts)
          {
            const_cast<RenderText &>(*this).ComputePreferredLogicalWidths(0, *fallbackFonts, *glyphOverflow);
            if (fallbackFonts->empty() && glyphOverflow->IsEmpty())
            {
              _knownToHaveNoOverflowAndNoFallbackFonts = true;
            }
          }
          // The rare case of when we switch between IFC and legacy preferred width computation.
          width = _maxWidth ? *_maxWidth : MaxLogicalWidth();
        }
        else
        {
          width = MaxLogicalWidth();
        }
      }
      else
      {
        width = WidthFromCache(fontCascade, from, length, xPos, fallbackFonts, glyphOverflow, style);
      }
    }
    else
    {
      auto run = RenderBlock::ConstructTextRun(*this, from, length, style);
      run.CharacterScanForCodePath = !CanUseSimpleFontCodePath();
      run.TabSize =
        css::UsedTabSize(style.TabSize(), css::computed::CollapsesWhiteSpace(style.WhiteSpaceCollapse()),
                         style.UsedZoomForLength());
      run.XPos = xPos;

      width = fontCascade.Width(run, fallbackFonts, glyphOverflow);
    }

    return std::max(width, 0.f);
  }

  bool RenderText::HasRenderedText() const noexcept
  {
    for (auto &box : inline_iterator::TextBoxesFor(*this))
    {
      if (box.Length())
      {
        return true;
      }
    }
    return false;
  }

  void RenderText::BoundingRects(List<LayoutRect> &rects, const LayoutPoint &accumulatedOffset) const noexcept
  {
    for (auto &run : inline_iterator::TextBoxesFor(*this))
    {
      auto rect = LayoutRect {run.VisualRectIgnoringBlockDirection()};
      rect.MoveBy(accumulatedOffset);
      rects.push_back(rect);
    }
  }

  void RenderText::AbsoluteQuads(List<QuadF> &quads, bool *wasFixed) const noexcept
  {
    for (auto &textBox : inline_iterator::TextBoxesFor(*this))
    {
      auto *svgTextBox = DynamicDowncast<inline_iterator::SVGTextBox>(textBox);
      auto boundaries = svgTextBox ? svgTextBox->CalculateBoundariesIncludingSVGTransform()
                                   : textBox.VisualRectIgnoringBlockDirection();
      quads.push_back(LocalToAbsoluteQuad(boundaries, MapCoordinatesMode::UseTransforms, wasFixed));
    }
  }

#pragma region Selection

  namespace
  {
    // Snaps a selection rect to whole pixels, keeping it within the box's logical right edge.
    KRYS_NODISCARD LayoutRect SnappedSelectionRect(const LayoutRect &selectionRect, float logicalRight,
                                                   WritingMode writingMode) noexcept
    {
      auto snappedSelectionRect = EnclosingRectI(selectionRect);
      LayoutUnit logicalWidth {snappedSelectionRect.Width()};
      if (static_cast<float>(snappedSelectionRect.X()) > logicalRight)
      {
        logicalWidth = 0_lu;
      }
      else if (static_cast<float>(snappedSelectionRect.MaxX()) > logicalRight)
      {
        logicalWidth = LayoutUnit {logicalRight - static_cast<float>(snappedSelectionRect.X())};
      }

      if (writingMode.IsHorizontal())
      {
        return {LayoutUnit {snappedSelectionRect.X()}, selectionRect.Y(), logicalWidth,
                selectionRect.Height()};
      }
      return {selectionRect.Y(), LayoutUnit {snappedSelectionRect.X()}, selectionRect.Height(), logicalWidth};
    }

    KRYS_NODISCARD LayoutRect SelectionRectForTextBox(const inline_iterator::TextBox &textBox,
                                                      uint32 rangeStart, uint32 rangeEnd) noexcept
    {
      if (auto *svgTextBox = DynamicDowncast<inline_iterator::SVGTextBox>(textBox))
      {
        return svgTextBox->LocalSelectionRect(rangeStart, rangeEnd);
      }

      bool isCaretCase = rangeStart == rangeEnd;

      auto [clampedStart, clampedEnd] = textBox.SelectableRange().Clamp(rangeStart, rangeEnd);

      if (clampedStart >= clampedEnd)
      {
        if (isCaretCase)
        {
          // handle unitary range, e.g.: representing caret position
          bool isCaretWithinTextBox = rangeStart >= textBox.Start() && rangeStart < textBox.End();
          // For last text box in a InlineTextBox chain, we allow the caret to move to a position 'after' the
          // end of the last text box.
          bool isCaretWithinLastTextBox = rangeStart >= textBox.Start() && rangeStart <= textBox.End();

          auto isLastTextBox = !textBox.NextTextBox();

          if ((isLastTextBox && !isCaretWithinLastTextBox) || (!isLastTextBox && !isCaretWithinTextBox))
          {
            return {};
          }
        }
        else
        {
          bool isRangeWithinTextBox = (rangeStart >= textBox.Start() && rangeStart <= textBox.End());
          if (!isRangeWithinTextBox)
          {
            return {};
          }
        }
      }

      auto lineSelectionRect = LineSelection::LogicalRect(*textBox.GetLineBox());
      auto selectionRect =
        LayoutRect {0_lu, LayoutUnit {lineSelectionRect.Y()}, LayoutUnit {textBox.LogicalWidth()},
                    LayoutUnit {lineSelectionRect.Height()}};

      auto textRun = textBox.GetTextRun();
      if (clampedStart || clampedEnd != textRun.Length())
      {
        textBox.GetFontCascade().AdjustSelectionRectForText(textRun, selectionRect, clampedStart, clampedEnd);
      }

      if (!textBox.GetWritingMode().IsLogicalLeftLineLeft())
      {
        selectionRect.SetX(LayoutUnit {textBox.LogicalWidth()} - selectionRect.MaxX());
      }
      selectionRect.Move(LayoutUnit {textBox.LogicalLeftIgnoringInlineDirection()}, 0_lu);

      return SnappedSelectionRect(selectionRect, textBox.LogicalRightIgnoringInlineDirection(),
                                  textBox.GetWritingMode());
    }

    KRYS_NODISCARD Maybe<RectI> EllipsisRectForTextBox(const inline_iterator::TextBox &textBox, uint32 start,
                                                       uint32 end) noexcept
    {
      auto lineBox = textBox.GetLineBox();
      if (!lineBox->HasEllipsis())
      {
        return {};
      }

      auto selectableRange = textBox.SelectableRange();
      if (!selectableRange.Truncation)
      {
        return {};
      }

      auto ellipsisStartPosition = std::max<int64>(static_cast<int64>(start) - selectableRange.Start, 0);
      auto ellipsisEndPosition =
        std::min<int64>(static_cast<int64>(end) - selectableRange.Start, selectableRange.Length);
      // The ellipsis should be considered to be selected if the end of
      // the selection is past the beginning of the truncation and the
      // beginning of the selection is before or at the beginning of the truncation.
      if (ellipsisEndPosition < *selectableRange.Truncation
          && ellipsisStartPosition > *selectableRange.Truncation)
      {
        return {};
      }

      return EnclosingRectI(lineBox->EllipsisVisualRect(inline_iterator::LineBox::AdjustedForSelection::Yes));
    }

    KRYS_NODISCARD RectF LocalQuadForTextBox(const inline_iterator::TextBox &textBox, uint32 start,
                                             uint32 end, bool useSelectionHeight) noexcept
    {
      LayoutRect boxSelectionRect = SelectionRectForTextBox(textBox, start, end);
      if (!boxSelectionRect.Height())
      {
        return {};
      }
      if (useSelectionHeight)
      {
        return boxSelectionRect;
      }

      auto rect = textBox.VisualRectIgnoringBlockDirection();
      if (textBox.IsHorizontal())
      {
        boxSelectionRect.SetHeight(LayoutUnit {rect.Height()});
        boxSelectionRect.SetY(LayoutUnit {rect.Y()});
      }
      else
      {
        boxSelectionRect.SetWidth(LayoutUnit {rect.Width()});
        boxSelectionRect.SetX(LayoutUnit {rect.X()});
      }
      return boxSelectionRect;
    }

    KRYS_NODISCARD List<LayoutRect> CharacterRects(const inline_iterator::TextBox &run, uint32 rangeStart,
                                                   uint32 rangeEnd) noexcept
    {
      auto [clampedStart, clampedEnd] = run.SelectableRange().Clamp(rangeStart, rangeEnd);
      if (clampedStart >= clampedEnd)
      {
        return {};
      }

      if (auto *svgTextBox = DynamicDowncast<inline_iterator::SVGTextBox>(run))
      {
        // Offsets are relative to the box; step one code point at a time through the renderer's text.
        const auto &text = svgTextBox->Renderer().Text();
        List<LayoutRect> rects;
        for (uint32 index = clampedStart; index < clampedEnd;)
        {
          auto textOffset = svgTextBox->Start() + index;
          auto next =
            index
            + krys::text::DecodeUTF8(Span<const char8>(text.data() + textOffset, text.size() - textOffset))
                .Length;
          rects.push_back(
            svgTextBox->LocalSelectionRect(svgTextBox->Start() + index, svgTextBox->Start() + next));
          index = next;
        }
        return rects;
      }

      auto lineSelectionRect = LineSelection::LogicalRect(*run.GetLineBox());
      auto selectionRect =
        LayoutRect {LayoutUnit {run.LogicalLeftIgnoringInlineDirection()}, LayoutUnit {lineSelectionRect.Y()},
                    LayoutUnit {run.LogicalWidth()}, LayoutUnit {lineSelectionRect.Height()}};
      auto rects = run.GetFontCascade().CharacterSelectionRectsForText(run.GetTextRun(), selectionRect,
                                                                       clampedStart, clampedEnd);
      for (auto &characterRect : rects)
      {
        characterRect = SnappedSelectionRect(characterRect, run.LogicalRightIgnoringInlineDirection(),
                                             run.GetWritingMode());
      }
      return rects;
    }
  }

  List<QuadF> RenderText::AbsoluteQuadsForRange(uint32 start, uint32 end,
                                                EnumSet<BoundingRectBehavior> behavior,
                                                bool *wasFixed) const noexcept
  {
    bool useSelectionHeight = behavior.contains(BoundingRectBehavior::UseSelectionHeight);
    bool ignoreEmptyTextSelections = behavior.contains(BoundingRectBehavior::IgnoreEmptyTextSelections);
    bool computeIndividualCharacterRects =
      behavior.contains(BoundingRectBehavior::ComputeIndividualCharacterRects);

    // Work around signed/unsigned issues: callers pass the largest offset to mean "all the way to the end".
    start = std::min(start, static_cast<uint32>(std::numeric_limits<int32>::max()));
    end = std::min(end, static_cast<uint32>(std::numeric_limits<int32>::max()));

    const auto caretMinOffset = static_cast<uint32>(CaretMinOffset());
    const auto caretMaxOffset = static_cast<uint32>(CaretMaxOffset());

    // Narrows |start| and |end| into |caretMinOffset| and |caretMaxOffset| to ignore unrendered leading
    // and trailing whitespaces.
    start = std::min(std::max(caretMinOffset, start), caretMaxOffset);
    end = std::min(std::max(caretMinOffset, end), caretMaxOffset);

    List<QuadF> quads;
    for (auto &textBox : inline_iterator::TextBoxesFor(*this))
    {
      if (ignoreEmptyTextSelections && !textBox.SelectableRange().Intersects(start, end))
      {
        continue;
      }

      if (computeIndividualCharacterRects)
      {
        auto rects = CharacterRects(textBox, start, end);
        if (!useSelectionHeight)
        {
          for (auto &rect : rects)
          {
            auto visualRect = textBox.VisualRectIgnoringBlockDirection();
            if (textBox.IsHorizontal())
            {
              rect.SetHeight(LayoutUnit {visualRect.Height()});
              rect.SetY(LayoutUnit {visualRect.Y()});
            }
            else
            {
              rect.SetWidth(LayoutUnit {visualRect.Width()});
              rect.SetX(LayoutUnit {visualRect.X()});
            }
          }
        }

        for (auto &rect : rects)
        {
          if (RectF localRect {rect}; !localRect.IsZero())
          {
            quads.push_back(LocalToAbsoluteQuad(localRect, MapCoordinatesMode::UseTransforms, wasFixed));
          }
        }
        continue;
      }

      if (start <= textBox.Start() && textBox.End() <= end)
      {
        auto *svgTextBox = DynamicDowncast<inline_iterator::SVGTextBox>(textBox);
        auto boundaries = svgTextBox ? svgTextBox->CalculateBoundariesIncludingSVGTransform()
                                     : textBox.VisualRectIgnoringBlockDirection();

        if (useSelectionHeight)
        {
          LayoutRect selectionRect = SelectionRectForTextBox(textBox, start, end);
          if (textBox.IsHorizontal())
          {
            boundaries.SetHeight(selectionRect.Height());
            boundaries.SetY(selectionRect.Y());
          }
          else
          {
            boundaries.SetWidth(selectionRect.Width());
            boundaries.SetX(selectionRect.X());
          }
        }
        quads.push_back(LocalToAbsoluteQuad(boundaries, MapCoordinatesMode::UseTransforms, wasFixed));
        continue;
      }
      RectF rect = LocalQuadForTextBox(textBox, start, end, useSelectionHeight);
      if (!rect.IsZero())
      {
        quads.push_back(LocalToAbsoluteQuad(rect, MapCoordinatesMode::UseTransforms, wasFixed));
      }
    }
    return quads;
  }

  Colour RenderText::SelectionBackgroundColor() const noexcept
  {
    if (auto *ancestor = FirstNonAnonymousAncestor())
    {
      return ancestor->SelectionBackgroundColor();
    }
    return {};
  }

  Colour RenderText::SelectionForegroundColor() const noexcept
  {
    if (auto *ancestor = FirstNonAnonymousAncestor())
    {
      return ancestor->SelectionForegroundColor();
    }
    return {};
  }

  Colour RenderText::SelectionEmphasisMarkColor() const noexcept
  {
    if (auto *ancestor = FirstNonAnonymousAncestor())
    {
      return ancestor->SelectionEmphasisMarkColor();
    }
    return {};
  }

  UniquePtr<css::ComputedStyle> RenderText::SelectionPseudoStyle() const noexcept
  {
    if (auto *ancestor = FirstNonAnonymousAncestor())
    {
      return ancestor->SelectionPseudoStyle();
    }
    return nullptr;
  }

  const css::ComputedStyle *RenderText::TargetTextPseudoStyle() const noexcept
  {
    if (auto *ancestor = FirstNonAnonymousAncestor())
    {
      return ancestor->TargetTextPseudoStyle();
    }
    return nullptr;
  }

  void RenderText::SetSelectionState(HighlightState state) noexcept
  {
    RenderObject::SetSelectionState(state);

    // The containing block can be null in case of an orphaned tree.
    auto *containingBlock = ContainingBlock();
    if (containingBlock && !containingBlock->IsRenderView())
    {
      containingBlock->SetSelectionState(state);
    }
  }

  LayoutRect
    RenderText::CollectSelectionGeometriesForLineBoxes(const RenderLayerModelObject *repaintContainer,
                                                       bool clipToVisibleContent, List<QuadF> &quads) noexcept
  {
    return CollectSelectionGeometriesForLineBoxes(repaintContainer, clipToVisibleContent, &quads);
  }

  LayoutRect
    RenderText::CollectSelectionGeometriesForLineBoxes(const RenderLayerModelObject *repaintContainer,
                                                       bool clipToVisibleContent, List<QuadF> *quads) noexcept
  {
    krys_debug_assert(!NeedsLayout());

    if (SelectionState() == HighlightState::None)
    {
      return {};
    }
    if (!ContainingBlock())
    {
      return {};
    }

    // Now calculate startPos and endPos for painting selection.
    // We include a selection while endPos > 0
    uint32 startOffset;
    uint32 endOffset;
    if (SelectionState() == HighlightState::Inside)
    {
      // We are fully selected.
      startOffset = 0;
      endOffset = static_cast<uint32>(Text().size());
    }
    else
    {
      startOffset = View().Selection().StartOffset();
      endOffset = View().Selection().EndOffset();
      if (SelectionState() == HighlightState::Start)
      {
        endOffset = static_cast<uint32>(Text().size());
      }
      else if (SelectionState() == HighlightState::End)
      {
        startOffset = 0;
      }
    }

    if (startOffset == endOffset)
    {
      return {};
    }

    LayoutRect resultRect;

    for (const auto &textBox : inline_iterator::TextBoxesFor(*this))
    {
      LayoutRect rect;
      rect.Unite(SelectionRectForTextBox(textBox, startOffset, endOffset));
      rect.Unite(LayoutRect(EllipsisRectForTextBox(textBox, startOffset, endOffset).value_or(RectI {})));
      if (rect.IsEmpty())
      {
        continue;
      }

      resultRect.Unite(rect);

      if (quads)
      {
        quads->push_back(LocalToContainerQuad(QuadF(RectF(rect)), repaintContainer));
      }
    }

    if (clipToVisibleContent)
    {
      return ComputeRectForRepaint(resultRect, repaintContainer);
    }
    return LayoutRect(
      LocalToContainerQuad(QuadF(RectF(resultRect)), repaintContainer).EnclosingBoundingBox());
  }

  LayoutRect RenderText::SelectionRectForRepaint(const RenderLayerModelObject *repaintContainer,
                                                 bool clipToVisibleContent) noexcept
  {
    return CollectSelectionGeometriesForLineBoxes(repaintContainer, clipToVisibleContent, nullptr);
  }

#pragma endregion
}
