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
  struct SpeakAs;
}

namespace krys::web::css::computed
{
  // <'speak-as'> = none | normal | spell-out || digits || [ literal-punctuation | no-punctuation ]
  // FIXME: `none` is non-standard and computes to `normal`
  // https://drafts.csswg.org/css-speech-1/#propdef-speak-as

  enum class SpeakAsValue : uint8
  {
    SpellOut,
    Digits,
    LiteralPunctuation,
    NoPunctuation,
  };

  consteval auto EnumKeywords(SpeakAsValue) noexcept
  {
    return KeywordTable<SpeakAsValue>({
      {SpeakAsValue::SpellOut, ValueId::SpellOut},
      {SpeakAsValue::Digits, ValueId::Digits},
      {SpeakAsValue::LiteralPunctuation, ValueId::LiteralPunctuation},
      {SpeakAsValue::NoPunctuation, ValueId::NoPunctuation},
    });
  }

  struct SpeakAs : EnumSetOrKeyword<SpeakAs, SpeakAsValue, keywords::Normal>
  {
    using Base::Base;

    KRYS_NODISCARD constexpr bool IsNormal() const noexcept
    {
      return IsKeyword();
    }
  };
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::SpeakAs>
  {
    KRYS_NODISCARD computed::SpeakAs operator()(const specified::SpeakAs &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::SpeakAs)
