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
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether a fragmentation break is forced or avoided before or after a box, and of which kind.
  /// @see https://drafts.csswg.org/css-break-3/#propdef-break-before
  // `left` and `right` name the page-side values, which the enumerators qualify.
  enum class BreakBetween : uint8
  {
    Auto,
    Avoid,
    AvoidColumn,
    AvoidPage,
    Column,
    Page,
    LeftPage,
    RightPage,
    RectoPage,
    VersoPage,
  };

  consteval BreakBetween MaxEnumValue(BreakBetween) noexcept
  {
    return BreakBetween::VersoPage;
  }

  consteval auto EnumKeywords(BreakBetween) noexcept
  {
    return KeywordTable<BreakBetween>({
      {BreakBetween::Auto, KeywordId::Auto},
      {BreakBetween::Avoid, KeywordId::Avoid},
      {BreakBetween::AvoidColumn, KeywordId::AvoidColumn},
      {BreakBetween::AvoidPage, KeywordId::AvoidPage},
      {BreakBetween::Column, KeywordId::Column},
      {BreakBetween::Page, KeywordId::Page},
      {BreakBetween::LeftPage, KeywordId::Left},
      {BreakBetween::RightPage, KeywordId::Right},
      {BreakBetween::RectoPage, KeywordId::Recto},
      {BreakBetween::VersoPage, KeywordId::Verso},
    });
  }

  KRYS_NODISCARD constexpr BreakBetween InitialBreakAfter() noexcept
  {
    return BreakBetween::Auto;
  }

  KRYS_NODISCARD constexpr BreakBetween InitialBreakBefore() noexcept
  {
    return BreakBetween::Auto;
  }
}
