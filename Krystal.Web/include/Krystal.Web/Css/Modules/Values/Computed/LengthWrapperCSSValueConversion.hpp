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

#include "Krystal.Web/Css/Modules/Values/Computed/LengthResolution.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapper.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/SymbolTable.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/Value.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::css::computed
{
  namespace detail_length_wrapper
  {
    // Without keywords, the specified numeric itself.
    template <typename N>
    typename N::CSS SpecifiedOf(const LengthWrapperBase<N> *);

    template <typename N, css::specified::PrimitiveKeyword K, css::specified::PrimitiveKeyword... Ks>
    css::specified::PrimitiveNumericOrKeyword<typename N::CSS, K, Ks...>
      SpecifiedOf(const LengthWrapperBase<N, K, Ks...> *);
  }

  /// @brief The typed specified value a length wrapper's property parses into, where it does
  /// (`LengthWrapperParsesTyped`).
  template <LengthWrapperBaseDerived T>
  using LengthWrapperSpecified = decltype(detail_length_wrapper::SpecifiedOf(std::declval<const T *>()));
}

namespace krys::web::style
{
  // MARK: - Conversion

  template <css::computed::LengthWrapperBaseDerived T>
  struct CSSValueConversion<T>
  {
    template <typename K>
    static bool ProcessKeyword(const K &keyword, css::ValueId valueId, Maybe<T> &result) noexcept
    {
      if (valueId == keyword.Value)
      {
        result = T {keyword};
        return true;
      }

      return false;
    }

    KRYS_NODISCARD static css::ToLengthConversionData
      SelectConversionData(BuilderState &builderState) noexcept
    {
      if constexpr (T::Fixed::Range.ZoomOptions == css::RangeZoomOptions::Default)
      {
        return builderState.UseSVGZoomRulesForLength()
                 ? builderState.CssToLengthConversionData().CopyWithAdjustedZoom(1.0f)
                 : builderState.CssToLengthConversionData();
      }
      else if constexpr (T::Fixed::Range.ZoomOptions == css::RangeZoomOptions::Unzoomed)
      {
        if (EvaluationTimeZoomEnabled(builderState))
        {
          return builderState.CssToLengthConversionData().CopyWithAdjustedZoom(1.0f,
                                                                               T::Fixed::Range.ZoomOptions);
        }

        return builderState.UseSVGZoomRulesForLength()
                 ? builderState.CssToLengthConversionData().CopyWithAdjustedZoom(1.0f)
                 : builderState.CssToLengthConversionData();
      }
    }

    KRYS_NODISCARD T operator()(BuilderState &state, const css::PrimitiveValue &primitiveValue) noexcept
    {
      using namespace css::literals;

      auto convertLengthPercentage = [&]() -> T
      {
        auto conversionData = SelectConversionData(state);

        if (primitiveValue.IsLength())
        {
          return T {typename T::Fixed {
                      css::ClampToRange<T::Fixed::Range, float>(
                        primitiveValue.ResolveAsLength(conversionData), style::MinValueForCssLength,
                        style::MaxValueForCssLength),
                    },
                    primitiveValue.Unit() == css::UnitType::QuirkyEm};
        }

        if (primitiveValue.IsPercentage())
        {
          return T {typename T::Percentage {
            css::ClampToRange<T::Percentage::Range, float>(
              primitiveValue.ResolveAsPercentage<float>(conversionData)),
          }};
        }

        if (primitiveValue.IsCalcPercentageWithLength())
        {
          return T {typename T::Calc {
            primitiveValue.CalcValue()->CreateCalculationValue(conversionData, css::SymbolTable {})}};
        }

        krys_debug_assert_msg(false, "Unexpected length-percentage value");
        state.SetCurrentPropertyInvalidAtComputedValueTime();
        return 0_css_px;
      };

      if constexpr (!T::Keywords::Count)
      {
        return convertLengthPercentage();
      }
      else
      {
        auto valueId = primitiveValue.ValueId();
        if (valueId == css::ValueId::Invalid)
        {
          return convertLengthPercentage();
        }

        constexpr auto keywordsTuple = T::Keywords::Tuple;

        auto result = std::apply(
          [&](const auto &...keyword)
          {
            Maybe<T> result;
            (ProcessKeyword(keyword, valueId, result) || ...);
            return result;
          },
          keywordsTuple);

        if (result)
        {
          return *result;
        }

        state.SetCurrentPropertyInvalidAtComputedValueTime();
        return 0_css_px;
      }
    }

    KRYS_NODISCARD T operator()(BuilderState &state, const css::Value &value) noexcept
    {
      using namespace css::literals;
      if constexpr (css::computed::LengthWrapperParsesTyped<T>)
      {
        using Specified = css::computed::LengthWrapperSpecified<T>;
        using SpecifiedNumeric = typename T::Specified::CSS;
        if (const auto *typed = DynamicDowncast<css::TypedValue<Specified>>(value))
        {
          return krys::SwitchOn(
            typed->Get(), [&](const typename Specified::Raw &raw) -> T
            { return T {ConvertToStyle(SpecifiedNumeric {raw}, state)}; },
            [&](const typename Specified::Calc &calc) -> T
            { return T {ConvertToStyle(SpecifiedNumeric {calc}, state)}; },
            [](css::specified::PrimitiveKeyword auto keyword) -> T { return T {keyword}; });
        }
      }

      auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(state, value);
      if (!primitiveValue)
      {
        return 0_css_px;
      }

      return (*this)(state, *primitiveValue);
    }
  };
}
