/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/Calc/Tree.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/Calc/Value.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCalc.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"
#include <algorithm>

namespace krys::web::style
{
  using namespace css::literals;

#pragma region Length

  template <auto R, typename V, typename Result>
  struct Evaluation<css::computed::Length<R, V>, Result>
  {
    KRYS_NODISCARD constexpr Result operator()(const css::computed::Length<R, V> &value,
                                               ZoomNeeded token) noexcept
    requires(R.ZoomOptions == css::RangeZoomOptions::Default)
    {
      return Result(value.ResolveZoom(token));
    }

    KRYS_NODISCARD constexpr Result operator()(const css::computed::Length<R, V> &value,
                                               ZoomFactor zoom) noexcept
    requires(R.ZoomOptions == css::RangeZoomOptions::Unzoomed)
    {
      return Result(value.ResolveZoom(zoom));
    }

    KRYS_NODISCARD constexpr Result operator()(const css::computed::Length<R, V> &value, Result,
                                               ZoomNeeded token) noexcept
    requires(R.ZoomOptions == css::RangeZoomOptions::Default)
    {
      return Result(value.ResolveZoom(token));
    }

    KRYS_NODISCARD constexpr Result operator()(const css::computed::Length<R, V> &value, Result,
                                               ZoomFactor zoom) noexcept
    requires(R.ZoomOptions == css::RangeZoomOptions::Unzoomed)
    {
      return Result(value.ResolveZoom(zoom));
    }
  };

#pragma endregion

#pragma region Percentage

  template <auto R, typename V, typename Result>
  struct Evaluation<css::computed::Percentage<R, V>, Result>
  {
    KRYS_NODISCARD constexpr Result operator()(const css::computed::Percentage<R, V> &percentage) noexcept
    {
      return Result(percentage.Value / 100.0);
    }

    KRYS_NODISCARD constexpr Result operator()(const css::computed::Percentage<R, V> &percentage,
                                               Result referenceLength) noexcept
    {
      return Result(percentage.Value / 100.0 * referenceLength);
    }
  };

#pragma endregion

#pragma region Numeric

  template <css::computed::NonCompositeNumeric StyleType, typename Result>
  struct Evaluation<StyleType, Result>
  {
    KRYS_NODISCARD constexpr Result operator()(const StyleType &value) noexcept
    {
      return Result(value.Value);
    }

    KRYS_NODISCARD constexpr Result operator()(const StyleType &value, Result) noexcept
    {
      return Result(value.Value);
    }
  };

#pragma endregion

#pragma region Calculation

  template <typename Result>
  struct Evaluation<Ref<css::computed::calc::Value>, Result>
  {
    KRYS_NODISCARD Result operator()(const Ref<css::computed::calc::Value> &calculation,
                                     Result referenceLength, ZoomFactor usedZoom) noexcept
    {
      return Result(calculation->Evaluate(referenceLength, usedZoom));
    }

    KRYS_NODISCARD Result operator()(const Ref<css::computed::calc::Value> &calculation,
                                     Result referenceLength, ZoomNeeded token) noexcept
    {
      return Result(calculation->Evaluate(referenceLength, token));
    }
  };

  template <css::computed::Calc Calculation, typename Result>
  struct Evaluation<Calculation, Result>
  {
    template <typename... Rest>
    KRYS_NODISCARD Result operator()(const Calculation &calculation, Result referenceLength, ZoomNeeded token,
                                     Rest &&...rest) noexcept
    requires(Calculation::Range.ZoomOptions == css::RangeZoomOptions::Default)
    {
      return Evaluate<Result>(ShareRef(calculation.Calculation()), referenceLength, token,
                              std::forward<Rest>(rest)...);
    }

    template <typename... Rest>
    KRYS_NODISCARD Result operator()(const Calculation &calculation, Result referenceLength,
                                     ZoomFactor usedZoom, Rest &&...rest) noexcept
    requires(Calculation::Range.ZoomOptions == css::RangeZoomOptions::Unzoomed)
    {
      return Evaluate<Result>(ShareRef(calculation.Calculation()), referenceLength, usedZoom,
                              std::forward<Rest>(rest)...);
    }
  };

#pragma endregion

#pragma region LengthPercentage

  template <auto R, typename V, typename Result>
  struct Evaluation<css::computed::LengthPercentage<R, V>, Result>
  {
    KRYS_NODISCARD constexpr Result operator()(const css::computed::LengthPercentage<R, V> &lengthPercentage,
                                               Result referenceLength, ZoomNeeded token) noexcept
    requires(R.ZoomOptions == css::RangeZoomOptions::Default)
    {
      return krys::SwitchOn(
        lengthPercentage,
        [&](const typename css::computed::LengthPercentage<R, V>::Dimension &length) -> Result
        { return Evaluate<Result>(length, token); },
        [&](const typename css::computed::LengthPercentage<R, V>::Percentage &percentage) -> Result
        { return Evaluate<Result>(percentage, referenceLength); },
        [&](const typename css::computed::LengthPercentage<R, V>::Calc &calculation) -> Result
        { return Evaluate<Result>(calculation, referenceLength, token); });
    }

    KRYS_NODISCARD constexpr Result operator()(const css::computed::LengthPercentage<R, V> &lengthPercentage,
                                               Result referenceLength, ZoomFactor zoom) noexcept
    requires(R.ZoomOptions == css::RangeZoomOptions::Unzoomed)
    {
      return krys::SwitchOn(
        lengthPercentage,
        [&](const typename css::computed::LengthPercentage<R, V>::Dimension &length) -> Result
        { return Evaluate<Result>(length, zoom); },
        [&](const typename css::computed::LengthPercentage<R, V>::Percentage &percentage) -> Result
        { return Evaluate<Result>(percentage, referenceLength); },
        [&](const typename css::computed::LengthPercentage<R, V>::Calc &calculation) -> Result
        { return Evaluate<Result>(calculation, referenceLength, zoom); });
    }
  };

#pragma endregion

#pragma region NumberOrPercentageResolvedToNumber

  template <css::Range nR, css::Range pR, typename V, typename Result>
  struct Evaluation<css::computed::NumberOrPercentageResolvedToNumber<nR, pR, V>, Result>
  {
    KRYS_NODISCARD constexpr Result
      operator()(const css::computed::NumberOrPercentageResolvedToNumber<nR, pR, V> &value) noexcept
    {
      return Evaluate<Result>(value.Value);
    }

    KRYS_NODISCARD constexpr Result
      operator()(const css::computed::NumberOrPercentageResolvedToNumber<nR, pR, V> &value, Result) noexcept
    {
      return Evaluate<Result>(value.Value);
    }
  };

#pragma endregion

#pragma region SpaceSeparatedPoint

  template <typename T>
  struct Evaluation<css::SpaceSeparatedPoint<T>, PointF>
  {
    KRYS_NODISCARD PointF operator()(const css::SpaceSeparatedPoint<T> &value, SizeF referenceBox) noexcept
    requires HasTwoParameterEvaluate<T, float, float>
    {
      return {Evaluate<float>(value.x(), referenceBox.Width()),
              Evaluate<float>(value.y(), referenceBox.Height())};
    }

    KRYS_NODISCARD PointF operator()(const css::SpaceSeparatedPoint<T> &value, SizeF referenceBox,
                                     ZoomNeeded token) noexcept
    requires HasThreeParameterEvaluate<T, float, float, ZoomNeeded>
    {
      return {Evaluate<float>(value.x(), referenceBox.Width(), token),
              Evaluate<float>(value.y(), referenceBox.Height(), token)};
    }

    KRYS_NODISCARD PointF operator()(const css::SpaceSeparatedPoint<T> &value, SizeF referenceBox,
                                     ZoomFactor zoom) noexcept
    requires HasThreeParameterEvaluate<T, float, float, ZoomFactor>
    {
      return {Evaluate<float>(value.x(), referenceBox.Width(), zoom),
              Evaluate<float>(value.y(), referenceBox.Height(), zoom)};
    }
  };

  template <typename T>
  struct Evaluation<css::SpaceSeparatedPoint<T>, LayoutPoint>
  {
    KRYS_NODISCARD LayoutPoint operator()(const css::SpaceSeparatedPoint<T> &value,
                                          LayoutSize referenceBox) noexcept
    requires HasTwoParameterEvaluate<T, LayoutUnit, LayoutUnit>
    {
      return {Evaluate<LayoutUnit>(value.x(), referenceBox.Width()),
              Evaluate<LayoutUnit>(value.y(), referenceBox.Height())};
    }

    KRYS_NODISCARD LayoutPoint operator()(const css::SpaceSeparatedPoint<T> &value, LayoutSize referenceBox,
                                          ZoomNeeded token) noexcept
    requires HasThreeParameterEvaluate<T, LayoutUnit, LayoutUnit, ZoomNeeded>
    {
      return {Evaluate<LayoutUnit>(value.x(), referenceBox.Width(), token),
              Evaluate<LayoutUnit>(value.y(), referenceBox.Height(), token)};
    }

    KRYS_NODISCARD LayoutPoint operator()(const css::SpaceSeparatedPoint<T> &value, LayoutSize referenceBox,
                                          ZoomFactor zoom) noexcept
    requires HasThreeParameterEvaluate<T, LayoutUnit, LayoutUnit, ZoomFactor>
    {
      return {Evaluate<LayoutUnit>(value.x(), referenceBox.Width(), zoom),
              Evaluate<LayoutUnit>(value.y(), referenceBox.Height(), zoom)};
    }
  };

#pragma endregion

#pragma region SpaceSeparatedSize

  template <typename T>
  struct Evaluation<css::SpaceSeparatedSize<T>, SizeF>
  {
    KRYS_NODISCARD SizeF operator()(const css::SpaceSeparatedSize<T> &value, SizeF referenceBox) noexcept
    requires HasTwoParameterEvaluate<T, float, float>
    {
      return {Evaluate<float>(value.Width(), referenceBox.Width()),
              Evaluate<float>(value.Height(), referenceBox.Height())};
    }

    KRYS_NODISCARD SizeF operator()(const css::SpaceSeparatedSize<T> &value, SizeF referenceBox,
                                    ZoomNeeded token) noexcept
    requires HasThreeParameterEvaluate<T, float, float, ZoomNeeded>
    {
      return {Evaluate<float>(value.Width(), referenceBox.Width(), token),
              Evaluate<float>(value.Height(), referenceBox.Height(), token)};
    }

    KRYS_NODISCARD SizeF operator()(const css::SpaceSeparatedSize<T> &value, SizeF referenceBox,
                                    ZoomFactor zoom) noexcept
    requires HasThreeParameterEvaluate<T, float, float, ZoomFactor>
    {
      return {Evaluate<float>(value.Width(), referenceBox.Width(), zoom),
              Evaluate<float>(value.Height(), referenceBox.Height(), zoom)};
    }
  };

  template <typename T>
  struct Evaluation<css::SpaceSeparatedSize<T>, LayoutSize>
  {
    KRYS_NODISCARD LayoutSize operator()(const css::SpaceSeparatedSize<T> &value,
                                         LayoutSize referenceBox) noexcept
    requires HasTwoParameterEvaluate<T, LayoutUnit, LayoutUnit>
    {
      return {Evaluate<LayoutUnit>(value.Width(), referenceBox.Width()),
              Evaluate<LayoutUnit>(value.Height(), referenceBox.Height())};
    }

    KRYS_NODISCARD LayoutSize operator()(const css::SpaceSeparatedSize<T> &value, LayoutSize referenceBox,
                                         ZoomNeeded token) noexcept
    requires HasThreeParameterEvaluate<T, LayoutUnit, LayoutUnit, ZoomNeeded>
    {
      return {Evaluate<LayoutUnit>(value.Width(), referenceBox.Width(), token),
              Evaluate<LayoutUnit>(value.Height(), referenceBox.Height(), token)};
    }

    KRYS_NODISCARD LayoutSize operator()(const css::SpaceSeparatedSize<T> &value, LayoutSize referenceBox,
                                         ZoomFactor zoom) noexcept
    requires HasThreeParameterEvaluate<T, LayoutUnit, LayoutUnit, ZoomFactor>
    {
      return {Evaluate<LayoutUnit>(value.Width(), referenceBox.Width(), zoom),
              Evaluate<LayoutUnit>(value.Height(), referenceBox.Height(), zoom)};
    }
  };

#pragma endregion

#pragma region MinimallySerialisingSpaceSeparatedSize

  template <typename T>
  struct Evaluation<css::MinimallySerialisingSpaceSeparatedSize<T>, SizeF>
  {
    KRYS_NODISCARD SizeF operator()(const css::MinimallySerialisingSpaceSeparatedSize<T> &value,
                                    SizeF referenceBox) noexcept
    requires HasTwoParameterEvaluate<T, float, float>
    {
      return {Evaluate<float>(value.Width(), referenceBox.Width()),
              Evaluate<float>(value.Height(), referenceBox.Height())};
    }

    KRYS_NODISCARD SizeF operator()(const css::MinimallySerialisingSpaceSeparatedSize<T> &value,
                                    SizeF referenceBox, ZoomNeeded token) noexcept
    requires HasThreeParameterEvaluate<T, float, float, ZoomNeeded>
    {
      return {Evaluate<float>(value.Width(), referenceBox.Width(), token),
              Evaluate<float>(value.Height(), referenceBox.Height(), token)};
    }

    KRYS_NODISCARD SizeF operator()(const css::MinimallySerialisingSpaceSeparatedSize<T> &value,
                                    SizeF referenceBox, ZoomFactor zoom) noexcept
    requires HasThreeParameterEvaluate<T, float, float, ZoomFactor>
    {
      return {Evaluate<float>(value.Width(), referenceBox.Width(), zoom),
              Evaluate<float>(value.Height(), referenceBox.Height(), zoom)};
    }
  };

  template <typename T>
  struct Evaluation<css::MinimallySerialisingSpaceSeparatedSize<T>, LayoutSize>
  {
    KRYS_NODISCARD LayoutSize operator()(const css::MinimallySerialisingSpaceSeparatedSize<T> &value,
                                         LayoutSize referenceBox) noexcept
    requires HasTwoParameterEvaluate<T, LayoutUnit, LayoutUnit>
    {
      return {Evaluate<LayoutUnit>(value.Width(), referenceBox.Width()),
              Evaluate<LayoutUnit>(value.Height(), referenceBox.Height())};
    }

    KRYS_NODISCARD LayoutSize operator()(const css::MinimallySerialisingSpaceSeparatedSize<T> &value,
                                         LayoutSize referenceBox, ZoomNeeded token) noexcept
    requires HasThreeParameterEvaluate<T, LayoutUnit, LayoutUnit, ZoomNeeded>
    {
      return {Evaluate<LayoutUnit>(value.Width(), referenceBox.Width(), token),
              Evaluate<LayoutUnit>(value.Height(), referenceBox.Height(), token)};
    }

    KRYS_NODISCARD LayoutSize operator()(const css::MinimallySerialisingSpaceSeparatedSize<T> &value,
                                         LayoutSize referenceBox, ZoomFactor zoom) noexcept
    requires HasThreeParameterEvaluate<T, LayoutUnit, LayoutUnit, ZoomFactor>
    {
      return {Evaluate<LayoutUnit>(value.Width(), referenceBox.Width(), zoom),
              Evaluate<LayoutUnit>(value.Height(), referenceBox.Height(), zoom)};
    }
  };

#pragma endregion

#pragma region Calculated Evaluations

  /// @brief Convert to `calc(100% - value)`.
  template <auto R, typename V>
  KRYS_NODISCARD css::computed::LengthPercentage<R, V>
    Reflect(const css::computed::LengthPercentage<R, V> &value) noexcept
  {
    using Result = css::computed::LengthPercentage<R, V>;
    using Dimension = typename Result::Dimension;
    using Percentage = typename Result::Percentage;
    using Calc = typename Result::Calc;

    return krys::SwitchOn(
      value,
      [&](const Dimension &dimension) -> Result
      {
        // If `value` is 0, we can avoid the `calc` altogether.
        if (dimension == 0_css_px)
        {
          return 100_css_percentage;
        }

        // Turn this into a calc expression: `calc(100% - value)`.
        return Calc {css::computed::calc::Subtract(css::computed::calc::CreatePercentage(100),
                                                   CopyCalculation(dimension))};
      },
      [&](const Percentage &percentage) -> Result
      {
        // If `value` is a percentage, we can avoid the `calc` altogether.
        return 100_css_percentage - percentage.Value;
      },
      [&](const Calc &calculation) -> Result
      {
        // Turn this into a calc expression: `calc(100% - value)`.
        return Calc {css::computed::calc::Subtract(css::computed::calc::CreatePercentage(100),
                                                   CopyCalculation(calculation))};
      });
  }

  /// @brief Merges the two ranges, `aR` and `bR`, creating a union of their ranges.
  KRYS_NODISCARD consteval css::Range MergeRanges(css::Range aR, css::Range bR) noexcept
  {
    return css::Range {std::min(aR.Min, bR.Min), std::max(aR.Max, bR.Max)};
  }

  /// @brief Convert to `calc(100% - (a + b))`.
  ///
  /// Returns a LengthPercentage with range, `resultR`, equal to union of the two input ranges `aR` and `bR`.
  template <auto aR, auto bR, typename V>
  KRYS_NODISCARD css::computed::LengthPercentage<MergeRanges(aR, bR), V>
    ReflectSum(const css::computed::LengthPercentage<aR, V> &a,
               const css::computed::LengthPercentage<bR, V> &b) noexcept
  {
    constexpr auto resultR = MergeRanges(aR, bR);

    using Result = css::computed::LengthPercentage<resultR, V>;
    using CalcResult = typename Result::Calc;
    using PercentageA = typename css::computed::LengthPercentage<aR, V>::Percentage;
    using PercentageB = typename css::computed::LengthPercentage<bR, V>::Percentage;

    bool aIsZero = a.IsKnownZero();
    bool bIsZero = b.IsKnownZero();

    // If both `a` and `b` are 0, turn this into a calc expression: `calc(100% - (0 + 0))` aka `100%`.
    if (aIsZero && bIsZero)
    {
      return 100_css_percentage;
    }

    // If just `a` is 0, we can just consider the case of `calc(100% - b)`.
    if (aIsZero)
    {
      return krys::SwitchOn(
        b,
        [&](const PercentageB &percentage) -> Result
        {
          // And if `b` is a percent, we can avoid the `calc` altogether.
          return 100_css_percentage - percentage.Value;
        },
        [&](const auto &alternative) -> Result
        {
          // Otherwise, turn this into a calc expression: `calc(100% - b)`.
          return CalcResult {css::computed::calc::Subtract(css::computed::calc::CreatePercentage(100),
                                                           CopyCalculation(alternative))};
        });
    }

    // If just `b` is 0, we can just consider the case of `calc(100% - a)`.
    if (bIsZero)
    {
      return krys::SwitchOn(
        a,
        [&](const PercentageA &percentage) -> Result
        {
          // And if `a` is a percent, we can avoid the `calc` altogether.
          return 100_css_percentage - percentage.Value;
        },
        [&](const auto &alternative) -> Result
        {
          // Otherwise, turn this into a calc expression: `calc(100% - a)`.
          return CalcResult {css::computed::calc::Subtract(css::computed::calc::CreatePercentage(100),
                                                           CopyCalculation(alternative))};
        });
    }

    // If both and `a` and `b` are percentages, we can avoid the `calc` altogether.
    if (krys::HoldsAlternative<PercentageA>(a) && krys::HoldsAlternative<PercentageB>(b))
    {
      return 100_css_percentage - (get<PercentageA>(a).Value + get<PercentageB>(b).Value);
    }

    // Otherwise, turn this into a calc expression: `calc(100% - (a + b))`.
    return CalcResult {
      css::computed::calc::Subtract(css::computed::calc::CreatePercentage(100),
                                    css::computed::calc::Add(CopyCalculation(a), CopyCalculation(b)))};
  }

#pragma endregion
}
