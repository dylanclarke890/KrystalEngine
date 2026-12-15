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
#include "Krystal.Web/CSS/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/CSS/Values/Units/AnglePercentageUnit.hpp"
#include "Krystal.Web/CSS/Values/Units/AngleUnit.hpp"
#include "Krystal.Web/CSS/Values/Units/FlexUnit.hpp"
#include "Krystal.Web/CSS/Values/Units/FrequencyUnit.hpp"
#include "Krystal.Web/CSS/Values/Units/IntegerUnit.hpp"
#include "Krystal.Web/CSS/Values/Units/LengthPercentageUnit.hpp"
#include "Krystal.Web/CSS/Values/Units/LengthUnit.hpp"
#include "Krystal.Web/CSS/Values/Units/NumberUnit.hpp"
#include "Krystal.Web/CSS/Values/Units/PercentageUnit.hpp"
#include "Krystal.Web/CSS/Values/Units/ResolutionUnit.hpp"
#include "Krystal.Web/CSS/Values/Units/TimeUnit.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitConcepts.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitConstant.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitConversion.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitTraits.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitType.hpp"

namespace krys::web::css
{
  /// @brief A number that was written out with its unit, such as `10px`, and not a `calc()`.
  template <typename U, NumericRange R>
  struct NumericLiteral
  {
    using UnitType = U;
    using UnitTraits = css::UnitTraits<UnitType>;

    constexpr static auto Range = R;
    constexpr static auto Kind = UnitTraits::Kind;

    static_assert(UnitTraits::IsValidRangeForKind(Range));

    UnitType Unit;
    double Value;

    /// @brief Allows initialization from unit value of the same unit type and a value.
    /// @example
    ///    AngleLiteral<R> foo { AngleUnit::Deg, 0 };
    constexpr NumericLiteral(UnitType unit, double value) : Unit {unit}, Value {value}
    {
    }

    /// @brief Allows initialization from a constant with the same unit type.
    /// @example
    ///    AngleLiteral<R> foo { 0_css_deg };
    template <UnitType UnitValue>
    constexpr NumericLiteral(UnitConstant<UnitValue> constant) : Unit {constant.Unit}, Value {constant.Value}
    {
    }

    /// @brief Allows initialization from nested unit types if the type is composite.
    /// @example
    ///    AnglePercentageLiteral<R> foo { AngleUnit::Deg, 0 };
    ///    AnglePercentageLiteral<R> foo { PercentageUnit::Percentage, 0 };
    constexpr NumericLiteral(NestedUnitEnumOf<UnitType> auto unit, double value)
        : Unit {UnitUpcast<UnitType>(unit)}, Value {value}
    {
    }

    /// @brief Allows initialization from literal value of one of the nested unit types if the type is
    /// composite.
    /// @example
    ///    AnglePercentageLiteral<R> foo { AngleLiteral<R> { ... } };
    ///    AnglePercentageLiteral<R> foo { PercentageLiteral<R> { ... } };
    template <typename T>
    requires IsNumericLiteral<T> && NestedUnitEnumOf<typename T::UnitType, UnitType>
    constexpr NumericLiteral(T other) : Unit {UnitUpcast<UnitType>(other.Unit)}, Value {other.Value}
    {
    }

    /// @brief Allows initialization from constant value of one of the nested unit types if the type is
    /// composite.
    /// @example
    ///    AnglePercentageLiteral<R> foo { 0_css_deg };
    ///    AnglePercentageLiteral<R> foo { 0_css_percentage };
    template <NestedUnitEnumOf<UnitType> E, E UnitValue>
    constexpr NumericLiteral(UnitConstant<UnitValue> constant)
        : Unit {UnitUpcast<UnitType>(constant.Unit)}, Value {constant.Value}
    {
    }

    constexpr bool operator==(const NumericLiteral &) const = default;

    template <typename T>
    requires IsNumericLiteral<T> && NestedUnitEnumOf<typename T::UnitType, UnitType>
    constexpr bool operator==(const T &other) const
    {
      return Unit == other.Unit && Value == other.Value;
    }

    template <UnitType UnitValue>
    constexpr bool operator==(const UnitConstant<UnitValue> &other) const
    {
      return Unit == other.Unit && Value == other.Value;
    }

    template <NestedUnitEnumOf<UnitType> E, E UnitValue>
    constexpr bool operator==(const UnitConstant<UnitValue> &other) const
    {
      return Unit == UnitUpcast<UnitType>(other.Unit) && Value == other.Value;
    }
  };

  /// @brief Specialization of `NumericLiteral` for numeric types with only a single possible
  /// unit type (e.g. IntegerUnit, NumberUnit, PercentageUnit, FlexUnit).
  template <SingleValueUnitEnum U, NumericRange R>
  struct NumericLiteral<U, R>
  {
    using UnitType = U;
    using UnitTraits = UnitTraits<UnitType>;

    constexpr static auto Range = R;
    constexpr static auto Kind = UnitTraits::Kind;

    static_assert(UnitTraits::IsValidRangeForKind(Range));

    constexpr static auto Unit = UnitTraits::Canonical;
    double Value;

    template <typename T>
    requires Integral<T> || FloatingPoint<T>
    constexpr NumericLiteral(T value) : Value {static_cast<double>(value)}
    {
    }

    /// @brief Constructor is required to allow generic code to uniformly initialize primitives.
    template <typename T>
    requires Integral<T> || FloatingPoint<T>
    constexpr NumericLiteral(UnitType, T value) : Value {static_cast<double>(value)}
    {
    }

    template <auto UnitValue>
    requires SameType<decltype(UnitValue), UnitType>
    constexpr NumericLiteral(UnitConstant<UnitValue> constant) : Value {constant.Value}
    {
    }

    /// @brief Compares two `NumericLiteral` objects for equality.
    constexpr bool operator==(const NumericLiteral &) const = default;

    template <auto UnitValue>
    requires SameType<decltype(UnitValue), UnitType>
    constexpr bool operator==(const UnitConstant<UnitValue> &constant) const
    {
      return Value == constant.Value;
    }
  };

  template <NumericRange R = All>
  using IntegerLiteral = NumericLiteral<IntegerUnit, R>;

  template <NumericRange R = All>
  using NumberLiteral = NumericLiteral<NumberUnit, R>;

  template <NumericRange R = All>
  using PercentageLiteral = NumericLiteral<PercentageUnit, R>;

  template <NumericRange R = All>
  using AngleLiteral = NumericLiteral<AngleUnit, R>;

  template <NumericRange R = All>
  using LengthLiteral = NumericLiteral<LengthUnit, R>;

  template <NumericRange R = All>
  using TimeLiteral = NumericLiteral<TimeUnit, R>;

  template <NumericRange R = All>
  using FrequencyLiteral = NumericLiteral<FrequencyUnit, R>;

  template <NumericRange R = NonNegative>
  using ResolutionLiteral = NumericLiteral<ResolutionUnit, R>;

  template <NumericRange R = All>
  using FlexLiteral = NumericLiteral<FlexUnit, R>;

  template <NumericRange R = All>
  using AnglePercentageLiteral = NumericLiteral<AnglePercentageUnit, R>;

  template <NumericRange R = All>
  using LengthPercentageLiteral = NumericLiteral<LengthPercentageUnit, R>;

  /// @brief @p literal's value in its canonical unit. Lengths need more than the unit for that.
  template <typename U, NumericRange R>
  requires SameAsAnyOf<U, AngleUnit, TimeUnit, FrequencyUnit, ResolutionUnit>
  KRYS_NODISCARD double Canonicalize(NumericLiteral<U, R> literal) noexcept
  {
    return ConvertUnit<UnitTraits<U>::Canonical>(literal.Value, literal.Unit);
  }
}
