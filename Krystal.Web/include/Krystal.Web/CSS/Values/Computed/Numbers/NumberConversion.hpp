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
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Values/Computed/Calc/Value.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthResolution.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/CSS/Values/Specified/Calc/Value.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumericVariant.hpp"
#include "Krystal.Web/CSS/Values/Traits/ComputedStyleDependencies.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToLengthConversionData.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitConversion.hpp"
#include <cmath>

namespace krys::web::css
{
#pragma region Length canonicalization

  KRYS_NODISCARD double CanonicalizeLength(double, LengthUnit, NoConversionDataRequiredTag) noexcept;

  KRYS_NODISCARD double CanonicalizeLength(double, LengthUnit, const ToLengthConversionData &) noexcept;

  KRYS_NODISCARD float ClampLengthToAllowedLimits(double) noexcept;

  KRYS_NODISCARD float CanonicalizeAndClampLength(double, LengthUnit, NoConversionDataRequiredTag) noexcept;

  KRYS_NODISCARD float CanonicalizeAndClampLength(double, LengthUnit,
                                                  const ToLengthConversionData &) noexcept;

#pragma endregion
}

namespace krys::web::css
{
  namespace detail
  {
    /// @brief @p value in pixels, within what a length can be. Symbols are only for calculations.
    template <auto R, typename... Rest>
    KRYS_NODISCARD float ComputeLength(const LengthLiteral<R> &value, NoConversionDataRequiredTag tag,
                                       const Rest &...) noexcept
    {
      krys_debug_assert(!ConversionToCanonicalUnitRequiresConversionData(value.Unit));
      return css::CanonicalizeAndClampLength(value.Value, value.Unit, tag);
    }

    template <auto R, typename... Rest>
    KRYS_NODISCARD float ComputeLength(const LengthLiteral<R> &value,
                                       const ToLengthConversionData &conversionData, const Rest &...) noexcept
    {
#if KRYS_DEBUG
      ComputedStyleDependencies dependencies;
      CollectDependencies(dependencies, value);
      // Only the element's own style is needed: without a root style (as for the root itself), a view or a
      // container, the units that use them resolve to fallbacks.
      krys_debug_assert(dependencies.Properties.empty() || conversionData.Style());
#endif
      return css::CanonicalizeAndClampLength(value.Value, value.Unit, conversionData);
    }

    /// @brief The computed `<angle-percentage>` or `<length-percentage>` of a calculation: its dimension or
    /// its percentage if it's only one of them, or else a computed calculation.
    template <computed::DimensionPercentageNumeric T, typename TCalc, typename... TContext>
    KRYS_NODISCARD T ConvertDimensionPercentageCalc(const TCalc &value, const TContext &...context) noexcept
    {
      using Dimension = typename T::Dimension;
      using Percentage = typename T::Percentage;

      // NOTE: Simplification is needed here for the case of the user using the Typed CSSOM
      // to explicitly specify a CSSMath* value for a specified value.
      Ref<specified::calc::Value> calc = value.Calc().CopySimplified(context...);

      // FIXME: This assertion and the checks for the dimension's and percentages' kinds should go away
      // once the typed CSSOM learns to set the correct kind when creating internal representations of
      // CSSMath* types.
      const auto kind = calc->GetKind();
      krys_debug_assert(kind == T::CSS::Kind || kind == T::Dimension::CSS::Kind
                        || kind == NumericKind::Percentage);

      const bool isPercentage = krys::HoldsAlternative<specified::calc::Percentage>(calc->GetTree().Root);
      if (kind == T::Dimension::CSS::Kind
          || (kind != NumericKind::Percentage && !calc->GetTree().Type.PercentHint))
      {
        return traits::ToComputed<Dimension> {}(
          typename Dimension::Literal {Dimension::Unit, calc->DoubleValue(context...)}, context...);
      }
      if (isPercentage)
      {
        return traits::ToComputed<Percentage> {}(typename Percentage::Literal {calc->DoubleValue(context...)},
                                                 context...);
      }
      return typename T::Calc {calc->CreateCalculationValue(context...)};
    }
  }
}

namespace krys::web::css::traits
{
#pragma region Specified to computed

  template <computed::Numeric T>
  struct ToComputed<T>
  {
    using Specified = typename T::CSS;
    using Literal = typename Specified::Literal;
    using Calc = typename Specified::Calc;

    /// @brief Whether the property takes any number, and clamps what it computes to.
    constexpr static bool IsClampedNumber =
      Specified::Kind == NumericKind::Number && T::Range.ClampOptions == NumericRangeClampOptions::ClampBoth;

    template <typename... TContext>
    KRYS_NODISCARD T operator()(const Literal &value, const TContext &...context) noexcept
    {
      using V = typename T::ResolvedValueType;

      if constexpr (computed::DimensionPercentageNumeric<T>)
      {
        using Dimension = typename T::Dimension;
        using Percentage = typename T::Percentage;
        return SwitchOnUnitType(
          value.Unit, [&](PercentageUnit) -> T { return Percentage {static_cast<V>(value.Value)}; },
          [&](typename Dimension::UnitType unit) -> T
          { return ToComputed<Dimension> {}(typename Dimension::Literal {unit, value.Value}, context...); });
      }
      else if constexpr (Specified::Kind == NumericKind::Length)
      {
        return {static_cast<V>(detail::ComputeLength(value, context...))};
      }
      else if constexpr (Specified::Kind == NumericKind::Integer)
      {
        // A value that isn't whole rounds to the nearest integer, and halves round up. One that V can't hold
        // becomes the nearest it can.
        // @see https://drafts.csswg.org/css-values-4/#numeric-ranges
        return {ClampToRange<T::Range, V>(std::floor(value.Value + 0.5))};
      }
      else if constexpr (requires { Canonicalize(value); })
      {
        return {static_cast<V>(Canonicalize(value))};
      }
      else
      {
        return {static_cast<V>(value.Value)};
      }
    }

    template <typename... TContext>
    KRYS_NODISCARD T operator()(const Calc &value, const TContext &...context) noexcept
    {
      if constexpr (computed::DimensionPercentageNumeric<T>)
      {
        return detail::ConvertDimensionPercentageCalc<T>(value, context...);
      }
      else
      {
        return (*this)(Literal {T::Unit, value.Evaluate(Calc::Kind, context...)}, context...);
      }
    }

    template <typename... TContext>
    KRYS_NODISCARD T operator()(const Specified &value, const TContext &...context) noexcept
    {
      return krys::SwitchOn(value,
                            [&](const auto &alternative) -> T { return (*this)(alternative, context...); });
    }

    KRYS_NODISCARD T operator()(const Specified &value, const ComputationContext &context) noexcept
    {
      return (*this)(value, context.ToLengthConversionData());
    }

    KRYS_NODISCARD T operator()(const specified::Number<> &value, const ComputationContext &context) noexcept
    requires IsClampedNumber
    {
      return {ClampToRange<T::Range, typename T::ResolvedValueType>(
        ToComputed<computed::Number<>> {}(value, context).Value)};
    }
  };

  template <auto nR, auto pR, typename V>
  struct ToComputed<computed::NumberOrPercentageResolvedToNumber<nR, pR, V>>
  {
    using T = computed::NumberOrPercentageResolvedToNumber<nR, pR, V>;

    template <typename... TContext>
    KRYS_NODISCARD T operator()(const specified::NumberOrPercentage<nR, pR> &value,
                                const TContext &...context) noexcept
    {
      return krys::SwitchOn(
        value, [&](const typename T::Number::CSS &number) -> T
        { return css::ToComputed<typename T::Number>(number, context...); },
        [&](const typename T::Percentage::CSS &percentage) -> T
        { return css::ToComputed<typename T::Percentage>(percentage, context...); });
    }
  };

#pragma endregion

#pragma region Computed to specified

  template <specified::Calc T>
  struct ToSpecified<T>
  {
    template <computed::Calc TValue>
    requires SameType<typename TValue::CSS::Calc, T>
    KRYS_NODISCARD T operator()(const TValue &value) noexcept
    {
      return T {specified::calc::Value::Create(value.Calculation())};
    }
  };

  template <specified::Numeric T>
  struct ToSpecified<T>
  {
    template <computed::Numeric TValue>
    requires SameType<typename TValue::CSS, T>
    KRYS_NODISCARD T operator()(const TValue &value) noexcept
    {
      if constexpr (computed::DimensionPercentageNumeric<TValue>)
      {
        return krys::SwitchOn(
          value,
          [&](const typename TValue::Calc &calc) -> T { return css::ToSpecified<typename T::Calc>(calc); },
          [&](const auto &numeric) -> T { return ToLiteral(numeric); });
      }
      else
      {
        return ToLiteral(value);
      }
    }

  private:
    template <typename TValue>
    KRYS_NODISCARD static typename T::Literal ToLiteral(const TValue &value) noexcept
    {
      if constexpr (TValue::CSS::Kind == NumericKind::Length)
      {
        return {value.Unit, value.UnresolvedValue()};
      }
      else
      {
        return {value.Unit, value.Value};
      }
    }
  };

#pragma endregion
}
