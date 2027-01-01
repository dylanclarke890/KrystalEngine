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

#include "Krystal.Web/BoxLayout/Inline/Text/TextTransform.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Core/Strings/CodePointIterator.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Strings/Unicode.hpp"
#include "Krystal.Text/CaseMapping.hpp"
#include "Krystal.Text/CharacterProperties.hpp"
#include "Krystal.Text/TextBreakIterator.hpp"
#include "Krystal.Web/BoxLayout/Math/MathVariant.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include <algorithm>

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
}
