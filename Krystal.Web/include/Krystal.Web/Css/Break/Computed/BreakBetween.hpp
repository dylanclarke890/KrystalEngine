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

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether a fragmentation break is forced or avoided before or after a box, and of which kind.
  // <'break-before'>/<'break-after'> = auto | avoid | always | all | avoid-page | page | left | right | recto
  // | verso | avoid-column | column | avoid-region | region
  // https://drafts.csswg.org/css-break-3/#propdef-break-before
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
      {BreakBetween::Auto, ValueId::Auto},
      {BreakBetween::Avoid, ValueId::Avoid},
      {BreakBetween::AvoidColumn, ValueId::AvoidColumn},
      {BreakBetween::AvoidPage, ValueId::AvoidPage},
      {BreakBetween::Column, ValueId::Column},
      {BreakBetween::Page, ValueId::Page},
      {BreakBetween::LeftPage, ValueId::Left},
      {BreakBetween::RightPage, ValueId::Right},
      {BreakBetween::RectoPage, ValueId::Recto},
      {BreakBetween::VersoPage, ValueId::Verso},
    });
  }
}

namespace krys::web
{
  // `left` and `right` name the page-side values, which the enumerators qualify.
}
