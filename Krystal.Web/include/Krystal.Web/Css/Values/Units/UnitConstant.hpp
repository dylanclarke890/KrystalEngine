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
#include "Krystal.Web/Css/Values/Units/UnitConcepts.hpp"

namespace krys::web::css
{
  /// @brief A number with a unit that its type has, from C++ such as `10_css_px`.
  template <auto unitValue>
  requires UnitEnum<decltype(unitValue)>
  struct UnitConstant
  {
    using UnitType = decltype(unitValue);

    constexpr static UnitType Unit = unitValue;
    double Value;

    constexpr explicit UnitConstant(double initialValue) : Value {initialValue}
    {
    }

    // Synthesize all comparison and equality operators.

    constexpr auto operator<=>(const UnitConstant &) const = default;

    // Support unary operators.

    constexpr UnitConstant operator+()
    {
      return UnitConstant {Value};
    }

    constexpr UnitConstant operator-()
    {
      return UnitConstant {-Value};
    }

    // Support addition between `UnitConstant` and machine numeric types.

    constexpr UnitConstant &operator+=(const UnitConstant &rhs)
    {
      Value += rhs.Value;
      return *this;
    }

    constexpr UnitConstant &operator+=(const ConvertibleTo<double> auto &rhs)
    {
      Value += static_cast<double>(rhs);
      return *this;
    }

    friend constexpr UnitConstant operator+(const UnitConstant &lhs, const UnitConstant &rhs)
    {
      return UnitConstant {lhs.Value + rhs.Value};
    }

    friend constexpr UnitConstant operator+(const UnitConstant &lhs, const ConvertibleTo<double> auto &rhs)
    {
      return UnitConstant {lhs.Value + static_cast<double>(rhs)};
    }

    friend constexpr UnitConstant operator+(const ConvertibleTo<double> auto &lhs, const UnitConstant &rhs)
    {
      return UnitConstant {static_cast<double>(lhs) + rhs.Value};
    }

    // Support subtraction between `UnitConstant` and machine numeric types.

    constexpr UnitConstant &operator-=(const UnitConstant &rhs)
    {
      Value -= rhs.Value;
      return *this;
    }

    constexpr UnitConstant &operator-=(const ConvertibleTo<double> auto &rhs)
    {
      Value -= static_cast<double>(rhs);
      return *this;
    }

    friend constexpr UnitConstant operator-(const UnitConstant &lhs, const UnitConstant &rhs)
    {
      return UnitConstant {lhs.Value - rhs.Value};
    }

    friend constexpr UnitConstant operator-(const UnitConstant &lhs, const ConvertibleTo<double> auto &rhs)
    {
      return UnitConstant {lhs.Value - static_cast<double>(rhs)};
    }

    friend constexpr UnitConstant operator-(const ConvertibleTo<double> auto &lhs, const UnitConstant &rhs)
    {
      return UnitConstant {static_cast<double>(lhs) - rhs.Value};
    }

    // Support multiplication between `UnitConstant` and machine numeric types.

    constexpr UnitConstant &operator*=(const ConvertibleTo<double> auto &rhs)
    {
      Value *= static_cast<double>(rhs);
      return *this;
    }

    friend constexpr UnitConstant operator*(const UnitConstant &lhs, const ConvertibleTo<double> auto &rhs)
    {
      return UnitConstant {lhs.Value * static_cast<double>(rhs)};
    }

    friend constexpr UnitConstant operator*(const ConvertibleTo<double> auto &lhs, const UnitConstant &rhs)
    {
      return UnitConstant {static_cast<double>(lhs) * rhs.Value};
    }

    // Support division between `UnitConstant` and machine numeric types.

    constexpr UnitConstant &operator/=(const ConvertibleTo<double> auto &rhs)
    {
      Value /= static_cast<double>(rhs);
      return *this;
    }

    friend constexpr UnitConstant operator/(const UnitConstant &lhs, const ConvertibleTo<double> auto &rhs)
    {
      return UnitConstant {lhs.Value / static_cast<double>(rhs)};
    }
  };

/// @brief Defines the literal `_css_name`, such as `10_css_px`, for the unit @p type.
#define KRYS_DEFINE_CSS_UNIT_LITERAL(type, name)                                                             \
  inline namespace literals                                                                                  \
  {                                                                                                          \
    consteval UnitConstant<type> operator""_css_##name(long double value)                                    \
    {                                                                                                        \
      return UnitConstant<type> {static_cast<double>(value)};                                                \
    }                                                                                                        \
                                                                                                             \
    consteval UnitConstant<type> operator""_css_##name(unsigned long long value)                             \
    {                                                                                                        \
      return UnitConstant<type> {static_cast<double>(value)};                                                \
    }                                                                                                        \
  }
}
