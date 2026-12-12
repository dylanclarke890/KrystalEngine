/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief How justified text distributes its extra space.
  // <'text-justify'> = [ auto | none | inter-word | inter-character | ruby ] || no-compress
  // https://drafts.csswg.org/css-text-4/#propdef-text-justify
  enum class TextJustify : uint8
  {
    Auto,
    None,
    InterWord,
    InterCharacter,
  };

  consteval TextJustify MaxEnumValue(TextJustify) noexcept
  {
    return TextJustify::InterCharacter;
  }

  consteval auto EnumKeywords(TextJustify) noexcept
  {
    return KeywordTable<TextJustify>({
      {TextJustify::Auto, KeywordId::Auto},
      {TextJustify::None, KeywordId::None},
      {TextJustify::InterWord, KeywordId::InterWord},
      {TextJustify::InterCharacter, KeywordId::InterCharacter},
      // Also accepted, but not how it's written out.
      {TextJustify::InterCharacter, KeywordId::Distribute},
    });
  }
}
