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
#include "Krystal.Web/Css/Values/Computed/Calc/Tree.hpp"
#include "Krystal.Web/Css/Values/Computed/Calc/Value.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/LengthPercentage.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberCalc.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"

namespace krys::web::css
{
  using namespace literals;

  namespace traits
  {
#pragma region Length

    template <auto R, typename V, typename Result>
    struct ToUsed<computed::Length<R, V>, Result>
    {
      KRYS_NODISCARD constexpr Result operator()(const computed::Length<R, V> &value,
                                                 ZoomFactor zoom) noexcept
      {
        return Result(value.ResolveZoom(zoom));
      }

      KRYS_NODISCARD constexpr Result operator()(const computed::Length<R, V> &value, Result,
                                                 ZoomFactor zoom) noexcept
      {
        return Result(value.ResolveZoom(zoom));
      }
    };

#pragma endregion

#pragma region Percentage

    template <auto R, typename V, typename Result>
    struct ToUsed<computed::Percentage<R, V>, Result>
    {
      KRYS_NODISCARD constexpr Result operator()(const computed::Percentage<R, V> &percentage) noexcept
      {
        return Result(percentage.Value / 100.0);
      }

      KRYS_NODISCARD constexpr Result operator()(const computed::Percentage<R, V> &percentage,
                                                 Result referenceLength) noexcept
      {
        return Result(PercentageOf(percentage.Value, static_cast<double>(referenceLength)));
      }
    };

#pragma endregion

#pragma region Numeric

    template <computed::NonCompositeNumeric StyleType, typename Result>
    struct ToUsed<StyleType, Result>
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
    struct ToUsed<Ref<computed::calc::Value>, Result>
    {
      KRYS_NODISCARD Result operator()(const Ref<computed::calc::Value> &calculation, Result referenceLength,
                                       ZoomFactor usedZoom) noexcept
      {
        return Result(calculation->Evaluate(referenceLength, usedZoom));
      }

      /// @brief The result of a calculation without lengths, such as an angle's.
      KRYS_NODISCARD Result operator()(const Ref<computed::calc::Value> &calculation,
                                       Result referenceLength) noexcept
      {
        return Result(calculation->Evaluate(referenceLength));
      }
    };

    template <computed::Calc Calculation, typename Result>
    struct ToUsed<Calculation, Result>
    {
      /// @brief Whether the calculation's lengths need the zoom they're used at.
      constexpr static bool HasLengths =
        Calculation::Kind == NumericKind::Length || Calculation::Kind == NumericKind::LengthPercentage;

      template <typename... Rest>
      KRYS_NODISCARD Result operator()(const Calculation &calculation, Result referenceLength,
                                       Rest &&...rest) noexcept
      requires(!HasLengths)
      {
        return css::ToUsed<Result>(ShareRef(calculation.Calculation()), referenceLength,
                                   std::forward<Rest>(rest)...);
      }

      template <typename... Rest>
      KRYS_NODISCARD Result operator()(const Calculation &calculation, Result referenceLength,
                                       ZoomFactor usedZoom, Rest &&...rest) noexcept
      requires(HasLengths)
      {
        return css::ToUsed<Result>(ShareRef(calculation.Calculation()), referenceLength, usedZoom,
                                   std::forward<Rest>(rest)...);
      }
    };

#pragma endregion

#pragma region NumberOrPercentageResolvedToNumber

    template <NumericRange nR, NumericRange pR, typename V, typename Result>
    struct ToUsed<computed::NumberOrPercentageResolvedToNumber<nR, pR, V>, Result>
    {
      KRYS_NODISCARD constexpr Result
        operator()(const computed::NumberOrPercentageResolvedToNumber<nR, pR, V> &value) noexcept
      {
        return css::ToUsed<Result>(value.Value);
      }

      KRYS_NODISCARD constexpr Result
        operator()(const computed::NumberOrPercentageResolvedToNumber<nR, pR, V> &value, Result) noexcept
      {
        return css::ToUsed<Result>(value.Value);
      }
    };
  }

#pragma endregion
}
