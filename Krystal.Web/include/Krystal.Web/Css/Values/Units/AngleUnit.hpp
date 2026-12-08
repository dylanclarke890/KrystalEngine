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
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Units/NumericKind.hpp"
#include "Krystal.Web/Css/Values/Units/UnitConstant.hpp"
#include "Krystal.Web/Css/Values/Units/UnitTraits.hpp"
#include "Krystal.Web/Css/Values/Units/UnitType.hpp"
#include <iterator>

namespace krys::web::css
{
  // <angle>

  enum class AngleUnit : uint8
  {
    Deg,
    Rad,
    Grad,
    Turn,
  };

  template <>
  struct UnitTraits<AngleUnit>
  {
    constexpr static UnitType UnitTypes[] = {UnitType::deg, UnitType::rad, UnitType::grad, UnitType::turn};
    constexpr static auto Count = std::size(UnitTypes);
    constexpr static auto Canonical = AngleUnit::Deg;
    constexpr static auto Kind = css::NumericKind::Angle;

    KRYS_NODISCARD consteval static bool IsValidRangeForKind(NumericRange) noexcept
    {
      return true;
    }
  };

  static_assert(UnitTraits<AngleUnit>::Count == ToUnderlying(AngleUnit::Turn) + 1uz);
  static_assert(detail::TraitsAgreeWithUnits<AngleUnit>());

  KRYS_DEFINE_CSS_UNIT_LITERAL(AngleUnit::Deg, deg)
  KRYS_DEFINE_CSS_UNIT_LITERAL(AngleUnit::Rad, rad)
  KRYS_DEFINE_CSS_UNIT_LITERAL(AngleUnit::Grad, grad)
  KRYS_DEFINE_CSS_UNIT_LITERAL(AngleUnit::Turn, turn)
}
