/*
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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
  /// @brief A `<line-style>`, as `border-style` and the other line-style properties take it.
  // <line-style> = none | hidden | dotted | dashed | solid | double | groove | ridge | inset | outset
  // https://drafts.csswg.org/css-borders-4/#typedef-line-style
  // The enumerators are in order of their precedence for border-collapsing: don't reorder them.
  enum class BorderStyle : uint8
  {
    None,
    Hidden,
    Inset,
    Groove,
    Outset,
    Ridge,
    Dotted,
    Dashed,
    Solid,
    Double,
  };

  consteval BorderStyle MaxEnumValue(BorderStyle) noexcept
  {
    return BorderStyle::Double;
  }

  consteval auto EnumKeywords(BorderStyle) noexcept
  {
    return KeywordTable<BorderStyle>({
      {BorderStyle::None, KeywordId::None},
      {BorderStyle::Hidden, KeywordId::Hidden},
      {BorderStyle::Inset, KeywordId::Inset},
      {BorderStyle::Groove, KeywordId::Groove},
      {BorderStyle::Outset, KeywordId::Outset},
      {BorderStyle::Ridge, KeywordId::Ridge},
      {BorderStyle::Dotted, KeywordId::Dotted},
      {BorderStyle::Dashed, KeywordId::Dashed},
      {BorderStyle::Solid, KeywordId::Solid},
      {BorderStyle::Double, KeywordId::Double},
    });
  }
}
