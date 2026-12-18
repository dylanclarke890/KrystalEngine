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
#include "Krystal.Web/CSS/Text/Specified/TextAlignLast.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"

namespace krys::web::css
{
  class ComputationContext;
}

namespace krys::web::css::computed
{
  // NOTE: `match-parent` is computed to a specific alignment during style building.
  /// @see https://drafts.csswg.org/css-text/#propdef-text-align-last
  enum class TextAlignLast : uint8
  {
    Auto,
    Start,
    End,
    Left,
    Right,
    Center,
    Justify,
  };

  consteval TextAlignLast MaxEnumValue(TextAlignLast) noexcept
  {
    return TextAlignLast::Justify;
  }

  consteval auto EnumKeywords(TextAlignLast) noexcept
  {
    return KeywordTable<TextAlignLast>({
      {TextAlignLast::Auto, KeywordId::Auto},
      {TextAlignLast::Start, KeywordId::Start},
      {TextAlignLast::End, KeywordId::End},
      {TextAlignLast::Left, KeywordId::Left},
      {TextAlignLast::Right, KeywordId::Right},
      {TextAlignLast::Center, KeywordId::Center},
      {TextAlignLast::Justify, KeywordId::Justify},
    });
  }

  KRYS_NODISCARD constexpr TextAlignLast InitialTextAlignLast() noexcept
  {
    return TextAlignLast::Auto;
  }
}

namespace krys::web::css::traits
{
  // NOTE: Custom conversion is required to resolve `match-parent`.
  template <>
  struct ToComputed<computed::TextAlignLast>
  {
    KRYS_NODISCARD computed::TextAlignLast operator()(const specified::TextAlignLast &,
                                                      const ComputationContext &) noexcept;
  };
}
