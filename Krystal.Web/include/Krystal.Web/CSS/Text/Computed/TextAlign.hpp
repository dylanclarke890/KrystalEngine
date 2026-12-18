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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Text/Specified/TextAlign.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"

namespace krys::web::css
{
  class ComputationContext;
}

namespace krys::web::css::computed
{
  // during style building.
  // FIXME: Support `justify-all`
  /// @see https://drafts.csswg.org/css-text/#propdef-text-align

  enum class TextAlign : uint8
  {
    Left,
    Right,
    Center,
    Justify,
    WebKitLeft,
    WebKitRight,
    WebKitCenter,
    Start,
    End,
  };

  consteval TextAlign MaxEnumValue(TextAlign) noexcept
  {
    return TextAlign::End;
  }

  consteval auto EnumKeywords(TextAlign) noexcept
  {
    return KeywordTable<TextAlign>({
      {TextAlign::Left, KeywordId::Left},
      {TextAlign::Right, KeywordId::Right},
      {TextAlign::Center, KeywordId::Center},
      {TextAlign::Justify, KeywordId::Justify},
      {TextAlign::WebKitLeft, KeywordId::InternalLeft},
      {TextAlign::WebKitRight, KeywordId::InternalRight},
      {TextAlign::WebKitCenter, KeywordId::InternalCenter},
      {TextAlign::Start, KeywordId::Start},
      {TextAlign::End, KeywordId::End},
    });
  }

  /// @brief Whether @p textAlign is one of the user agent's own values, which align blocks as well as text.
  KRYS_NODISCARD constexpr bool IsInternalTextAlign(TextAlign textAlign) noexcept
  {
    return textAlign == TextAlign::WebKitLeft || textAlign == TextAlign::WebKitRight
           || textAlign == TextAlign::WebKitCenter;
  }

  KRYS_NODISCARD constexpr TextAlign InitialTextAlign() noexcept
  {
    return TextAlign::Start;
  }
}

namespace krys::web::css::traits
{
  // NOTE: Custom conversion is required to resolve `match-parent` and `-internal-th-center`.
  template <>
  struct ToComputed<computed::TextAlign>
  {
    KRYS_NODISCARD computed::TextAlign operator()(const specified::TextAlign &,
                                                  const ComputationContext &) noexcept;
  };
}
