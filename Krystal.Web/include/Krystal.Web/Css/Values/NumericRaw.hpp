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
#include "Krystal.Web/Css/Values/Range.hpp"
#include "Krystal.Web/Css/Values/Units.hpp"

namespace krys::web::css
{
  /// @brief The value of an empty `Markable` number.
  struct NumericEmptyToken
  {
    KRYS_NODISCARD constexpr bool operator==(const NumericEmptyToken &) const noexcept = default;
  };

  /// @brief Default implementation of `PrimitiveNumericRaw` for numeric types with a unit specifier.
  template <typename U, Range R>
  struct PrimitiveNumericRaw
  {
    using UnitType = U;
    using UnitTraits = css::UnitTraits<UnitType>;

    constexpr static auto Range = R;
    constexpr static auto Category = UnitTraits::Category;

    static_assert(UnitTraits::IsValidRangeForCategory(Range));

    UnitType Unit;
    double Value;

    /// @brief Allows initialization from unit value of the same unit type and a value.
    /// @example
    ///    AngleRaw<R> foo { AngleUnit::Deg, 0 };
    constexpr PrimitiveNumericRaw(UnitType unit, double value) : Unit {unit}, Value {value}
    {
    }

    /// @brief Allows initialization from a literal with the same unit type.
    /// @example
    ///    AngleRaw<R> foo { 0_css_deg };
    template <UnitType UnitValue>
    constexpr PrimitiveNumericRaw(ValueLiteral<UnitValue> literal)
        : Unit {literal.Unit}, Value {literal.Value}
    {
    }

    /// @brief Allows initialization from nested unit types if the type is composite.
    /// @example
    ///    AnglePercentageRaw<R> foo { AngleUnit::Deg, 0 };
    ///    AnglePercentageRaw<R> foo { PercentageUnit::Percentage, 0 };
    constexpr PrimitiveNumericRaw(NestedUnitEnumOf<UnitType> auto unit, double value)
        : Unit {UnitUpcast<UnitType>(unit)}, Value {value}
    {
    }

    /// @brief Allows initialization from raw value of one of the nested unit types if the type is composite.
    /// @example
    ///    AnglePercentageRaw<R> foo { AngleRaw<R> { ... } };
    ///    AnglePercentageRaw<R> foo { PercentageRaw<R> { ... } };
    template <typename T>
    requires NumericRaw<T> && NestedUnitEnumOf<typename T::UnitType, UnitType>
    constexpr PrimitiveNumericRaw(T other) : Unit {UnitUpcast<UnitType>(other.Unit)}, Value {other.Value}
    {
    }

    /// @brief Allows initialization from literal value of one of the nested unit types if the type is
    /// composite.
    /// @example
    ///    AnglePercentageRaw<R> foo { 0_css_deg };
    ///    AnglePercentageRaw<R> foo { 0_css_percentage };
    template <NestedUnitEnumOf<UnitType> E, E UnitValue>
    constexpr PrimitiveNumericRaw(ValueLiteral<UnitValue> literal)
        : Unit {UnitUpcast<UnitType>(literal.Unit)}, Value {literal.Value}
    {
    }

    constexpr bool operator==(const PrimitiveNumericRaw &) const = default;

    template <typename T>
    requires NumericRaw<T> && NestedUnitEnumOf<typename T::UnitType, UnitType>
    constexpr bool operator==(const T &other) const
    {
      return Unit == other.Unit && Value == other.Value;
    }

    template <UnitType UnitValue>
    constexpr bool operator==(const ValueLiteral<UnitValue> &other) const
    {
      return Unit == other.Unit && Value == other.Value;
    }

    template <NestedUnitEnumOf<UnitType> E, E UnitValue>
    constexpr bool operator==(const ValueLiteral<UnitValue> &other) const
    {
      return Unit == UnitUpcast<UnitType>(other.Unit) && Value == other.Value;
    }
  };

  /// @brief Specialization of `PrimitiveNumericRaw` for numeric types with only a single possible
  /// unit type (e.g. IntegerUnit, NumberUnit, PercentageUnit, FlexUnit).
  template <SingleValueUnitEnum U, Range R>
  struct PrimitiveNumericRaw<U, R>
  {
    using UnitType = U;
    using UnitTraits = css::UnitTraits<UnitType>;

    constexpr static auto Range = R;
    constexpr static auto Category = UnitTraits::Category;

    static_assert(UnitTraits::IsValidRangeForCategory(Range));

    constexpr static auto Unit = UnitTraits::Canonical;
    double Value;

    template <typename T>
    requires Integral<T> || FloatingPoint<T>
    constexpr PrimitiveNumericRaw(T value) : Value {static_cast<double>(value)}
    {
    }

    /// @brief Constructor is required to allow generic code to uniformly initialize primitives.
    template <typename T>
    requires Integral<T> || FloatingPoint<T>
    constexpr PrimitiveNumericRaw(UnitType, T value) : Value {static_cast<double>(value)}
    {
    }

    template <auto UnitValue>
    requires SameType<decltype(UnitValue), UnitType>
    constexpr PrimitiveNumericRaw(ValueLiteral<UnitValue> literal) : Value {literal.Value}
    {
    }

    /// @brief Compares two `PrimitiveNumericRaw` objects for equality.
    constexpr bool operator==(const PrimitiveNumericRaw &) const = default;

    template <auto UnitValue>
    requires SameType<decltype(UnitValue), UnitType>
    constexpr bool operator==(const ValueLiteral<UnitValue> &literal) const
    {
      return Value == literal.Value;
    }
  };

  template <Range R = All>
  using IntegerRaw = PrimitiveNumericRaw<IntegerUnit, R>;

  template <Range R = All>
  using NumberRaw = PrimitiveNumericRaw<NumberUnit, R>;

  template <Range R = All>
  using PercentageRaw = PrimitiveNumericRaw<PercentageUnit, R>;

  template <Range R = All>
  using AngleRaw = PrimitiveNumericRaw<AngleUnit, R>;

  template <Range R = All>
  using LengthRaw = PrimitiveNumericRaw<LengthUnit, R>;

  template <Range R = All>
  using TimeRaw = PrimitiveNumericRaw<TimeUnit, R>;

  template <Range R = All>
  using FrequencyRaw = PrimitiveNumericRaw<FrequencyUnit, R>;

  template <Range R = NonNegative>
  using ResolutionRaw = PrimitiveNumericRaw<ResolutionUnit, R>;

  template <Range R = All>
  using FlexRaw = PrimitiveNumericRaw<FlexUnit, R>;

  template <Range R = All>
  using AnglePercentageRaw = PrimitiveNumericRaw<AnglePercentageUnit, R>;

  template <Range R = All>
  using LengthPercentageRaw = PrimitiveNumericRaw<LengthPercentageUnit, R>;
}
