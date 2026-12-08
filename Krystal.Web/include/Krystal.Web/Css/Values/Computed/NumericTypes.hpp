/*
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Values/Computed/PrimitiveNumeric.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"
#include "Krystal.Web/Css/Values/Specified/PrimitiveNumeric.hpp"

namespace krys::web::css::computed
{
  /// @brief A `<number>` or a `<percentage>`, which computes to the number it's the same as.
  template <css::Range nR = css::All, css::Range pR = nR, typename V = double>
  struct NumberOrPercentageResolvedToNumber
  {
    using Number = Number<nR, V>;
    using Percentage = Percentage<pR, V>;

    Number Value {0};

    constexpr NumberOrPercentageResolvedToNumber(Number number) noexcept : Value {number}
    {
    }

    constexpr NumberOrPercentageResolvedToNumber(Percentage percentage) noexcept
        : Value {percentage.Value / static_cast<V>(100)}
    {
    }

    constexpr NumberOrPercentageResolvedToNumber(typename Number::ResolvedValueType value) noexcept
        : NumberOrPercentageResolvedToNumber {Number {value}}
    {
    }

    constexpr NumberOrPercentageResolvedToNumber(css::ValueLiteral<css::NumberUnit::Number> literal) noexcept
        : NumberOrPercentageResolvedToNumber {Number {literal}}
    {
    }

    constexpr NumberOrPercentageResolvedToNumber(
      css::ValueLiteral<css::PercentageUnit::Percentage> literal) noexcept
        : NumberOrPercentageResolvedToNumber {Percentage {literal}}
    {
    }

    KRYS_NODISCARD constexpr bool IsZero() const noexcept
    {
      return Value.IsZero();
    }

    KRYS_NODISCARD constexpr bool
      operator==(const NumberOrPercentageResolvedToNumber &) const noexcept = default;

    KRYS_NODISCARD constexpr bool operator==(typename Number::ResolvedValueType other) const noexcept
    {
      return Value.Value == other;
    }
  };
}

namespace krys::web::css
{
  template <auto nR, auto pR>
  struct ComputedNumericMapping<specified::NumberOrPercentage<nR, pR>>
  {
    using type = computed::NumberOrPercentageResolvedToNumber<nR, pR>;
  };
}
