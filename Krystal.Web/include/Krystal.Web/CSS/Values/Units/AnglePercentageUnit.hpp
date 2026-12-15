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
#include "Krystal.Web/CSS/Values/Units/AngleUnit.hpp"
#include "Krystal.Web/CSS/Values/Units/NumericKind.hpp"
#include "Krystal.Web/CSS/Values/Units/PercentageUnit.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitConcepts.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitTraits.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitType.hpp"
#include <iterator>

namespace krys::web::css
{
  // <angle-percentage>

  enum class AnglePercentageUnit : uint8
  {
    Deg,
    Rad,
    Grad,
    Turn,
    Percentage,
  };

  // Overload of `operator==` to allow comparing `AnglePercentageUnit` and `AngleUnit`.
  KRYS_NODISCARD constexpr bool operator==(AnglePercentageUnit a, AngleUnit b) noexcept
  {
    return ToUnderlying(a) == ToUnderlying(b);
  }

  // Overload of `operator==` to allow comparing `AnglePercentageUnit` and `PercentageUnit`.
  KRYS_NODISCARD constexpr bool operator==(AnglePercentageUnit a, PercentageUnit) noexcept
  {
    return a == AnglePercentageUnit::Percentage;
  }

  template <>
  struct UnitTraits<AnglePercentageUnit>
  {
    using Composite = Tuple<AngleUnit, PercentageUnit>;

    constexpr static UnitType UnitTypes[] = {UnitType::deg, UnitType::rad, UnitType::grad, UnitType::turn,
                                             UnitType::Percentage};
    constexpr static auto Count = std::size(UnitTypes);
    constexpr static auto Canonical = AnglePercentageUnit::Deg;
    constexpr static auto Kind = NumericKind::AnglePercentage;

    KRYS_NODISCARD consteval static bool IsValidRangeForKind(NumericRange) noexcept
    {
      return true;
    }

    template <UnitEnum E>
    KRYS_NODISCARD constexpr static AnglePercentageUnit Upcast(E unit) noexcept
    {
      if constexpr (SameType<E, AngleUnit>)
      {
        return static_cast<AnglePercentageUnit>(unit);
      }
      else if constexpr (SameType<E, PercentageUnit>)
      {
        return AnglePercentageUnit::Percentage;
      }
    }

    template <UnitEnum E>
    KRYS_NODISCARD constexpr static E Downcast(AnglePercentageUnit unit) noexcept
    {
      if constexpr (SameType<E, AngleUnit>)
      {
        return static_cast<AngleUnit>(unit);
      }
      else if constexpr (SameType<E, PercentageUnit>)
      {
        return PercentageUnit::Percentage;
      }
    }

    KRYS_NODISCARD constexpr static decltype(auto) SwitchOnUnitType(AnglePercentageUnit unit,
                                                                    auto &&f) noexcept
    {
      if (unit == AnglePercentageUnit::Percentage)
      {
        return f(Downcast<PercentageUnit>(unit));
      }
      return f(Downcast<AngleUnit>(unit));
    }
  };

  static_assert(UnitTraits<AnglePercentageUnit>::Count
                == ToUnderlying(AnglePercentageUnit::Percentage) + 1uz);
  static_assert(detail::StartsWithUnitsOf<AnglePercentageUnit, AngleUnit>());
}
