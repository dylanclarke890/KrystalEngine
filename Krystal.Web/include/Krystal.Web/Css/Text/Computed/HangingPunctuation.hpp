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
  struct HangingPunctuation;
}

namespace krys::web::css::computed
{
  // <'hanging-punctuation'> = none | [ first || [ force-end | allow-end ] || last ]
  // https://drafts.csswg.org/css-text/#propdef-hanging-punctuation

  enum class HangingPunctuationValue : uint8
  {
    First,
    ForceEnd,
    AllowEnd,
    Last,
  };

  consteval auto EnumKeywords(HangingPunctuationValue) noexcept
  {
    return KeywordTable<HangingPunctuationValue>({
      {HangingPunctuationValue::First, KeywordId::First},
      {HangingPunctuationValue::ForceEnd, KeywordId::ForceEnd},
      {HangingPunctuationValue::AllowEnd, KeywordId::AllowEnd},
      {HangingPunctuationValue::Last, KeywordId::Last},
    });
  }

  struct HangingPunctuation : EnumSetOrKeyword<HangingPunctuation, HangingPunctuationValue, keywords::None>
  {
    using Base::Base;

    KRYS_NODISCARD constexpr bool IsNone() const noexcept
    {
      return IsKeyword();
    }
  };
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::HangingPunctuation>
  {
    KRYS_NODISCARD computed::HangingPunctuation operator()(const specified::HangingPunctuation &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::HangingPunctuation)
