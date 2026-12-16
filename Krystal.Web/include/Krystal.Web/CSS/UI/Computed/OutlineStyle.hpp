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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderStyle.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief An outline's line style: a border line style, or `auto` for a platform focus ring.
  /// @see https://drafts.csswg.org/css-ui-4/#propdef-outline-style
  enum class OutlineStyle : uint8
  {
    Auto,
    None,
    Inset,
    Groove,
    Outset,
    Ridge,
    Dotted,
    Dashed,
    Solid,
    Double,
  };

  consteval OutlineStyle MaxEnumValue(OutlineStyle) noexcept
  {
    return OutlineStyle::Double;
  }

  consteval auto EnumKeywords(OutlineStyle) noexcept
  {
    return KeywordTable<OutlineStyle>({
      {OutlineStyle::Auto, KeywordId::Auto},
      {OutlineStyle::None, KeywordId::None},
      {OutlineStyle::Inset, KeywordId::Inset},
      {OutlineStyle::Groove, KeywordId::Groove},
      {OutlineStyle::Outset, KeywordId::Outset},
      {OutlineStyle::Ridge, KeywordId::Ridge},
      {OutlineStyle::Dotted, KeywordId::Dotted},
      {OutlineStyle::Dashed, KeywordId::Dashed},
      {OutlineStyle::Solid, KeywordId::Solid},
      {OutlineStyle::Double, KeywordId::Double},
    });
  }

  /// @brief The border style an outline is drawn with: the same style, or none for `auto`, which draws a
  /// focus ring.
  KRYS_NODISCARD constexpr Maybe<BorderStyle> ToBorderStyle(OutlineStyle style) noexcept
  {
    switch (style)
    {
      case OutlineStyle::Auto:   return null;
      case OutlineStyle::None:   return BorderStyle::None;
      case OutlineStyle::Inset:  return BorderStyle::Inset;
      case OutlineStyle::Groove: return BorderStyle::Groove;
      case OutlineStyle::Outset: return BorderStyle::Outset;
      case OutlineStyle::Ridge:  return BorderStyle::Ridge;
      case OutlineStyle::Dotted: return BorderStyle::Dotted;
      case OutlineStyle::Dashed: return BorderStyle::Dashed;
      case OutlineStyle::Solid:  return BorderStyle::Solid;
      case OutlineStyle::Double: return BorderStyle::Double;
    }
    return null;
  }

  KRYS_NODISCARD constexpr OutlineStyle InitialOutlineStyle() noexcept
  {
    return OutlineStyle::None;
  }
}
