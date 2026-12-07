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
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/Calc/Value.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthResolution.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/Value.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesCanonicalization.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Symbol.hpp"
#include "Krystal.Web/Css/Values/ComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ToLengthConversionData.hpp"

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

#pragma region Type maps

  // MARK: Raw -> CSS

  template <typename>
  struct RawToCSSMapping;

  template <auto R, typename V>
  struct RawToCSSMapping<css::IntegerRaw<R, V>>
  {
    using type = css::specified::Integer<R, V>;
  };

  template <auto R, typename V>
  struct RawToCSSMapping<css::NumberRaw<R, V>>
  {
    using type = css::specified::Number<R, V>;
  };

  template <auto R, typename V>
  struct RawToCSSMapping<css::PercentageRaw<R, V>>
  {
    using type = css::specified::Percentage<R, V>;
  };

  template <auto R, typename V>
  struct RawToCSSMapping<css::AngleRaw<R, V>>
  {
    using type = css::specified::Angle<R, V>;
  };

  template <auto R, typename V>
  struct RawToCSSMapping<css::LengthRaw<R, V>>
  {
    using type = css::specified::Length<R, V>;
  };

  template <auto R, typename V>
  struct RawToCSSMapping<css::TimeRaw<R, V>>
  {
    using type = css::specified::Time<R, V>;
  };

  template <auto R, typename V>
  struct RawToCSSMapping<css::FrequencyRaw<R, V>>
  {
    using type = css::specified::Frequency<R, V>;
  };

  template <auto R, typename V>
  struct RawToCSSMapping<css::ResolutionRaw<R, V>>
  {
    using type = css::specified::Resolution<R, V>;
  };

  template <auto R, typename V>
  struct RawToCSSMapping<css::FlexRaw<R, V>>
  {
    using type = css::specified::Flex<R, V>;
  };

  template <auto R, typename V>
  struct RawToCSSMapping<css::AnglePercentageRaw<R, V>>
  {
    using type = css::specified::AnglePercentage<R, V>;
  };

  template <auto R, typename V>
  struct RawToCSSMapping<css::LengthPercentageRaw<R, V>>
  {
    using type = css::specified::LengthPercentage<R, V>;
  };

  // MARK: CSS -> Raw

  template <css::specified::Numeric T>
  struct CSSToRawMapping
  {
    using type = typename T::Raw;
  };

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

#pragma region Conversion from Style to CSS

  // Length requires a specialized implementation due to zoom adjustment.
  template <auto R, typename V>
  struct ToCSS<css::computed::Length<R, V>>
  {
    KRYS_NODISCARD css::specified::Length<R, V> operator()(const css::computed::Length<R, V> &value,
                                                           const RenderStyle &style) noexcept
    {
      if constexpr (R.ZoomOptions == css::RangeZoomOptions::Default)
      {
        return css::LengthRaw<R, V> {value.Unit, AdjustForZoom(value.UnresolvedValue(), style)};
      }
      else if constexpr (R.ZoomOptions == css::RangeZoomOptions::Unzoomed)
      {
        if (EvaluationTimeZoomEnabled(style))
        {
          return css::LengthRaw<R, V> {value.Unit, value.UnresolvedValue()};
        }

        return css::LengthRaw<R, V> {value.Unit, AdjustForZoom(value.UnresolvedValue(), style)};
      }
    }
  };

  template <auto R, typename V>
  struct ToCSS<css::computed::UnevaluatedCalc<css::specified::AnglePercentage<R, V>>>
  {
    KRYS_NODISCARD typename css::specified::AnglePercentage<R, V>::Calc
      operator()(const css::computed::UnevaluatedCalc<css::specified::AnglePercentage<R, V>> &value,
                 const RenderStyle &style) noexcept
    {
      return typename css::specified::AnglePercentage<R, V>::Calc {
        css::specified::calc::Value::Create(value.Calculation(), style)};
    }
  };

  template <auto R, typename V>
  struct ToCSS<css::computed::UnevaluatedCalc<css::specified::LengthPercentage<R, V>>>
  {
    KRYS_NODISCARD typename css::specified::LengthPercentage<R, V>::Calc
      operator()(const css::computed::UnevaluatedCalc<css::specified::LengthPercentage<R, V>> &value,
                 const RenderStyle &style) noexcept
    {
      return typename css::specified::LengthPercentage<R, V>::Calc {
        css::specified::calc::Value::Create(value.Calculation(), style)};
    }
  };

  // AnglePercentage / LengthPercentage require specialized implementations due to additional `calc` field.
  template <auto R, typename V>
  struct ToCSS<css::computed::AnglePercentage<R, V>>
  {
    KRYS_NODISCARD css::specified::AnglePercentage<R, V>
      operator()(const css::computed::AnglePercentage<R, V> &value, const RenderStyle &style) noexcept
    {
      return krys::SwitchOn(
        value, [&](const css::computed::Angle<R, V> &angle) -> css::specified::AnglePercentage<R, V>
        { return typename css::specified::AnglePercentage<R, V>::Raw {angle.Unit, angle.Value}; },
        [&](const css::computed::Percentage<R, V> &percentage) -> css::specified::AnglePercentage<R, V>
        { return typename css::specified::AnglePercentage<R, V>::Raw {percentage.Unit, percentage.Value}; },
        [&](const typename css::computed::AnglePercentage<R, V>::Calc &calculation)
          -> css::specified::AnglePercentage<R, V>
        {
          return typename css::specified::AnglePercentage<R, V>::Calc {
            css::specified::calc::Value::Create(calculation.Calculation(), style)};
        });
    }
  };

  template <auto R, typename V>
  struct ToCSS<css::computed::LengthPercentage<R, V>>
  {
    KRYS_NODISCARD css::specified::LengthPercentage<R, V>
      operator()(const css::computed::LengthPercentage<R, V> &value, const RenderStyle &style) noexcept
    {
      return krys::SwitchOn(
        value,
        [&](const typename css::computed::LengthPercentage<R, V>::Dimension &length)
          -> css::specified::LengthPercentage<R, V>
        {
          if constexpr (R.ZoomOptions == css::RangeZoomOptions::Default)
          {
            return typename css::specified::LengthPercentage<R, V>::Raw {
              length.Unit, AdjustForZoom(length.UnresolvedValue(), style)};
          }
          else if constexpr (R.ZoomOptions == css::RangeZoomOptions::Unzoomed)
          {
            return
              typename css::specified::LengthPercentage<R, V>::Raw {length.Unit, length.UnresolvedValue()};
          }
        },
        [&](const typename css::computed::LengthPercentage<R, V>::Percentage &percentage)
          -> css::specified::LengthPercentage<R, V>
        { return typename css::specified::LengthPercentage<R, V>::Raw {percentage.Unit, percentage.Value}; },
        [&](const typename css::computed::LengthPercentage<R, V>::Calc &calculation)
          -> css::specified::LengthPercentage<R, V>
        {
          return typename css::specified::LengthPercentage<R, V>::Calc {
            css::specified::calc::Value::Create(calculation.Calculation(), style)};
        });
    }
  };

  // Partial specialization for remaining numeric types.
  template <css::computed::Numeric StyleType>
  struct ToCSS<StyleType>
  {
    KRYS_NODISCARD typename StyleType::CSS operator()(const StyleType &value, const RenderStyle &) noexcept
    {
      return {value.Unit, value.Value};
    }
  };

  // NumberOrPercentageResolvedToNumber requires specialization due to asymmetric representations.
  template <auto nR, auto pR, typename V>
  struct ToCSS<css::computed::NumberOrPercentageResolvedToNumber<nR, pR, V>>
  {
    KRYS_NODISCARD css::specified::NumberOrPercentageResolvedToNumber<nR, pR, V>
      operator()(const css::computed::NumberOrPercentageResolvedToNumber<nR, pR, V> &value,
                 const RenderStyle &style) noexcept
    {
      return {ConvertToCSS(value.Value, style)};
    }
  };

#pragma endregion

#pragma region Conversion from CSS to Style

  namespace detail_conversions
  {
    // AnglePercentage and LengthPercentage share their calc canonicalization; `TDimensionRaw` is the
    // dimension half (`css::AngleRaw` or `css::LengthRaw`).
    template <typename To, typename TDimensionRaw, typename TPercentageRaw, typename From, typename... Rest>
    KRYS_NODISCARD
    To DimensionPercentageCalcToStyle(css::Category dimensionCategory,
                                      KRYS_MAYBE_UNUSED css::Category dimensionPercentageCategory,
                                      const From &value, Rest &&...rest) noexcept
    {
      // NOTE: Simplification is needed here for the case of the user using the Typed CSSOM
      // to explicitly specify a CSSMath* value for a specified value.

      Ref<css::specified::calc::Value> simplifiedCalc = value.Calc().CopySimplified(rest...);

      // FIXME: This ASSERT and the following extra cases for the dimension and Category::Percentage
      // should go away once the typed CSSOM learns to set the correct category when creating internal
      // representations of CSSMath* types.

      krys_debug_assert(simplifiedCalc->GetCategory() == dimensionPercentageCategory
                        || simplifiedCalc->GetCategory() == dimensionCategory
                        || simplifiedCalc->GetCategory() == css::Category::Percentage);

      if (simplifiedCalc->GetCategory() == dimensionCategory)
      {
        const double resolved = simplifiedCalc->DoubleValue(rest...);
        return Canonicalize(TDimensionRaw {To::Dimension::Unit, resolved}, std::forward<Rest>(rest)...);
      }

      if (simplifiedCalc->GetCategory() == css::Category::Percentage)
      {
        if (krys::HoldsAlternative<css::specified::calc::Percentage>(simplifiedCalc->GetTree().Root))
        {
          const double resolved = simplifiedCalc->DoubleValue(rest...);
          return Canonicalize(TPercentageRaw {resolved}, std::forward<Rest>(rest)...);
        }

        return typename To::Calc {simplifiedCalc->CreateCalculationValue(rest...)};
      }

      if (!simplifiedCalc->GetTree().Type.PercentHint)
      {
        const double resolved = simplifiedCalc->DoubleValue(rest...);
        return Canonicalize(TDimensionRaw {To::Dimension::Unit, resolved}, std::forward<Rest>(rest)...);
      }

      if (krys::HoldsAlternative<css::specified::calc::Percentage>(simplifiedCalc->GetTree().Root))
      {
        const double resolved = simplifiedCalc->DoubleValue(rest...);
        return Canonicalize(TPercentageRaw {resolved}, std::forward<Rest>(rest)...);
      }

      return typename To::Calc {simplifiedCalc->CreateCalculationValue(rest...)};
    }
  }

  template <auto R, typename V>
  struct ToStyle<css::specified::UnevaluatedCalc<css::AnglePercentageRaw<R, V>>>
  {
    using From = css::specified::UnevaluatedCalc<css::AnglePercentageRaw<R, V>>;
    using To = css::computed::AnglePercentage<R, V>;

    template <typename... Rest>
    KRYS_NODISCARD To operator()(const From &value, Rest &&...rest) noexcept
    {
      return detail_conversions::DimensionPercentageCalcToStyle<To, css::AngleRaw<R, V>,
                                                                css::PercentageRaw<R, V>>(
        css::Category::Angle, css::Category::AnglePercentage, value, std::forward<Rest>(rest)...);
    }
  };

  template <auto R, typename V>
  struct ToStyle<css::specified::UnevaluatedCalc<css::LengthPercentageRaw<R, V>>>
  {
    using From = css::specified::UnevaluatedCalc<css::LengthPercentageRaw<R, V>>;
    using To = css::computed::LengthPercentage<R, V>;

    template <typename... Rest>
    KRYS_NODISCARD To operator()(const From &value, Rest &&...rest) noexcept
    {
      return detail_conversions::DimensionPercentageCalcToStyle<To, css::LengthRaw<R, V>,
                                                                css::PercentageRaw<R, V>>(
        css::Category::Length, css::Category::LengthPercentage, value, std::forward<Rest>(rest)...);
    }
  };

  // Partial specialization for remaining numeric types.

  template <css::NumericRaw RawType>
  struct ToStyle<RawType>
  {
    using From = RawType;
    using To = typename ToStyleMapping<typename RawToCSSMapping<RawType>::type>::type;

    template <typename... Rest>
    KRYS_NODISCARD To operator()(const From &value, Rest &&...rest) noexcept
    {
      return {Canonicalize(value, std::forward<Rest>(rest)...)};
    }
  };

  template <css::NumericRaw RawType>
  struct ToStyle<css::specified::UnevaluatedCalc<RawType>>
  {
    using From = css::specified::UnevaluatedCalc<RawType>;
    using To = typename ToStyleMapping<typename RawToCSSMapping<RawType>::type>::type;

    template <typename... Rest>
    // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward): context, passed to two calls.
    KRYS_NODISCARD To operator()(const From &value, Rest &&...rest) noexcept
    {
      return {Canonicalize(RawType {To::Unit, value.Evaluate(From::Category, rest...)}, rest...)};
    }
  };

  template <css::specified::Numeric NumericType>
  struct ToStyle<NumericType>
  {
    using From = NumericType;
    using To = typename ToStyleMapping<From>::type;

    template <typename... Rest>
    KRYS_NODISCARD To operator()(const From &value, Rest &&...rest) noexcept
    {
      return krys::SwitchOn(value, [&](const auto &alternative) -> To
                            { return ConvertToStyle(alternative, std::forward<Rest>(rest)...); });
    }

    // Implement `BuilderState` overload to explicitly forward to the `ToLengthConversionData` overload.
    template <typename... Rest>
    KRYS_NODISCARD To operator()(const From &value, const BuilderState &state, Rest &&...rest) noexcept
    {
      return ConvertToStyle(value, ConversionData<typename From::Raw>(state), std::forward<Rest>(rest)...);
    }
  };

  // NumberOrPercentageResolvedToNumber, as the name implies, resolves its percentage to a number.
  template <auto nR, auto pR, typename V>
  struct ToStyle<css::specified::NumberOrPercentageResolvedToNumber<nR, pR, V>>
  {
    using From = css::specified::NumberOrPercentageResolvedToNumber<nR, pR, V>;
    using To = css::computed::NumberOrPercentageResolvedToNumber<nR, pR, V>;

    template <typename... Rest>
    KRYS_NODISCARD To operator()(const From &value, Rest &&...rest) noexcept
    {
      return krys::SwitchOn(value, [&](const auto &numberOrPercentage) -> To
                            { return {ConvertToStyle(numberOrPercentage, std::forward<Rest>(rest)...)}; });
    }
  };

#pragma endregion
}
