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

#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/SymbolTable.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/Value.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveLength.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumbers.hpp"
#include "Krystal.Web/Css/Modules/Values/Units.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web::style
{
  using namespace css::literals;

  template <css::Range R, typename V>
  struct CSSValueConversion<css::computed::Integer<R, V>>
  {
    KRYS_NODISCARD css::computed::Integer<R, V> operator()(BuilderState &builderState,
                                                           const css::PrimitiveValue &value) noexcept
    {
      return {css::ClampToRange<R, V>(value.ResolveAsNumber<V>(builderState.CssToLengthConversionData()))};
    }

    KRYS_NODISCARD css::computed::Integer<R, V> operator()(BuilderState &builderState,
                                                           const css::Value &value) noexcept
    {
      if constexpr (css::IsLonePropertyValue<css::specified::Integer<R, V>>)
      {
        if (const auto *typed = DynamicDowncast<css::TypedValue<css::specified::Integer<R, V>>>(value))
        {
          return ConvertToStyle(typed->Get(), builderState);
        }
      }

      auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(builderState, value);
      if (!primitiveValue)
      {
        return 0_css_integer;
      }
      return (*this)(builderState, *primitiveValue);
    }
  };

  template <css::Range R, typename V>
  struct CSSValueConversion<css::computed::Number<R, V>>
  {
    KRYS_NODISCARD css::computed::Number<R, V> operator()(BuilderState &builderState,
                                                          const css::PrimitiveValue &value) noexcept
    {
      return {css::ClampToRange<R, V>(value.ResolveAsNumber<V>(builderState.CssToLengthConversionData()))};
    }

    KRYS_NODISCARD css::computed::Number<R, V> operator()(BuilderState &builderState,
                                                          const css::Value &value) noexcept
    {
      if constexpr (css::IsLonePropertyValue<css::specified::Number<R, V>>)
      {
        if (const auto *typed = DynamicDowncast<css::TypedValue<css::specified::Number<R, V>>>(value))
        {
          return ConvertToStyle(typed->Get(), builderState);
        }
      }
      // A property whose computed number is clamped takes any number.
      if constexpr (R.ClampOptions == css::RangeClampOptions::ClampBoth)
      {
        if (const auto *typed = DynamicDowncast<css::TypedValue<css::specified::Number<>>>(value))
        {
          return {css::ClampToRange<R, V>(ConvertToStyle(typed->Get(), builderState).Value)};
        }
      }

      auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(builderState, value);
      if (!primitiveValue)
      {
        return 0_css_number;
      }
      return (*this)(builderState, *primitiveValue);
    }
  };

  template <css::Range R, typename V>
  struct CSSValueConversion<css::computed::Percentage<R, V>>
  {
    KRYS_NODISCARD css::computed::Percentage<R, V> operator()(BuilderState &builderState,
                                                              const css::PrimitiveValue &value) noexcept
    {
      return {
        css::ClampToRange<R, V>(value.ResolveAsPercentage<V>(builderState.CssToLengthConversionData()))};
    }

    KRYS_NODISCARD css::computed::Percentage<R, V> operator()(BuilderState &builderState,
                                                              const css::Value &value) noexcept
    {
      auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(builderState, value);
      if (!primitiveValue)
      {
        return 0_css_percentage;
      }
      return (*this)(builderState, *primitiveValue);
    }
  };

  template <css::Range R, typename V>
  struct CSSValueConversion<css::computed::Angle<R, V>>
  {
    KRYS_NODISCARD css::computed::Angle<R, V> operator()(BuilderState &builderState,
                                                         const css::PrimitiveValue &value) noexcept
    {
      return {css::ClampToRange<R, V>(value.ResolveAsAngle<V>(builderState.CssToLengthConversionData()))};
    }

    KRYS_NODISCARD css::computed::Angle<R, V> operator()(BuilderState &builderState,
                                                         const css::Value &value) noexcept
    {
      auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(builderState, value);
      if (!primitiveValue)
      {
        return 0_css_deg;
      }
      return (*this)(builderState, *primitiveValue);
    }
  };

  template <css::Range R, typename V>
  struct CSSValueConversion<css::computed::Length<R, V>>
  {
    KRYS_NODISCARD static css::ToLengthConversionData
      SelectConversionData(BuilderState &builderState) noexcept
    {
      if constexpr (R.ZoomOptions == css::RangeZoomOptions::Default)
      {
        return builderState.UseSVGZoomRulesForLength()
                 ? builderState.CssToLengthConversionData().CopyWithAdjustedZoom(1.0f)
                 : builderState.CssToLengthConversionData();
      }
      else if constexpr (R.ZoomOptions == css::RangeZoomOptions::Unzoomed)
      {
        if (EvaluationTimeZoomEnabled(builderState))
        {
          return builderState.CssToLengthConversionData().CopyWithAdjustedZoom(1.0f, R.ZoomOptions);
        }

        return builderState.UseSVGZoomRulesForLength()
                 ? builderState.CssToLengthConversionData().CopyWithAdjustedZoom(1.0f, R.ZoomOptions)
                 : builderState.CssToLengthConversionData();
      }
    }

    KRYS_NODISCARD css::computed::Length<R, V> operator()(BuilderState &builderState,
                                                          const css::PrimitiveValue &value) noexcept
    {
      auto conversionData = SelectConversionData(builderState);
      return {css::ClampToRange<R, V>(value.ResolveAsLength<V>(conversionData))};
    }

    KRYS_NODISCARD css::computed::Length<R, V> operator()(BuilderState &builderState,
                                                          const css::Value &value) noexcept
    {
      if (const auto *typed = DynamicDowncast<css::TypedValue<css::specified::Length<R, V>>>(value))
      {
        return ConvertToStyle(typed->Get(), builderState);
      }

      auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(builderState, value);
      if (!primitiveValue)
      {
        return 0_css_px;
      }
      return (*this)(builderState, *primitiveValue);
    }

    KRYS_NODISCARD css::computed::Length<R, V> operator()(const css::ToLengthConversionData &conversionData,
                                                          const css::PrimitiveValue &value) noexcept
    {
      return {css::ClampToRange<R, V>(value.ResolveAsLength<V>(conversionData))};
    }
  };

  template <css::Range R, typename V>
  struct CSSValueConversion<css::computed::Time<R, V>>
  {
    KRYS_NODISCARD css::computed::Time<R, V> operator()(BuilderState &builderState,
                                                        const css::PrimitiveValue &value) noexcept
    {
      return {css::ClampToRange<R, V>(value.ResolveAsTime<V>(builderState.CssToLengthConversionData()))};
    }

    KRYS_NODISCARD css::computed::Time<R, V> operator()(BuilderState &builderState,
                                                        const css::Value &value) noexcept
    {
      if constexpr (css::IsLonePropertyValue<css::specified::Time<R, V>>)
      {
        if (const auto *typed = DynamicDowncast<css::TypedValue<css::specified::Time<R, V>>>(value))
        {
          return ConvertToStyle(typed->Get(), builderState);
        }
      }

      auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(builderState, value);
      if (!primitiveValue)
      {
        return 0_css_s;
      }
      return (*this)(builderState, *primitiveValue);
    }
  };

  template <css::Range R, typename V>
  struct CSSValueConversion<css::computed::Resolution<R, V>>
  {
    KRYS_NODISCARD css::computed::Resolution<R, V> operator()(BuilderState &builderState,
                                                              const css::PrimitiveValue &value) noexcept
    {
      return {
        css::ClampToRange<R, V>(value.ResolveAsResolution<V>(builderState.CssToLengthConversionData()))};
    }

    KRYS_NODISCARD css::computed::Resolution<R, V> operator()(BuilderState &builderState,
                                                              const css::Value &value) noexcept
    {
      auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(builderState, value);
      if (!primitiveValue)
      {
        return 0_css_dppx;
      }
      return (*this)(builderState, *primitiveValue);
    }
  };

  template <css::Range R, typename V>
  struct CSSValueConversion<css::computed::Flex<R, V>>
  {
    KRYS_NODISCARD css::computed::Flex<R, V> operator()(BuilderState &builderState,
                                                        const css::PrimitiveValue &value) noexcept
    {
      return {css::ClampToRange<R, V>(value.ResolveAsFlex<V>(builderState.CssToLengthConversionData()))};
    }

    KRYS_NODISCARD css::computed::Flex<R, V> operator()(BuilderState &builderState,
                                                        const css::Value &value) noexcept
    {
      auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(builderState, value);
      if (!primitiveValue)
      {
        return 0_css_fr;
      }
      return (*this)(builderState, *primitiveValue);
    }
  };

  template <css::Range R, typename V>
  struct CSSValueConversion<css::computed::LengthPercentage<R, V>>
  {
    using StyleType = css::computed::LengthPercentage<R, V>;

    KRYS_NODISCARD static css::ToLengthConversionData
      SelectConversionData(BuilderState &builderState) noexcept
    {
      if constexpr (StyleType::Dimension::Range.ZoomOptions == css::RangeZoomOptions::Default)
      {
        return builderState.UseSVGZoomRulesForLength()
                 ? builderState.CssToLengthConversionData().CopyWithAdjustedZoom(1.0f)
                 : builderState.CssToLengthConversionData();
      }
      else if constexpr (StyleType::Dimension::Range.ZoomOptions == css::RangeZoomOptions::Unzoomed)
      {
        if (EvaluationTimeZoomEnabled(builderState))
        {
          return builderState.CssToLengthConversionData().CopyWithAdjustedZoom(1.0f);
        }

        return builderState.UseSVGZoomRulesForLength()
                 ? builderState.CssToLengthConversionData().CopyWithAdjustedZoom(1.0f)
                 : builderState.CssToLengthConversionData();
      }
    }

    KRYS_NODISCARD StyleType operator()(BuilderState &builderState, const css::PrimitiveValue &value) noexcept
    {
      auto conversionData = SelectConversionData(builderState);
      if (value.IsPercentage())
      {
        return typename StyleType::Percentage {
          css::ClampToRange<R, V>(value.ResolveAsPercentage<V>(conversionData))};
      }
      if (value.IsCalcPercentageWithLength())
      {
        return typename StyleType::Calc {
          value.CalcValue()->CreateCalculationValue(conversionData, css::SymbolTable {})};
      }
      return
        typename StyleType::Dimension {css::ClampToRange<R, V>(value.ResolveAsLength<V>(conversionData))};
    }

    KRYS_NODISCARD StyleType operator()(BuilderState &builderState, const css::Value &value) noexcept
    {
      auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(builderState, value);
      if (!primitiveValue)
      {
        return 0_css_px;
      }
      return (*this)(builderState, *primitiveValue);
    }
  };

  template <css::Range nR, css::Range pR, typename V>
  struct CSSValueConversion<css::computed::NumberOrPercentage<nR, pR, V>>
  {
    using StyleType = css::computed::NumberOrPercentage<nR, pR, V>;

    KRYS_NODISCARD StyleType operator()(BuilderState &builderState, const css::PrimitiveValue &value) noexcept
    {
      const auto &conversionData = builderState.CssToLengthConversionData();
      if (value.IsPercentage())
      {
        return typename StyleType::Percentage {
          css::ClampToRange<pR, V>(value.ResolveAsPercentage<V>(conversionData))};
      }
      return typename StyleType::Number {css::ClampToRange<nR, V>(value.ResolveAsNumber<V>(conversionData))};
    }

    KRYS_NODISCARD StyleType operator()(BuilderState &builderState, const css::Value &value) noexcept
    {
      auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(builderState, value);
      if (!primitiveValue)
      {
        return 0_css_number;
      }
      return (*this)(builderState, *primitiveValue);
    }
  };

  template <css::Range nR, css::Range pR, typename V>
  struct CSSValueConversion<css::computed::NumberOrPercentageResolvedToNumber<nR, pR, V>>
  {
    using StyleType = css::computed::NumberOrPercentageResolvedToNumber<nR, pR, V>;

    KRYS_NODISCARD StyleType operator()(BuilderState &builderState, const css::PrimitiveValue &value) noexcept
    {
      const auto &conversionData = builderState.CssToLengthConversionData();
      if (value.IsPercentage())
      {
        return typename StyleType::Percentage {
          css::ClampToRange<pR, V>(value.ResolveAsPercentage<V>(conversionData))};
      }
      return typename StyleType::Number {css::ClampToRange<nR, V>(value.ResolveAsNumber<V>(conversionData))};
    }

    KRYS_NODISCARD StyleType operator()(BuilderState &builderState, const css::Value &value) noexcept
    {
      auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(builderState, value);
      if (!primitiveValue)
      {
        return 0_css_number;
      }
      return (*this)(builderState, *primitiveValue);
    }
  };
}
