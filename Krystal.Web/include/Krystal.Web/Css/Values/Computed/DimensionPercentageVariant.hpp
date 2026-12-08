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
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/CompactVariant.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Values/Specified/PrimitiveKeyword.hpp"
#include "Krystal.Web/Css/Values/Units.hpp"
#include <utility>

namespace krys::web::css::computed
{
  /// @brief A length in `__qem`, which is otherwise the same as any other length.
  template <typename T>
  struct QuirkyDimension
  {
    T Value;

    KRYS_NODISCARD constexpr bool operator==(const QuirkyDimension &) const noexcept = default;
  };

  /// @brief A dimension, percentage, `calc()` or one of the keywords @p Ks, in 8 bytes. What
  /// `LengthPercentage` and `LengthPercentageOrKeyword` have in common.
  /// @tparam AllowsQuirk Whether a dimension can be quirky, which only `HasQuirk` and equality show.
  template <typename TFixed, typename TPercentage, typename TCalc, bool AllowsQuirk,
            css::specified::PrimitiveKeyword... Ks>
  struct DimensionPercentageVariant
  {
    using Fixed = TFixed;
    using Percentage = TPercentage;
    using Calc = TCalc;

  private:
    using Representation =
      conditional_t<AllowsQuirk, CompactVariant<Ks..., Fixed, Percentage, Calc, QuirkyDimension<Fixed>>,
                    CompactVariant<Ks..., Fixed, Percentage, Calc>>;

    Representation _value;

  public:
    template <OneOf<Ks...> K>
    DimensionPercentageVariant(K keyword) noexcept : _value {std::in_place_type<K>, keyword}
    {
    }

    DimensionPercentageVariant(Fixed fixed) noexcept : _value {std::in_place_type<Fixed>, fixed}
    {
    }

    DimensionPercentageVariant(Fixed fixed, bool hasQuirk) noexcept
    requires AllowsQuirk
        : _value {hasQuirk ? Representation {std::in_place_type<QuirkyDimension<Fixed>>, fixed}
                           : Representation {std::in_place_type<Fixed>, fixed}}
    {
    }

    DimensionPercentageVariant(Percentage percentage) noexcept
        : _value {std::in_place_type<Percentage>, percentage}
    {
    }

    DimensionPercentageVariant(Calc calc) noexcept : _value {std::in_place_type<Calc>, krys::move(calc)}
    {
    }

    DimensionPercentageVariant(css::ValueLiteral<Fixed::UnitTraits::Canonical> literal) noexcept
        : DimensionPercentageVariant {Fixed {literal}}
    {
    }

    DimensionPercentageVariant(css::ValueLiteral<Percentage::UnitTraits::Canonical> literal) noexcept
        : DimensionPercentageVariant {Percentage {literal}}
    {
    }

    template <typename T>
    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool HoldsAlternative() const noexcept
    {
      if constexpr (AllowsQuirk && SameType<T, Fixed>)
      {
        return _value.template HoldsAlternative<Fixed>() || HasQuirk();
      }
      else
      {
        return _value.template HoldsAlternative<T>();
      }
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsFixed() const noexcept
    {
      return HoldsAlternative<Fixed>();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsPercent() const noexcept
    {
      return HoldsAlternative<Percentage>();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsCalculated() const noexcept
    {
      return HoldsAlternative<Calc>();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsPercentOrCalculated() const noexcept
    {
      return IsPercent() || IsCalculated();
    }

    /// @brief Whether this isn't a keyword.
    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsSpecified() const noexcept
    {
      return IsFixed() || IsPercent() || IsCalculated();
    }

    KRYS_NODISCARD bool HasQuirk() const noexcept
    requires AllowsQuirk
    {
      return _value.template HoldsAlternative<QuirkyDimension<Fixed>>();
    }

    KRYS_NODISCARD bool HasSameType(const DimensionPercentageVariant &other) const noexcept
    {
      return _value.index() == other._value.index() || (IsFixed() && other.IsFixed());
    }

    /// @brief Whether the value is sure to be 0, which keywords and `calc()` aren't.
    KRYS_NODISCARD bool IsKnownZero() const noexcept
    requires(Fixed::Range.Min <= 0 && Fixed::Range.Max >= 0)
    {
      return TestNumber([](auto number) { return number == 0; }, false);
    }

    /// @brief Whether the value is sure to be more than 0, which keywords and `calc()` aren't.
    KRYS_NODISCARD bool IsKnownPositive() const noexcept
    requires(Fixed::Range.Max > 0)
    {
      return TestNumber([](auto number) { return number > 0; }, false);
    }

    /// @brief Whether the value is sure to be less than 0, which keywords and `calc()` aren't.
    KRYS_NODISCARD bool IsKnownNegative() const noexcept
    requires(Fixed::Range.Min < 0)
    {
      return TestNumber([](auto number) { return number < 0; }, false);
    }

    /// @brief Whether the value could be 0, as keywords and `calc()` could.
    KRYS_NODISCARD bool IsPossiblyZero() const noexcept
    requires(Fixed::Range.Min <= 0 && Fixed::Range.Max >= 0)
    {
      return TestNumber([](auto number) { return number == 0; }, true);
    }

    /// @brief Whether the value could be more than 0, as keywords and `calc()` could.
    KRYS_NODISCARD bool IsPossiblyPositive() const noexcept
    requires(Fixed::Range.Max > 0)
    {
      return TestNumber([](auto number) { return number > 0; }, true);
    }

    /// @brief Whether the value could be less than 0, as keywords and `calc()` could.
    KRYS_NODISCARD bool IsPossiblyNegative() const noexcept
    requires(Fixed::Range.Min < 0)
    {
      return TestNumber([](auto number) { return number < 0; }, true);
    }

    KRYS_NODISCARD Maybe<Fixed> TryFixed() const noexcept
    {
      return SwitchOn([](const Fixed &fixed) -> Maybe<Fixed> { return fixed; },
                      [](const auto &) -> Maybe<Fixed> { return null; });
    }

    KRYS_NODISCARD Maybe<Percentage> TryPercentage() const noexcept
    {
      return SwitchOn([](const Percentage &percentage) -> Maybe<Percentage> { return percentage; },
                      [](const auto &) -> Maybe<Percentage> { return null; });
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      if constexpr (AllowsQuirk)
      {
        auto visitor = krys::CreateVisitor(std::forward<F>(f)...);
        return _value.SwitchOn(
          [&]<typename T>(const T &alternative) -> decltype(auto)
          {
            if constexpr (SameType<T, QuirkyDimension<Fixed>>)
            {
              return visitor(alternative.Value);
            }
            else
            {
              return visitor(alternative);
            }
          });
      }
      else
      {
        return _value.SwitchOn(std::forward<F>(f)...);
      }
    }

    KRYS_NODISCARD bool operator==(const DimensionPercentageVariant &) const noexcept = default;

  private:
    template <typename F>
    KRYS_NODISCARD bool TestNumber(const F &test, bool otherwise) const noexcept
    {
      return SwitchOn(
        [&](const Fixed &fixed)
        {
          if constexpr (requires { fixed.UnresolvedValue(); })
          {
            return test(fixed.UnresolvedValue());
          }
          else
          {
            return test(fixed.Value);
          }
        },
        [&](const Percentage &percentage) { return test(percentage.Value); },
        [&](const auto &) { return otherwise; });
    }
  };
}
