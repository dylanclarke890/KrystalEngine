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
  struct TextTransform;
}

namespace krys::web::css::computed
{
  // <'text-transform'> = none | [ capitalize | uppercase | lowercase ] || full-width || full-size-kana |
  // math-auto https://drafts.csswg.org/css-text/#propdef-text-transform Additional value `math-auto` added by
  // MathML https://w3c.github.io/mathml-core/#math-auto-transform

  enum class TextTransformValue : uint8
  {
    Capitalize,
    Uppercase,
    Lowercase,
    FullWidth,
    FullSizeKana,
    MathAuto,
  };

  consteval auto EnumKeywords(TextTransformValue) noexcept
  {
    return KeywordTable<TextTransformValue>({
      {TextTransformValue::Capitalize, KeywordId::Capitalize},
      {TextTransformValue::Uppercase, KeywordId::Uppercase},
      {TextTransformValue::Lowercase, KeywordId::Lowercase},
      {TextTransformValue::FullWidth, KeywordId::FullWidth},
      {TextTransformValue::FullSizeKana, KeywordId::FullSizeKana},
      {TextTransformValue::MathAuto, KeywordId::MathAuto},
    });
  }

  constexpr auto maxTextTransformValue = TextTransformValue::MathAuto;

  // FIXME: This could be packed in to 5 bits if we didn't use an EnumSet.
  struct TextTransform : EnumSetOrKeyword<TextTransform, TextTransformValue, keywords::None>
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
  struct ToComputed<computed::TextTransform>
  {
    KRYS_NODISCARD computed::TextTransform operator()(const specified::TextTransform &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::TextTransform)
