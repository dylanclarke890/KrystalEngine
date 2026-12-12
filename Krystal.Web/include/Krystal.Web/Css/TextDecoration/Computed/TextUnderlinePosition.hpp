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
#include "Krystal.Web/Css/Values/Generic/EnumSetOrKeyword.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  struct TextUnderlinePosition;
}

namespace krys::web::css::computed
{
  // <'text-underline-position'> = auto | [ from-font | under ] || [ left | right ]
  // https://drafts.csswg.org/css-text-decor-4/#propdef-text-underline-position

  enum class TextUnderlinePositionValue : uint8
  {
    FromFont,
    Under,
    Left,
    Right,
  };

  consteval auto EnumKeywords(TextUnderlinePositionValue) noexcept
  {
    return KeywordTable<TextUnderlinePositionValue>({
      {TextUnderlinePositionValue::FromFont, KeywordId::FromFont},
      {TextUnderlinePositionValue::Under, KeywordId::Under},
      {TextUnderlinePositionValue::Left, KeywordId::Left},
      {TextUnderlinePositionValue::Right, KeywordId::Right},
    });
  }

  struct TextUnderlinePosition
      : EnumSetOrKeyword<TextUnderlinePosition, TextUnderlinePositionValue, keywords::Auto>
  {
    enum class Side : uint8
    {
      NoPreference,
      Left,
      Right,
    };

    using Base::Base;

    KRYS_NODISCARD constexpr bool IsAuto() const noexcept
    {
      return IsKeyword();
    }

    KRYS_NODISCARD constexpr bool IsFromFont() const noexcept
    {
      return contains(TextUnderlinePositionValue::FromFont);
    }

    KRYS_NODISCARD constexpr bool IsUnder() const noexcept
    {
      return contains(TextUnderlinePositionValue::Under);
    }

    KRYS_NODISCARD constexpr Side VerticalTypographySide() const noexcept
    {
      if (contains(TextUnderlinePositionValue::Left))
      {
        return Side::Left;
      }
      if (contains(TextUnderlinePositionValue::Right))
      {
        return Side::Right;
      }
      return Side::NoPreference;
    }
  };
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::TextUnderlinePosition>
  {
    KRYS_NODISCARD computed::TextUnderlinePosition
      operator()(const specified::TextUnderlinePosition &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::TextUnderlinePosition)
