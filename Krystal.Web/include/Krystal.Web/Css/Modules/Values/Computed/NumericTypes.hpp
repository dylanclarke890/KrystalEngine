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
#include "Krystal.Web/Css/Modules/Values/Computed/PrimitiveNumeric.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/PrimitiveNumericOrKeyword.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"

namespace krys::web::css::computed
{
  template <css::Range nR, css::Range pR, typename V>
  struct NumberOrPercentage;
}

namespace krys
{
  template <web::css::Range nR, web::css::Range pR, typename V>
  struct MarkableTraits<web::css::computed::NumberOrPercentage<nR, pR, V>>;
}

namespace krys::web::css::computed
{
  // NOTE: This is spelled with an explicit "Or" to distinguish it from types like
  // AnglePercentage/LengthPercentage that have behavior distinctions beyond just being a union of the two
  // types (specifically, calc() has specific behaviors for those types).
  template <css::Range nR = css::All, css::Range pR = nR, typename V = double>
  struct NumberOrPercentage
  {
    friend struct krys::MarkableTraits<NumberOrPercentage>;

    using Number = Number<nR, V>;
    using Percentage = Percentage<pR, V>;

  private:
    Variant<css::specified::PrimitiveDataEmptyToken, Number, Percentage> _value;

  public:
    NumberOrPercentage(Variant<Number, Percentage> &&value) noexcept
        : _value {
            krys::SwitchOn(krys::move(value),
                           [](auto &&alternative)
                           {
                             return Variant<css::specified::PrimitiveDataEmptyToken, Number, Percentage> {
                               krys::move(alternative)};
                           })}
    {
    }

    NumberOrPercentage(Number value) noexcept : _value {krys::move(value)}
    {
    }

    NumberOrPercentage(Percentage value) noexcept : _value {krys::move(value)}
    {
    }

    KRYS_NODISCARD bool operator==(const NumberOrPercentage &) const noexcept = default;

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);
      using ResultType = decltype(visitor(std::declval<Number>()));

      return krys::SwitchOn(
        _value, [](css::specified::PrimitiveDataEmptyToken) -> ResultType { krys_unreachable(); },
        [&](const Number &number) -> ResultType { return visitor(number); },
        [&](const Percentage &percentage) -> ResultType { return visitor(percentage); });
    }

  private:
    explicit NumberOrPercentage(css::specified::PrimitiveDataEmptyToken token) noexcept
        : _value {krys::move(token)}
    {
    }

    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      return std::holds_alternative<css::specified::PrimitiveDataEmptyToken>(_value);
    }
  };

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

  // Standard Numbers
  using NumberAll = Number<css::All>;
  using NumberNonNegative = Number<css::NonNegative>;

  // Standard Angles
  using AngleAllFloat = Angle<css::All, float>;

  // Standard Lengths
  using LengthAll = Length<css::All>;
  using LengthNonNegative = Length<css::NonNegative>;

  // Standard LengthPercentages
  using LengthPercentageAll = LengthPercentage<css::All>;
  using LengthPercentageNonNegative = LengthPercentage<css::NonNegative>;

  // Standard Percentages
  using PercentageAll = Percentage<css::All>;
  using PercentageNonNegative = Percentage<css::NonNegative>;
  using PercentageAllFloat = Percentage<css::All, float>;
  using PercentageNonNegativeFloat = Percentage<css::NonNegative, float>;
  using Percentage0To100 = LengthPercentage<css::Range {0, 100}>;

  // Standard Points
  using LengthPercentageSpaceSeparatedPointAll = css::SpaceSeparatedPoint<LengthPercentageAll>;
  using LengthPercentageSpaceSeparatedPointNonNegative =
    css::SpaceSeparatedPoint<LengthPercentageNonNegative>;

  // Standard Sizes
  using LengthPercentageSpaceSeparatedSizeAll = css::SpaceSeparatedSize<LengthPercentageAll>;
  using LengthPercentageSpaceSeparatedSizeNonNegative = css::SpaceSeparatedSize<LengthPercentageNonNegative>;
  using LengthPercentageMinimallySerialisingSpaceSeparatedSizeAll =
    css::MinimallySerialisingSpaceSeparatedSize<LengthPercentageAll>;
  using LengthPercentageMinimallySerialisingSpaceSeparatedSizeNonNegative =
    css::MinimallySerialisingSpaceSeparatedSize<LengthPercentageNonNegative>;

  // MARK: CSS -> Style
}

namespace krys::web::style
{
  template <auto nR, auto pR, typename V>
  struct ToStyleMapping<css::specified::NumberOrPercentage<nR, pR, V>>
  {
    using type = css::computed::NumberOrPercentage<nR, pR, V>;
  };

  template <auto nR, auto pR, typename V>
  struct ToStyleMapping<css::specified::NumberOrPercentageResolvedToNumber<nR, pR, V>>
  {
    using type = css::computed::NumberOrPercentageResolvedToNumber<nR, pR, V>;
  };
}

namespace krys::web::style
{
  // MARK: Style -> CSS

  template <auto nR, auto pR, typename V>
  struct ToCSSMapping<css::computed::NumberOrPercentage<nR, pR, V>>
  {
    using type = css::specified::NumberOrPercentage<nR, pR, V>;
  };

  template <auto nR, auto pR, typename V>
  struct ToCSSMapping<css::computed::NumberOrPercentageResolvedToNumber<nR, pR, V>>
  {
    using type = css::specified::NumberOrPercentageResolvedToNumber<nR, pR, V>;
  };
}

namespace krys
{
  template <web::css::Range nR, web::css::Range pR, typename V>
  struct MarkableTraits<web::css::computed::NumberOrPercentage<nR, pR, V>>
  {
    KRYS_NODISCARD static bool
      IsEmptyValue(const web::css::computed::NumberOrPercentage<nR, pR, V> &value) noexcept
    {
      return value.IsEmpty();
    }

    KRYS_NODISCARD static web::css::computed::NumberOrPercentage<nR, pR, V> EmptyValue() noexcept
    {
      return web::css::computed::NumberOrPercentage<nR, pR, V>(
        web::css::specified::PrimitiveDataEmptyToken {});
    }
  };
}

namespace krys::web::css
{
  template <auto nR, auto pR, typename V>
  constexpr inline auto TreatAsVariantLike<css::computed::NumberOrPercentage<nR, pR, V>> = true;
}
