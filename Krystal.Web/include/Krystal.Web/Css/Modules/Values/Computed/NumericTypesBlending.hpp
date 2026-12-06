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
#include "Krystal.Web/Css/Modules/Values/Computed/Calc/Tree.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCalc.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web::style
{
  using namespace css::literals;

  // MARK: Interpolation of base numeric types
  // https://drafts.csswg.org/css-values/#combining-values
  template <css::computed::Numeric StyleType>
  struct Blending<StyleType>
  {
    KRYS_NODISCARD StyleType Blend(const StyleType &from, const StyleType &to,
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

      // FIXME: As interpolation may result in a value outside of the range allowed by the
      // primitive, we clamp the value back down to the allowed range. The spec states that
      // in some cases, an accumulated intermediate value should be allowed to be out of the
      // allowed range until after interpolation has completed, but we currently don't have
      // that concept.
      // https://drafts.csswg.org/css-values/#combining-range

      return StyleType {css::ClampToRange<StyleType::Range, typename StyleType::ResolvedValueType>(
        krys::web::Blend(from.Value, to.Value, context))};
    }
  };

  template <auto R, typename V>
  struct Blending<css::computed::Length<R, V>>
  {
    using StyleType = css::computed::Length<R, V>;

    KRYS_NODISCARD StyleType Blend(const StyleType &from, const StyleType &to,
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

      // FIXME: As interpolation may result in a value outside of the range allowed by the
      // primitive, we clamp the value back down to the allowed range. The spec states that
      // in some cases, an accumulated intermediate value should be allowed to be out of the
      // allowed range until after interpolation has completed, but we currently don't have
      // that concept.
      // https://drafts.csswg.org/css-values/#combining-range

      return StyleType {css::ClampToRange<StyleType::Range, typename StyleType::ResolvedValueType>(
        krys::web::Blend(from.UnresolvedValue(), to.UnresolvedValue(), context))};
    }
  };

  // MARK: Interpolation of mixed numeric types
  // https://drafts.csswg.org/css-values/#combine-mixed
  template <auto R, typename V>
  struct Blending<css::computed::LengthPercentage<R, V>>
  {
    using StyleType = css::computed::LengthPercentage<R, V>;
    using Length = typename StyleType::Dimension;
    using Percentage = typename StyleType::Percentage;
    using Calc = typename StyleType::Calc;

    KRYS_NODISCARD bool RequiresInterpolationForAccumulativeIteration(const StyleType &from,
                                                                      const StyleType &to) noexcept
    {
      return krys::HoldsAlternative<Calc>(from) || krys::HoldsAlternative<Calc>(to)
             || from.index() != to.index();
    }

    KRYS_NODISCARD StyleType Blend(const StyleType &from, const StyleType &to,
                                   const BlendingContext &context) noexcept
    {
      // Interpolation of dimension-percentage value combinations (e.g. <length-percentage>,
      // <frequency-percentage>, <angle-percentage>, <time-percentage> or equivalent notations) is defined as:
      //
      //  - equivalent to interpolation of <length> if both VA and VB are pure <length> values
      //  - equivalent to interpolation of <percentage> if both VA and VB are pure <percentage> values
      //  - equivalent to converting both values into a calc() expression representing the sum of the
      //    dimension type and a percentage (each possibly zero) and interpolating each component
      //    individually (as a <length>/<frequency>/<angle>/<time> and as a <percentage>, respectively)

      if (krys::HoldsAlternative<Calc>(from) || krys::HoldsAlternative<Calc>(to)
          || (from.index() != to.index()))
      {
        if (context.CompositeOperation != CompositeOperation::Replace)
        {
          return Calc {css::computed::calc::Add(CopyCalculation(from), CopyCalculation(to))};
        }

        bool fromIsZero = from.IsKnownZero();
        bool toIsZero = to.IsKnownZero();

        // 0% to 0px -> calc(0px + 0%) to calc(0px + 0%) -> 0px
        // 0px to 0% -> calc(0px + 0%) to calc(0px + 0%) -> 0px
        if (fromIsZero && toIsZero)
        {
          return 0_css_px;
        }

        if (!krys::HoldsAlternative<Calc>(to) && !krys::HoldsAlternative<Percentage>(from)
            && (context.Progress == 1 || fromIsZero))
        {
          if (krys::HoldsAlternative<Length>(to))
          {
            return style::Blend(Length(0_css_px), get<Length>(to), context);
          }

          return style::Blend(Percentage(0_css_percentage), get<Percentage>(to), context);
        }

        if (!krys::HoldsAlternative<Calc>(from) && !krys::HoldsAlternative<Percentage>(to)
            && (!context.Progress || toIsZero))
        {
          if (krys::HoldsAlternative<Length>(from))
          {
            return style::Blend(get<Length>(from), Length(0_css_px), context);
          }

          return style::Blend(get<Percentage>(from), Percentage(0_css_percentage), context);
        }

        return Calc {
          css::computed::calc::BlendChildren(CopyCalculation(from), CopyCalculation(to), context.Progress)};
      }

      if (!context.Progress && context.IsReplace())
      {
        return from;
      }

      if (context.Progress == 1 && context.IsReplace())
      {
        return to;
      }

      if (krys::HoldsAlternative<Length>(to))
      {
        return style::Blend(get<Length>(from), get<Length>(to), context);
      }

      return style::Blend(get<Percentage>(from), get<Percentage>(to), context);
    }
  };

  // `NumberOrPercentageResolvedToNumber<nR, pR, V>` forwards to `Number<nR, V>`.
  template <auto nR, auto pR, typename V>
  struct Blending<css::computed::NumberOrPercentageResolvedToNumber<nR, pR, V>>
  {
    using StyleType = css::computed::NumberOrPercentageResolvedToNumber<nR, pR, V>;

    KRYS_NODISCARD bool CanBlend(const StyleType &a, const StyleType &b) noexcept
    {
      return style::CanBlend(a.Value, b.Value);
    }

    KRYS_NODISCARD StyleType Blend(const StyleType &a, const StyleType &b,
                                   const BlendingContext &context) noexcept
    {
      return style::Blend(a.Value, b.Value, context);
    }
  };
}
