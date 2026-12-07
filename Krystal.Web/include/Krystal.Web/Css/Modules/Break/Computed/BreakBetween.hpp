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
#include "Krystal.Web/Css/Modules/Values/Internals/KeywordMappings.hpp"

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
}

namespace krys::web
{
  // `left` and `right` name the page-side values, which the enumerators qualify.
  KRYS_NODISCARD constexpr css::ValueId ToValueId(css::computed::BreakBetween e) noexcept
  {
    switch (e)
    {
      case css::computed::BreakBetween::Auto:        return css::ValueId::Auto;
      case css::computed::BreakBetween::Avoid:       return css::ValueId::Avoid;
      case css::computed::BreakBetween::AvoidColumn: return css::ValueId::AvoidColumn;
      case css::computed::BreakBetween::AvoidPage:   return css::ValueId::AvoidPage;
      case css::computed::BreakBetween::Column:      return css::ValueId::Column;
      case css::computed::BreakBetween::Page:        return css::ValueId::Page;
      case css::computed::BreakBetween::LeftPage:    return css::ValueId::Left;
      case css::computed::BreakBetween::RightPage:   return css::ValueId::Right;
      case css::computed::BreakBetween::RectoPage:   return css::ValueId::Recto;
      case css::computed::BreakBetween::VersoPage:   return css::ValueId::Verso;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::ValueId::Invalid;
  }

  template <>
  KRYS_NODISCARD constexpr css::computed::BreakBetween FromValueId(css::ValueId valueID) noexcept
  {
    switch (valueID)
    {
      case css::ValueId::Auto:        return css::computed::BreakBetween::Auto;
      case css::ValueId::Avoid:       return css::computed::BreakBetween::Avoid;
      case css::ValueId::AvoidColumn: return css::computed::BreakBetween::AvoidColumn;
      case css::ValueId::AvoidPage:   return css::computed::BreakBetween::AvoidPage;
      case css::ValueId::Column:      return css::computed::BreakBetween::Column;
      case css::ValueId::Page:        return css::computed::BreakBetween::Page;
      case css::ValueId::Left:        return css::computed::BreakBetween::LeftPage;
      case css::ValueId::Right:       return css::computed::BreakBetween::RightPage;
      case css::ValueId::Recto:       return css::computed::BreakBetween::RectoPage;
      case css::ValueId::Verso:       return css::computed::BreakBetween::VersoPage;
      default:                        break;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::computed::BreakBetween::Auto;
  }
}
