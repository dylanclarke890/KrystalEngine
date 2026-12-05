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

// Umbrella header for family of CSS numeric types.

#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumeric.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"

namespace krys::web::css::specified
{
  template <Range nR, Range pR, typename V>
  struct NumberOrPercentage;

  template <Range nR, Range pR, typename V>
  struct NumberOrPercentageResolvedToNumber;
}

namespace krys
{
  template <krys::web::css::Range nR, krys::web::css::Range pR, typename V>
  struct MarkableTraits<krys::web::css::specified::NumberOrPercentage<nR, pR, V>>;

  template <krys::web::css::Range nR, krys::web::css::Range pR, typename V>
  struct MarkableTraits<krys::web::css::specified::NumberOrPercentageResolvedToNumber<nR, pR, V>>;
}

namespace krys::web::css::specified
{
  // NOTE: This is spelled with an explicit "Or" to distinguish it from types like
  // AnglePercentage/LengthPercentage that have behavior distinctions beyond just being a union of the two
  // types (specifically, calc() has specific behaviors for those types).
  template <Range nR = All, Range pR = nR, typename V = double>
  struct NumberOrPercentage
  {
    friend struct krys::MarkableTraits<NumberOrPercentage>;

    using Number = Number<nR, V>;
    using Percentage = Percentage<pR, V>;

  private:
    Variant<PrimitiveDataEmptyToken, Number, Percentage> _value;

  public:
    NumberOrPercentage(Variant<Number, Percentage> &&value) noexcept
        : _value {krys::SwitchOn(
            krys::move(value), [](auto &&alternative)
            { return Variant<PrimitiveDataEmptyToken, Number, Percentage> {krys::move(alternative)}; })}
    {
    }

    NumberOrPercentage(typename Number::Raw value) noexcept : _value {Number {krys::move(value)}}
    {
    }

    NumberOrPercentage(Number value) noexcept : _value {krys::move(value)}
    {
    }

    NumberOrPercentage(typename Percentage::Raw value) noexcept : _value {Percentage {krys::move(value)}}
    {
    }

    NumberOrPercentage(Percentage value) noexcept : _value {krys::move(value)}
    {
    }

    KRYS_NODISCARD bool operator==(const NumberOrPercentage &) const noexcept = default;

    template <typename... F>
    KRYS_NODISCARD decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);
      using ResultType = decltype(visitor(std::declval<Number>()));

      return krys::SwitchOn(
        _value, [](PrimitiveDataEmptyToken) -> ResultType { krys_unreachable(); },
        [&](const Number &number) -> ResultType { return visitor(number); },
        [&](const Percentage &percentage) -> ResultType { return visitor(percentage); });
    }

  private:
    explicit NumberOrPercentage(PrimitiveDataEmptyToken token) noexcept : _value {krys::move(token)}
    {
    }

    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      return std::holds_alternative<PrimitiveDataEmptyToken>(_value);
    }
  };

  template <Range nR = All, Range pR = nR, typename V = double>
  struct NumberOrPercentageResolvedToNumber
  {
    friend struct krys::MarkableTraits<NumberOrPercentageResolvedToNumber>;

    using Number = Number<nR, V>;
    using Percentage = Percentage<pR, V>;

  private:
    Variant<PrimitiveDataEmptyToken, Number, Percentage> _value;

  public:
    NumberOrPercentageResolvedToNumber(Variant<Number, Percentage> &&value) noexcept
        : _value {krys::SwitchOn(
            krys::move(value), [](auto &&alternative)
            { return Variant<PrimitiveDataEmptyToken, Number, Percentage> {krys::move(alternative)}; })}
    {
    }

    NumberOrPercentageResolvedToNumber(typename Number::Raw value) noexcept
        : _value {Number {krys::move(value)}}
    {
    }

    NumberOrPercentageResolvedToNumber(Number value) noexcept : _value {krys::move(value)}
    {
    }

    NumberOrPercentageResolvedToNumber(typename Percentage::Raw value) noexcept
        : _value {Percentage {krys::move(value)}}
    {
    }

    NumberOrPercentageResolvedToNumber(Percentage value) noexcept : _value {krys::move(value)}
    {
    }

    KRYS_NODISCARD bool operator==(const NumberOrPercentageResolvedToNumber &) const noexcept = default;

    template <typename... F>
    KRYS_NODISCARD decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);
      using ResultType = decltype(visitor(std::declval<Number>()));

      return krys::SwitchOn(
        _value, [](PrimitiveDataEmptyToken) -> ResultType { krys_unreachable(); },
        [&](const Number &number) -> ResultType { return visitor(number); },
        [&](const Percentage &percentage) -> ResultType { return visitor(percentage); });
    }

  private:
    explicit NumberOrPercentageResolvedToNumber(PrimitiveDataEmptyToken token) noexcept
        : _value {krys::move(token)}
    {
    }

    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      return std::holds_alternative<PrimitiveDataEmptyToken>(_value);
    }
  };
}

namespace krys::web::css
{
  template <Range nR, Range pR, typename V>
  constexpr inline auto TreatAsVariantLike<css::specified::NumberOrPercentage<nR, pR, V>> = true;

  template <Range nR, Range pR, typename V>
  constexpr inline auto TreatAsVariantLike<css::specified::NumberOrPercentageResolvedToNumber<nR, pR, V>> =
    true;
}

namespace krys
{
  template <krys::web::css::Range nR, krys::web::css::Range pR, typename V>
  struct MarkableTraits<krys::web::css::specified::NumberOrPercentage<nR, pR, V>>
  {
    KRYS_NODISCARD static bool
      IsEmptyValue(const krys::web::css::specified::NumberOrPercentage<nR, pR, V> &value) noexcept
    {
      return value.IsEmpty();
    }

    KRYS_NODISCARD static krys::web::css::specified::NumberOrPercentage<nR, pR, V> EmptyValue() noexcept
    {
      return krys::web::css::specified::NumberOrPercentage<nR, pR, V>(
        krys::web::css::specified::PrimitiveDataEmptyToken {});
    }
  };

  template <krys::web::css::Range nR, krys::web::css::Range pR, typename V>
  struct MarkableTraits<krys::web::css::specified::NumberOrPercentageResolvedToNumber<nR, pR, V>>
  {
    KRYS_NODISCARD static bool IsEmptyValue(
      const krys::web::css::specified::NumberOrPercentageResolvedToNumber<nR, pR, V> &value) noexcept
    {
      return value.IsEmpty();
    }

    KRYS_NODISCARD static krys::web::css::specified::NumberOrPercentageResolvedToNumber<nR, pR, V>
      EmptyValue() noexcept
    {
      return krys::web::css::specified::NumberOrPercentageResolvedToNumber<nR, pR, V>(
        krys::web::css::specified::PrimitiveDataEmptyToken {});
    }
  };
}
