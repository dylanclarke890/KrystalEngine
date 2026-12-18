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
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief How strictly line-breaking rules apply, mostly to CJK text.
  /// @see https://drafts.csswg.org/css-text-3/#propdef-line-break
  enum class LineBreak : uint8
  {
    Auto,
    Loose,
    Normal,
    Strict,
    /// @brief An editing host's: lines break only after white space, and keep it at their ends.
    InternalAfterWhiteSpace,
    Anywhere,
  };

  consteval LineBreak MaxEnumValue(LineBreak) noexcept
  {
    return LineBreak::Anywhere;
  }

  consteval auto EnumKeywords(LineBreak) noexcept
  {
    return KeywordTable<LineBreak>({
      {LineBreak::Auto, KeywordId::Auto},
      {LineBreak::Loose, KeywordId::Loose},
      {LineBreak::Normal, KeywordId::Normal},
      {LineBreak::Strict, KeywordId::Strict},
      {LineBreak::InternalAfterWhiteSpace, KeywordId::InternalAfterWhiteSpace},
      {LineBreak::Anywhere, KeywordId::Anywhere},
    });
  }

  KRYS_NODISCARD constexpr LineBreak InitialLineBreak() noexcept
  {
    return LineBreak::Auto;
  }
}
