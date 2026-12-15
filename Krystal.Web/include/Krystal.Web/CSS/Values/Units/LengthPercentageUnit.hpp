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
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/CSS/Values/Units/LengthUnit.hpp"
#include "Krystal.Web/CSS/Values/Units/NumericKind.hpp"
#include "Krystal.Web/CSS/Values/Units/PercentageUnit.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitConcepts.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitTraits.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitType.hpp"
#include <iterator>

namespace krys::web::css
{
  // <length-percentage>

  enum class LengthPercentageUnit : uint8
  {
    Px,
    Cm,
    Mm,
    Q,
    In,
    Pt,
    Pc,
    Em,
    QuirkyEm,
    Ex,
    Lh,
    Cap,
    Ch,
    Ic,
    Rcap,
    Rch,
    Rem,
    Rex,
    Ric,
    Rlh,
    Vw,
    Vh,
    Vmin,
    Vmax,
    Vb,
    Vi,
    Svw,
    Svh,
    Svmin,
    Svmax,
    Svb,
    Svi,
    Lvw,
    Lvh,
    Lvmin,
    Lvmax,
    Lvb,
    Lvi,
    Dvw,
    Dvh,
    Dvmin,
    Dvmax,
    Dvb,
    Dvi,
    Cqw,
    Cqh,
    Cqi,
    Cqb,
    Cqmin,
    Cqmax,
    Percentage,
  };

  // Overload of `operator==` to allow comparing `LengthPercentageUnit` and `LengthUnit`.
  KRYS_NODISCARD constexpr bool operator==(LengthPercentageUnit a, LengthUnit b) noexcept
  {
    return ToUnderlying(a) == ToUnderlying(b);
  }

  // Overload of `operator==` to allow comparing `LengthPercentageUnit` and `PercentageUnit`.
  KRYS_NODISCARD constexpr bool operator==(LengthPercentageUnit a, PercentageUnit) noexcept
  {
    return a == LengthPercentageUnit::Percentage;
  }

  template <>
  struct UnitTraits<LengthPercentageUnit>
  {
    using Composite = Tuple<LengthUnit, PercentageUnit>;

    constexpr static UnitType UnitTypes[] = {
      UnitType::px,    UnitType::cm,    UnitType::mm,        UnitType::Q,   UnitType::in,    UnitType::pt,
      UnitType::pc,    UnitType::em,    UnitType::QuirkyEm,  UnitType::ex,  UnitType::lh,    UnitType::cap,
      UnitType::ch,    UnitType::ic,    UnitType::rcap,      UnitType::rch, UnitType::rem,   UnitType::rex,
      UnitType::ric,   UnitType::rlh,   UnitType::vw,        UnitType::vh,  UnitType::vmin,  UnitType::vmax,
      UnitType::vb,    UnitType::vi,    UnitType::svw,       UnitType::svh, UnitType::svmin, UnitType::svmax,
      UnitType::svb,   UnitType::svi,   UnitType::lvw,       UnitType::lvh, UnitType::lvmin, UnitType::lvmax,
      UnitType::lvb,   UnitType::lvi,   UnitType::dvw,       UnitType::dvh, UnitType::dvmin, UnitType::dvmax,
      UnitType::dvb,   UnitType::dvi,   UnitType::cqw,       UnitType::cqh, UnitType::cqi,   UnitType::cqb,
      UnitType::cqmin, UnitType::cqmax, UnitType::Percentage};
    constexpr static auto Count = std::size(UnitTypes);
    constexpr static auto Canonical = LengthPercentageUnit::Px;
    constexpr static auto Kind = NumericKind::LengthPercentage;

    KRYS_NODISCARD consteval static bool IsValidRangeForKind(NumericRange) noexcept
    {
      return true;
    }

    template <UnitEnum E>
    KRYS_NODISCARD constexpr static LengthPercentageUnit Upcast(E unit) noexcept
    {
      if constexpr (SameType<E, LengthUnit>)
      {
        return static_cast<LengthPercentageUnit>(unit);
      }
      else if constexpr (SameType<E, PercentageUnit>)
      {
        return LengthPercentageUnit::Percentage;
      }
    }

    template <UnitEnum E>
    KRYS_NODISCARD constexpr static E Downcast(LengthPercentageUnit unit) noexcept
    {
      if constexpr (SameType<E, LengthUnit>)
      {
        return static_cast<LengthUnit>(unit);
      }
      else if constexpr (SameType<E, PercentageUnit>)
      {
        return PercentageUnit::Percentage;
      }
    }

    KRYS_NODISCARD constexpr static decltype(auto) SwitchOnUnitType(LengthPercentageUnit unit,
                                                                    auto &&f) noexcept
    {
      if (unit == LengthPercentageUnit::Percentage)
      {
        return f(Downcast<PercentageUnit>(unit));
      }
      return f(Downcast<LengthUnit>(unit));
    }
  };

  static_assert(UnitTraits<LengthPercentageUnit>::Count
                == ToUnderlying(LengthPercentageUnit::Percentage) + 1uz);
  static_assert(detail::StartsWithUnitsOf<LengthPercentageUnit, LengthUnit>());
}
