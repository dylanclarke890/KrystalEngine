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

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Values/NumericCategory.hpp"
#include "Krystal.Web/Css/Values/Units/UnitConcepts.hpp"
#include "Krystal.Web/Css/Values/Units/UnitConversion.hpp"
#include "Krystal.Web/Css/Values/Units/UnitInfo.hpp"
#include "Krystal.Web/Css/Values/Units/UnitType.hpp"
#include <utility>

namespace krys::web::css
{
  /// @brief Allows casting UP from a unit type to a composite unit type that includes it.
  /// `AnglePercentageUnit::Deg` == UnitUpcast<AnglePercentageUnit>(AngleUnit::Deg)
  template <UnitEnum T, UnitEnum U>
  requires NestedUnitEnumOf<U, T>
  KRYS_NODISCARD constexpr T UnitUpcast(U other) noexcept
  {
    return UnitTraits<T>::Upcast(other);
  }

  template <CompositeUnitEnum U, typename... F>
  KRYS_NODISCARD constexpr decltype(auto) SwitchOnUnitType(U unit, F &&...f) noexcept
  {
    auto visitor = CreateVisitor(std::forward<F>(f)...);
    return UnitTraits<U>::SwitchOnUnitType(unit, visitor);
  }

  // Each unit enum lists the `UnitType` of each of its enumerators, in order, as `UnitTraits<E>::UnitTypes`;
  // everything else about its units comes from `UnitInfoFor`.

  /// @brief The `UnitType` @p unit stands for.
  template <UnitEnum E>
  KRYS_NODISCARD constexpr UnitType ToUnitType(E unit) noexcept
  {
    return UnitTraits<E>::UnitTypes[ToUnderlying(unit)];
  }

  /// @brief The enumerator of `E` that stands for @p unit, if there is one.
  template <UnitEnum E>
  KRYS_NODISCARD constexpr Maybe<E> ToUnit(UnitType unit) noexcept
  {
    for (auto i = 0uz; i < UnitTraits<E>::Count; ++i)
    {
      if (UnitTraits<E>::UnitTypes[i] == unit)
      {
        return static_cast<E>(i);
      }
    }
    return null;
  }

  /// @brief @p unit as it's serialised after a number.
  template <UnitEnum E>
  KRYS_NODISCARD constexpr utf8_stringview UnitString(E unit) noexcept
  {
    return UnitTypeString(ToUnitType(unit));
  }

  template <UnitEnum E>
  KRYS_NODISCARD constexpr bool ConversionToCanonicalUnitRequiresConversionData(E unit) noexcept
  {
    return css::ConversionToCanonicalUnitRequiresConversionData(ToUnitType(unit));
  }

  /// @brief @p value in @p from converted to `To`, a unit of the same quantity with a fixed ratio to it.
  template <auto To, typename T>
  requires UnitEnum<decltype(To)>
  KRYS_NODISCARD constexpr T ConvertUnit(T value, decltype(To) from) noexcept
  {
    auto converted = css::ConvertUnit(static_cast<double>(value), ToUnitType(from), ToUnitType(To));
    krys_debug_assert(converted.has_value());
    return static_cast<T>(converted.value_or(0.0));
  }

  template <auto unit, typename T>
  KRYS_NODISCARD constexpr decltype(auto) ConvertToValueInUnitsOf(T value) noexcept
  requires SameType<typename T::UnitType, decltype(unit)>
  {
    return ConvertUnit<unit>(value.Value, value.Unit);
  }

  namespace detail
  {
    // Whether a unit enum's traits agree with the units it lists: they all measure its category, and its
    // canonical unit is its category's (but for integers, whose canonical unit is a number).
    template <UnitEnum E>
    KRYS_NODISCARD consteval bool TraitsAgreeWithUnits() noexcept
    {
      for (auto unit : UnitTraits<E>::UnitTypes)
      {
        if (CategoryForUnitType(unit) != UnitTraits<E>::Category)
        {
          return false;
        }
      }
      return UnitTraits<E>::Category == Category::Integer
             || ToUnitType(UnitTraits<E>::Canonical) == CanonicalUnitTypeForCategory(UnitTraits<E>::Category);
    }

    // Whether composite enum `C` starts with the units of `E` in the same order, so casting between them by
    // value keeps the unit.
    template <CompositeUnitEnum C, UnitEnum E>
    KRYS_NODISCARD consteval bool StartsWithUnitsOf() noexcept
    {
      for (auto i = 0uz; i < UnitTraits<E>::Count; ++i)
      {
        if (UnitTraits<C>::UnitTypes[i] != UnitTraits<E>::UnitTypes[i])
        {
          return false;
        }
      }
      return true;
    }
  }
}
