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
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Computed/DimensionPercentageVariant.hpp"
#include "Krystal.Web/Css/Values/Computed/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Css/Values/Traits/Evaluation.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include <type_traits>
#include <utility>

namespace krys::web::css::computed
{
  /// @brief A `<length-percentage>` in the range @p R, or one of the keywords @p Ks. Properties derive from
  /// it, and can add names for their keywords.
  template <css::NumericRange R, bool AllowsQuirk, css::specified::PrimitiveKeyword... Ks>
  struct LengthPercentageOrKeywordBase
      : DimensionPercentageVariant<typename computed::LengthPercentage<R>::Dimension,
                                   typename computed::LengthPercentage<R>::Percentage,
                                   typename computed::LengthPercentage<R>::Calc, AllowsQuirk, Ks...>
  {
    using Base = LengthPercentageOrKeywordBase;
    using LengthPercentage = computed::LengthPercentage<R>;
    using Fixed = typename LengthPercentage::Dimension;
    using Percentage = typename LengthPercentage::Percentage;
    using Calc = typename LengthPercentage::Calc;
    using Alternatives = DimensionPercentageVariant<Fixed, Percentage, Calc, AllowsQuirk, Ks...>;

    using Alternatives::Alternatives;

    LengthPercentageOrKeywordBase(const LengthPercentage &value) noexcept
        : Alternatives {value.SwitchOn([](const auto &alternative) -> Alternatives { return alternative; })}
    {
    }

    template <typename T>
    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool HoldsAlternative() const noexcept
    {
      if constexpr (SameType<T, LengthPercentage>)
      {
        return this->IsSpecified();
      }
      else
      {
        return Alternatives::template HoldsAlternative<T>();
      }
    }

    /// @brief The value without its keywords, or null if it's one.
    KRYS_NODISCARD Maybe<LengthPercentage> TryLengthPercentage() const noexcept
    {
      return this->SwitchOn([](const css::specified::PrimitiveKeyword auto &) -> Maybe<LengthPercentage>
                            { return null; }, [](const auto &alternative) -> Maybe<LengthPercentage>
                            { return LengthPercentage {alternative}; });
    }

    KRYS_NODISCARD bool operator==(const LengthPercentageOrKeywordBase &) const noexcept = default;
  };

  template <css::NumericRange R, css::specified::PrimitiveKeyword... Ks>
  using LengthPercentageOrKeyword = LengthPercentageOrKeywordBase<R, false, Ks...>;

  namespace detail_length_percentage
  {
    template <css::NumericRange R, bool AllowsQuirk, css::specified::PrimitiveKeyword... Ks>
    std::true_type IsOrKeyword(const LengthPercentageOrKeywordBase<R, AllowsQuirk, Ks...> *);

    std::false_type IsOrKeyword(const void *);
  }

  /// @brief Types derived from `LengthPercentageOrKeyword`.
  template <typename T>
  concept LengthPercentageOrKeywordDerived =
    css::VariantLike<T> && decltype(detail_length_percentage::IsOrKeyword(std::declval<const T *>()))::value;

  /// @brief A `<length-percentage>`, with keywords or without.
  template <typename T>
  concept LengthPercentageValue =
    css::VariantLike<T> && (LengthPercentageNumeric<T> || LengthPercentageOrKeywordDerived<T>);
}

namespace krys::web::css::traits
{
  // Defined in LengthPercentageBlending.hpp.
  template <computed::LengthPercentageOrKeywordDerived T>
  struct Blend<T>;
}

namespace krys::web::style
{
  /// @brief @p percentage of @p length. Dividing last keeps results that a double can hold exact.
  KRYS_NODISCARD constexpr double PercentageOf(double percentage, double length) noexcept
  {
    return length * percentage / 100.0;
  }

  namespace detail_length_percentage
  {
    /// @brief @p value with percentages of what @p reference returns, which is only called if it's needed.
    template <typename Result, css::computed::LengthPercentageValue T, typename F, typename TZoom,
              typename FKeyword>
    KRYS_NODISCARD Result Evaluate(const T &value, const F &reference, TZoom zoom,
                                   const FKeyword &keywordResult) noexcept
    {
      return value.SwitchOn(
        [&](const typename T::Fixed &fixed) -> Result { return Result(fixed.ResolveZoom(zoom)); },
        [&](const typename T::Percentage &percentage) -> Result
        { return Result(PercentageOf(percentage.Value, static_cast<double>(reference()))); },
        [&](const typename T::Calc &calc) -> Result
        { return Result(calc.Evaluate(static_cast<double>(reference()), zoom)); },
        [&](css::specified::PrimitiveKeyword auto) -> Result { return Result(keywordResult()); });
    }
  }

  /// @brief Takes the length that percentages are of, or a function for it. It's the result for keywords.
  template <css::computed::LengthPercentageValue T, typename Result>
  struct Evaluation<T, Result>
  {
    template <typename F, typename TZoom>
    requires InvocableReturns<Result, const F &>
    KRYS_NODISCARD Result operator()(const T &value, const F &reference, TZoom zoom) noexcept
    requires(requires(const typename T::Fixed &fixed) { fixed.ResolveZoom(zoom); })
    {
      return detail_length_percentage::Evaluate<Result>(value, reference, zoom, reference);
    }

    template <typename TZoom>
    KRYS_NODISCARD Result operator()(const T &value, Result reference, TZoom zoom) noexcept
    requires(requires(const typename T::Fixed &fixed) { fixed.ResolveZoom(zoom); })
    {
      auto getReference = [&]
      {
        return reference;
      };
      return detail_length_percentage::Evaluate<Result>(value, getReference, zoom, getReference);
    }
  };

  template <typename, typename>
  struct MinimumEvaluation;

  template <typename Result>
  struct EvaluationMinimumInvoker
  {
    template <typename StyleType, typename Reference, typename Zoom>
    KRYS_NODISCARD decltype(auto) operator()(const StyleType &value, Reference &&reference,
                                             Zoom &&zoom) const noexcept
    {
      return MinimumEvaluation<StyleType, Result> {}(value, std::forward<Reference>(reference),
                                                     std::forward<Zoom>(zoom));
    }
  };

  template <typename Result>
  constexpr EvaluationMinimumInvoker<Result> EvaluateMinimum {};

  /// @brief The same as `Evaluation`, but 0 for keywords.
  template <css::computed::LengthPercentageValue T, typename Result>
  struct MinimumEvaluation<T, Result>
  {
    template <typename F, typename TZoom>
    requires InvocableReturns<Result, const F &>
    KRYS_NODISCARD Result operator()(const T &value, const F &reference, TZoom zoom) noexcept
    requires(requires(const typename T::Fixed &fixed) { fixed.ResolveZoom(zoom); })
    {
      return detail_length_percentage::Evaluate<LayoutUnit>(value, reference, zoom,
                                                            [] { return LayoutUnit(0); });
    }

    template <typename TZoom>
    KRYS_NODISCARD Result operator()(const T &value, Result reference, TZoom zoom) noexcept
    requires(requires(const typename T::Fixed &fixed) { fixed.ResolveZoom(zoom); })
    {
      return detail_length_percentage::Evaluate<LayoutUnit>(
        value, [&] { return LayoutUnit(reference); }, zoom, [] { return LayoutUnit(0); });
    }
  };
}
