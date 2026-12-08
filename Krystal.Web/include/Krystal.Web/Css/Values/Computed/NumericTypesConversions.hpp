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
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/Computed/Calc/Value.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthResolution.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypes.hpp"
#include "Krystal.Web/Css/Values/Internals/ComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/Internals/ToLengthConversionData.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/Value.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericTypesCanonicalization.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/Specified/Symbol.hpp"

namespace krys::web::style
{
  // Out of line to avoid inclusion of the `RenderStyle` getters.
  KRYS_NODISCARD float AdjustForZoom(float, const RenderStyle &) noexcept;

  KRYS_NODISCARD bool EvaluationTimeZoomEnabled(const RenderStyle &) noexcept;

  KRYS_NODISCARD bool EvaluationTimeZoomEnabled(const BuilderState &) noexcept;

#pragma region Conversion Data specialization

  template <typename T>
  struct ConversionDataSpecializer
  {
    KRYS_NODISCARD css::ToLengthConversionData operator()(const BuilderState &state) const noexcept
    {
      return state.CssToLengthConversionData();
    }
  };

  template <auto R, typename V>
  struct ConversionDataSpecializer<css::LengthRaw<R, V>>
  {
    KRYS_NODISCARD css::ToLengthConversionData operator()(const BuilderState &state) const noexcept
    {
      if constexpr (R.ZoomOptions == css::RangeZoomOptions::Default)
      {
        return state.UseSVGZoomRulesForLength() ? state.CssToLengthConversionData().CopyWithAdjustedZoom(1.0f)
                                                : state.CssToLengthConversionData();
      }
      else if constexpr (R.ZoomOptions == css::RangeZoomOptions::Unzoomed)
      {
        if (EvaluationTimeZoomEnabled(state))
        {
          return state.CssToLengthConversionData().CopyWithAdjustedZoom(1.0f, R.ZoomOptions);
        }

        return state.UseSVGZoomRulesForLength() ? state.CssToLengthConversionData().CopyWithAdjustedZoom(1.0f)
                                                : state.CssToLengthConversionData();
      }
    }
  };

  template <typename T>
  KRYS_NODISCARD css::ToLengthConversionData ConversionData(const BuilderState &state) noexcept
  {
    return ConversionDataSpecializer<T> {}(state);
  }

#pragma endregion

#pragma region Raw canonicalization

  // MARK: Length

  KRYS_NODISCARD double CanonicalizeLength(double, css::LengthUnit,
                                           css::NoConversionDataRequiredTag) noexcept;

  KRYS_NODISCARD double CanonicalizeLength(double, css::LengthUnit,
                                           const css::ToLengthConversionData &) noexcept;

  KRYS_NODISCARD float ClampLengthToAllowedLimits(double) noexcept;

  KRYS_NODISCARD float CanonicalizeAndClampLength(double, css::LengthUnit,
                                                  css::NoConversionDataRequiredTag) noexcept;

  KRYS_NODISCARD float CanonicalizeAndClampLength(double, css::LengthUnit,
                                                  const css::ToLengthConversionData &) noexcept;

  template <auto R, typename V, typename... Rest>
  KRYS_NODISCARD constexpr css::computed::Integer<R, V>
    Canonicalize(const css::IntegerRaw<R, V> &raw, css::NoConversionDataRequiredTag, Rest &&...) noexcept
  {
    return {style::RoundForImpreciseConversion<V>(raw.Value)};
  }

  template <auto R, typename V, typename... Rest>
  KRYS_NODISCARD constexpr css::computed::Integer<R, V> Canonicalize(const css::IntegerRaw<R, V> &raw,
                                                                     const css::ToLengthConversionData &,
                                                                     Rest &&...rest) noexcept
  {
    return Canonicalize(raw, css::NoConversionDataRequiredTag {}, std::forward<Rest>(rest)...);
  }

  template <auto R, typename V, typename... Rest>
  KRYS_NODISCARD constexpr css::computed::Number<R, V>
    Canonicalize(const css::NumberRaw<R, V> &raw, css::NoConversionDataRequiredTag, Rest &&...) noexcept
  {
    return {static_cast<V>(raw.Value)};
  }

  template <auto R, typename V, typename... Rest>
  KRYS_NODISCARD constexpr css::computed::Number<R, V> Canonicalize(const css::NumberRaw<R, V> &raw,
                                                                    const css::ToLengthConversionData &,
                                                                    Rest &&...rest) noexcept
  {
    return Canonicalize(raw, css::NoConversionDataRequiredTag {}, std::forward<Rest>(rest)...);
  }

  template <auto R, typename V, typename... Rest>
  KRYS_NODISCARD constexpr css::computed::Percentage<R, V>
    Canonicalize(const css::PercentageRaw<R, V> &raw, css::NoConversionDataRequiredTag, Rest &&...) noexcept
  {
    return {static_cast<V>(raw.Value)};
  }

  template <auto R, typename V, typename... Rest>
  KRYS_NODISCARD constexpr css::computed::Percentage<R, V> Canonicalize(const css::PercentageRaw<R, V> &raw,
                                                                        const css::ToLengthConversionData &,
                                                                        Rest &&...rest) noexcept
  {
    return Canonicalize(raw, css::NoConversionDataRequiredTag {}, std::forward<Rest>(rest)...);
  }

  template <auto R, typename V, typename... Rest>
  KRYS_NODISCARD css::computed::Angle<R, V>
    Canonicalize(const css::AngleRaw<R, V> &raw, css::NoConversionDataRequiredTag, Rest &&...) noexcept
  {
    return {static_cast<V>(css::Canonicalize(raw))};
  }

  template <auto R, typename V, typename... Rest>
  KRYS_NODISCARD css::computed::Angle<R, V>
    Canonicalize(const css::AngleRaw<R, V> &raw, const css::ToLengthConversionData &, Rest &&...rest) noexcept
  {
    return Canonicalize(raw, css::NoConversionDataRequiredTag {}, std::forward<Rest>(rest)...);
  }

  template <auto R, typename V, typename... Rest>
  KRYS_NODISCARD css::computed::Length<R, V>
    Canonicalize(const css::LengthRaw<R, V> &raw, css::NoConversionDataRequiredTag token, Rest &&...) noexcept
  {
    krys_debug_assert(!css::ConversionToCanonicalUnitRequiresConversionData(raw.Unit));

    return {CanonicalizeAndClampLength(raw.Value, raw.Unit, token)};
  }

  template <auto R, typename V, typename... Rest>
  KRYS_NODISCARD css::computed::Length<R, V> Canonicalize(const css::LengthRaw<R, V> &raw,
                                                          const css::ToLengthConversionData &conversionData,
                                                          Rest &&...) noexcept
  {
#if KRYS_DEBUG
    css::ComputedStyleDependencies dependencies;
    css::CollectComputedStyleDependencies(dependencies, raw);
    // Only the element's own style is needed: without a root style (as for the root itself), a view or a
    // container, the units that use them resolve to fallbacks.
    krys_debug_assert(dependencies.Properties.empty() || conversionData.Style());
#endif

    return {CanonicalizeAndClampLength(raw.Value, raw.Unit, conversionData)};
  }

  template <auto R, typename V, typename... Rest>
  KRYS_NODISCARD css::computed::Time<R, V> Canonicalize(const css::TimeRaw<R, V> &raw,
                                                        css::NoConversionDataRequiredTag, Rest &&...) noexcept
  {
    return {static_cast<V>(css::Canonicalize(raw))};
  }

  template <auto R, typename V, typename... Rest>
  KRYS_NODISCARD css::computed::Time<R, V>
    Canonicalize(const css::TimeRaw<R, V> &raw, const css::ToLengthConversionData &, Rest &&...rest) noexcept
  {
    return Canonicalize(raw, css::NoConversionDataRequiredTag {}, std::forward<Rest>(rest)...);
  }

  template <auto R, typename V, typename... Rest>
  KRYS_NODISCARD css::computed::Frequency<R, V>
    Canonicalize(const css::FrequencyRaw<R, V> &raw, css::NoConversionDataRequiredTag, Rest &&...) noexcept
  {
    return {static_cast<V>(css::Canonicalize(raw))};
  }

  template <auto R, typename V, typename... Rest>
  KRYS_NODISCARD css::computed::Frequency<R, V> Canonicalize(const css::FrequencyRaw<R, V> &raw,
                                                             const css::ToLengthConversionData &,
                                                             Rest &&...rest) noexcept
  {
    return Canonicalize(raw, css::NoConversionDataRequiredTag {}, std::forward<Rest>(rest)...);
  }

  template <auto R, typename V, typename... Rest>
  KRYS_NODISCARD css::computed::Resolution<R, V>
    Canonicalize(const css::ResolutionRaw<R, V> &raw, css::NoConversionDataRequiredTag, Rest &&...) noexcept
  {
    return {static_cast<V>(css::Canonicalize(raw))};
  }

  template <auto R, typename V, typename... Rest>
  KRYS_NODISCARD css::computed::Resolution<R, V> Canonicalize(const css::ResolutionRaw<R, V> &raw,
                                                              const css::ToLengthConversionData &,
                                                              Rest &&...rest) noexcept
  {
    return Canonicalize(raw, css::NoConversionDataRequiredTag {}, std::forward<Rest>(rest)...);
  }

  template <auto R, typename V, typename... Rest>
  KRYS_NODISCARD constexpr css::computed::Flex<R, V>
    Canonicalize(const css::FlexRaw<R, V> &raw, css::NoConversionDataRequiredTag, Rest &&...) noexcept
  {
    return {static_cast<V>(raw.Value)};
  }

  template <auto R, typename V, typename... Rest>
  KRYS_NODISCARD constexpr css::computed::Flex<R, V>
    Canonicalize(const css::FlexRaw<R, V> &raw, const css::ToLengthConversionData &, Rest &&...rest) noexcept
  {
    return Canonicalize(raw, css::NoConversionDataRequiredTag {}, std::forward<Rest>(rest)...);
  }

  template <auto R, typename V, typename... Rest>
  KRYS_NODISCARD css::computed::AnglePercentage<R, V> Canonicalize(const css::AnglePercentageRaw<R, V> &raw,
                                                                   css::NoConversionDataRequiredTag token,
                                                                   Rest &&...rest) noexcept
  {
    return css::SwitchOnUnitType(
      raw.Unit, [&](css::PercentageUnit) -> css::computed::AnglePercentage<R, V>
      { return {Canonicalize(css::PercentageRaw<R, V> {raw.Value}, token, std::forward<Rest>(rest)...)}; },
      [&](css::AngleUnit angleUnit) -> css::computed::AnglePercentage<R, V>
      {
        return {Canonicalize(css::AngleRaw<R, V> {angleUnit, raw.Value}, token, std::forward<Rest>(rest)...)};
      });
  }

  template <auto R, typename V, typename... Rest>
  KRYS_NODISCARD css::computed::AnglePercentage<R, V> Canonicalize(const css::AnglePercentageRaw<R, V> &raw,
                                                                   const css::ToLengthConversionData &,
                                                                   Rest &&...rest) noexcept
  {
    return Canonicalize(raw, css::NoConversionDataRequiredTag {}, std::forward<Rest>(rest)...);
  }

  template <auto R, typename V, typename... Rest>
  KRYS_NODISCARD css::computed::LengthPercentage<R, V> Canonicalize(const css::LengthPercentageRaw<R, V> &raw,
                                                                    css::NoConversionDataRequiredTag token,
                                                                    Rest &&...rest) noexcept
  {
    return css::SwitchOnUnitType(
      raw.Unit, [&](css::PercentageUnit) -> css::computed::LengthPercentage<R, V>
      { return Canonicalize(css::PercentageRaw<R, V> {raw.Value}, token, std::forward<Rest>(rest)...); },
      [&](css::LengthUnit lengthUnit) -> css::computed::LengthPercentage<R, V>
      {
        return Canonicalize(css::LengthRaw<R, V> {lengthUnit, raw.Value}, token, std::forward<Rest>(rest)...);
      });
  }

  template <auto R, typename V, typename... Rest>
  KRYS_NODISCARD css::computed::LengthPercentage<R, V>
    Canonicalize(const css::LengthPercentageRaw<R, V> &raw, const css::ToLengthConversionData &conversionData,
                 Rest &&...rest) noexcept
  {
    return css::SwitchOnUnitType(
      raw.Unit,
      [&](css::PercentageUnit) -> css::computed::LengthPercentage<R, V>
      {
        return Canonicalize(css::PercentageRaw<R, V> {raw.Value}, conversionData,
                            std::forward<Rest>(rest)...);
      },
      [&](css::LengthUnit lengthUnit) -> css::computed::LengthPercentage<R, V>
      {
        return Canonicalize(css::LengthRaw<R, V> {lengthUnit, raw.Value}, conversionData,
                            std::forward<Rest>(rest)...);
      });
  }

#pragma endregion

  /// @brief @p value without the zoom of the @p style it's from.
  template <auto R, typename V>
  KRYS_NODISCARD float UnzoomedLength(const css::computed::Length<R, V> &value,
                                      const RenderStyle &style) noexcept
  {
    if constexpr (R.ZoomOptions == css::RangeZoomOptions::Unzoomed)
    {
      if (EvaluationTimeZoomEnabled(style))
      {
        return value.UnresolvedValue();
      }
    }
    return AdjustForZoom(value.UnresolvedValue(), style);
  }
}

namespace krys::web::css
{
#pragma region Specified to computed

  namespace detail
  {
    /// @brief The computed `<angle-percentage>` or `<length-percentage>` of a calculation: its dimension or
    /// its percentage if it's only one of them, or else a computed calculation.
    template <computed::DimensionPercentageNumeric T, typename TCalc, typename... TContext>
    KRYS_NODISCARD T ConvertDimensionPercentageCalc(const TCalc &value, const TContext &...context) noexcept
    {
      using DimensionRaw = typename T::Dimension::CSS::Raw;
      using PercentageRaw = typename T::Percentage::CSS::Raw;

      // NOTE: Simplification is needed here for the case of the user using the Typed CSSOM
      // to explicitly specify a CSSMath* value for a specified value.
      Ref<specified::calc::Value> calc = value.Calc().CopySimplified(context...);

      // FIXME: This assertion and the checks for the dimension's and percentages' categories should go away
      // once the typed CSSOM learns to set the correct category when creating internal representations of
      // CSSMath* types.
      const auto category = calc->GetCategory();
      krys_debug_assert(category == T::CSS::Category || category == T::Dimension::CSS::Category
                        || category == Category::Percentage);

      const bool isPercentage = krys::HoldsAlternative<specified::calc::Percentage>(calc->GetTree().Root);
      if (category == T::Dimension::CSS::Category
          || (category != Category::Percentage && !calc->GetTree().Type.PercentHint))
      {
        return style::Canonicalize(DimensionRaw {T::Dimension::Unit, calc->DoubleValue(context...)},
                                   context...);
      }
      if (isPercentage)
      {
        return style::Canonicalize(PercentageRaw {calc->DoubleValue(context...)}, context...);
      }
      return typename T::Calc {calc->CreateCalculationValue(context...)};
    }
  }

  template <computed::Numeric T>
  struct ToComputed<T>
  {
    using Specified = typename T::CSS;
    using Raw = typename Specified::Raw;
    using Calc = typename Specified::Calc;

    /// @brief Whether the property takes any number, and clamps what it computes to.
    constexpr static bool IsClampedNumber =
      Specified::Category == Category::Number && T::Range.ClampOptions == RangeClampOptions::ClampBoth;

    template <typename... TContext>
    KRYS_NODISCARD T operator()(const Raw &value, const TContext &...context) noexcept
    {
      return {style::Canonicalize(value, context...)};
    }

    template <typename... TContext>
    KRYS_NODISCARD T operator()(const Calc &value, const TContext &...context) noexcept
    {
      if constexpr (computed::DimensionPercentageNumeric<T>)
      {
        return css::detail::ConvertDimensionPercentageCalc<T>(value, context...);
      }
      else
      {
        return (*this)(Raw {T::Unit, value.Evaluate(Calc::Category, context...)}, context...);
      }
    }

    template <typename... TContext>
    KRYS_NODISCARD T operator()(const Specified &value, const TContext &...context) noexcept
    {
      return krys::SwitchOn(value,
                            [&](const auto &alternative) -> T { return (*this)(alternative, context...); });
    }

    KRYS_NODISCARD T operator()(const Specified &value, const style::BuilderState &state) noexcept
    {
      return (*this)(value, style::ConversionData<Raw>(state));
    }

    KRYS_NODISCARD T operator()(const specified::Number<> &value, const style::BuilderState &state) noexcept
    requires IsClampedNumber
    {
      return {ClampToRange<T::Range, typename T::ResolvedValueType>(
        ToComputed<computed::Number<>> {}(value, state).Value)};
    }
  };

  template <auto nR, auto pR, typename V>
  struct ToComputed<computed::NumberOrPercentage<nR, pR, V>>
  {
    using T = computed::NumberOrPercentage<nR, pR, V>;

    template <typename... TContext>
    KRYS_NODISCARD T operator()(const specified::NumberOrPercentage<nR, pR, V> &value,
                                const TContext &...context) noexcept
    {
      return krys::SwitchOn(value,
                            [&](const auto &numeric) -> T { return ConvertToComputed(numeric, context...); });
    }
  };

  template <auto nR, auto pR, typename V>
  struct ToComputed<computed::NumberOrPercentageResolvedToNumber<nR, pR, V>>
  {
    using T = computed::NumberOrPercentageResolvedToNumber<nR, pR, V>;

    template <typename... TContext>
    KRYS_NODISCARD T operator()(const specified::NumberOrPercentageResolvedToNumber<nR, pR, V> &value,
                                const TContext &...context) noexcept
    {
      return krys::SwitchOn(value, [&](const auto &numeric) -> T
                            { return {ConvertToComputed(numeric, context...)}; });
    }
  };

#pragma endregion

#pragma region Computed to specified

  template <specified::Calc T>
  struct ToSpecified<T>
  {
    template <computed::Calc TValue>
    requires SameType<typename TValue::CSS::Calc, T>
    KRYS_NODISCARD T operator()(const TValue &value, const RenderStyle &style) noexcept
    {
      return T {specified::calc::Value::Create(value.Calculation(), style)};
    }
  };

  template <specified::Numeric T>
  struct ToSpecified<T>
  {
    template <computed::Numeric TValue>
    requires SameType<typename TValue::CSS, T>
    KRYS_NODISCARD T operator()(const TValue &value, const RenderStyle &style) noexcept
    {
      if constexpr (computed::DimensionPercentageNumeric<TValue>)
      {
        return krys::SwitchOn(
          value, [&](const typename TValue::Calc &calc) -> T
          { return ConvertToSpecified<typename T::Calc>(calc, style); },
          [&](const auto &numeric) -> T { return ToRaw(numeric, style); });
      }
      else
      {
        return ToRaw(value, style);
      }
    }

  private:
    template <typename TValue>
    KRYS_NODISCARD static typename T::Raw ToRaw(const TValue &value, const RenderStyle &style) noexcept
    {
      if constexpr (TValue::CSS::Category == Category::Length)
      {
        return {value.Unit, style::UnzoomedLength(value, style)};
      }
      else
      {
        return {value.Unit, value.Value};
      }
    }
  };

#pragma endregion
}
