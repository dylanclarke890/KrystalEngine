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
#include "Krystal.Web/Css/Values/Computed/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberCalc.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::traits
{
  // MARK: Interpolation of base numeric types
  /// @see https://drafts.csswg.org/css-values/#combining-values
  template <computed::NonCompositeNumeric StyleType>
  struct Blend<StyleType>
  {
    KRYS_NODISCARD StyleType operator()(const StyleType &from, const StyleType &to,
                                        const BlendingContext &context) noexcept
    {
      if (!context.Progress && context.IsReplace())
      {
        return from;
      }

      if (context.Progress == 1 && context.IsReplace())
      {
        return to;
      }

      auto value = [](const StyleType &number)
      {
        if constexpr (StyleType::CSS::Kind == NumericKind::Length)
        {
          return number.UnresolvedValue();
        }
        else
        {
          return number.Value;
        }
      };

      // FIXME: As interpolation may result in a value outside of the range allowed by the
      // primitive, we clamp the value back down to the allowed range. The spec states that
      // in some cases, an accumulated intermediate value should be allowed to be out of the
      // allowed range until after interpolation has completed, but we currently don't have
      // that concept.
      // @see https://drafts.csswg.org/css-values/#combining-range

      return StyleType {ClampToRange<StyleType::Range, typename StyleType::ResolvedValueType>(
        krys::web::Blend(value(from), value(to), context))};
    }
  };

  // MARK: Interpolation of mixed numeric types
  /// @see https://drafts.csswg.org/css-values/#combine-mixed
  template <computed::LengthPercentageNumeric T>
  struct Blend<T>
  {
    using Length = typename T::Dimension;
    using Percentage = typename T::Percentage;
    using Calc = typename T::Calc;

    /// @brief The deepest calculation that's blended, so that an animation that's often restarted can't build
    /// one too deep to recurse through.
    constexpr static size_t MaximumTreeDepth = 128uz;

    KRYS_NODISCARD bool RequiresInterpolationForAccumulativeIteration(const T &from, const T &to) noexcept
    {
      return !from.HasSameType(to) || from.IsCalculated();
    }

    KRYS_NODISCARD T operator()(const T &from, const T &to, const BlendingContext &context) noexcept
    {
      // Interpolation of dimension-percentage value combinations (e.g. <length-percentage>,
      // <frequency-percentage>, <angle-percentage>, <time-percentage> or equivalent notations) is defined as:
      //
      //  - equivalent to interpolation of <length> if both VA and VB are pure <length> values
      //  - equivalent to interpolation of <percentage> if both VA and VB are pure <percentage> values
      //  - equivalent to converting both values into a calc() expression representing the sum of the
      //    dimension type and a percentage (each possibly zero) and interpolating each component
      //    individually (as a <length>/<frequency>/<angle>/<time> and as a <percentage>, respectively)

      if (from.HasSameType(to) && !from.IsCalculated())
      {
        return BlendSameType(from, to, context);
      }

      if (context.CompositeOperation != CompositeOperation::Replace)
      {
        return Calc {computed::calc::Add(css::CopyCalculation(from), css::CopyCalculation(to))};
      }

      if (!to.IsCalculated() && !from.IsPercent() && (context.Progress == 1 || IsZeroLength(from)))
      {
        return BlendSameType(ZeroLike(to), to, context);
      }

      if (!from.IsCalculated() && !to.IsPercent() && (!context.Progress || IsZeroLength(to)))
      {
        return BlendSameType(from, ZeroLike(from), context);
      }

      if (IsTooDeep(from) || IsTooDeep(to))
      {
        return Calc {css::CopyCalculation(to)};
      }

      return Calc {computed::calc::BlendChildren(css::CopyCalculation(from), css::CopyCalculation(to),
                                                 context.Progress)};
    }

  private:
    KRYS_NODISCARD static T BlendSameType(const T &from, const T &to, const BlendingContext &context) noexcept
    {
      if (auto length = to.TryFixed())
      {
        return css::Blend(*from.TryFixed(), *length, context);
      }

      return css::Blend(*from.TryPercentage(), *to.TryPercentage(), context);
    }

    KRYS_NODISCARD static T ZeroLike(const T &value) noexcept
    {
      return value.IsFixed() ? T {Length {0_css_px}} : T {Percentage {0_css_percentage}};
    }

    KRYS_NODISCARD static bool IsZeroLength(const T &value) noexcept
    {
      auto length = value.TryFixed();
      return length && length->UnresolvedValue() == 0;
    }

    KRYS_NODISCARD static bool IsTooDeep(const T &value) noexcept
    {
      return value.SwitchOn(
        [](const Calc &calc)
        { return computed::calc::ComputeDepth(calc.Calculation().GetTree()) > MaximumTreeDepth; },
        [](const auto &) { return false; });
    }
  };

  // `NumberOrPercentageResolvedToNumber<nR, pR, V>` forwards to `Number<nR, V>`.
  template <auto nR, auto pR, typename V>
  struct Blend<computed::NumberOrPercentageResolvedToNumber<nR, pR, V>>
  {
    using StyleType = computed::NumberOrPercentageResolvedToNumber<nR, pR, V>;

    KRYS_NODISCARD bool CanBlend(const StyleType &a, const StyleType &b) noexcept
    {
      return css::CanBlend(a.Value, b.Value);
    }

    KRYS_NODISCARD StyleType operator()(const StyleType &a, const StyleType &b,
                                        const BlendingContext &context) noexcept
    {
      return css::Blend(a.Value, b.Value, context);
    }
  };
}
