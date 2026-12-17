/*
 * Copyright (C) 2020 Apple Inc. All rights reserved.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/CSS/Grid/Computed/GridTrackSize.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::traits
{
  computed::GridTrackSize
    ToComputed<computed::GridTrackSize>::operator()(const specified::GridTrackSize &value,
                                                    const ComputationContext &context) noexcept
  {
    using computed::GridTrackBreadth;
    using computed::GridTrackSize;
    auto toBreadth = [&](const auto &breadth)
    {
      return krys::SwitchOn(
        breadth, [&](const specified::LengthPercentage<NonNegative> &length) -> GridTrackBreadth
        { return computed::GridTrackBreadthLength {css::ToComputed(length, context)}; },
        [&](const specified::Flex<NonNegative> &flex) -> GridTrackBreadth
        { return css::ToComputed(flex, context); },
        [](specified::PrimitiveKeyword auto keyword) -> GridTrackBreadth { return keyword; });
    };
    return krys::SwitchOn(
      value, [&](const specified::GridTrackBreadth &breadth) -> GridTrackSize { return toBreadth(breadth); },
      [&](const specified::GridTrackMinMax &minMax) -> GridTrackSize
      {
        return GridTrackSize::MinMax {.Parameters = {
                                        .Min = toBreadth(GetPart<0>(minMax.Parameters)),
                                        .Max = toBreadth(GetPart<1>(minMax.Parameters)),
                                      }};
      },
      [&](const specified::GridTrackFitContent &fitContent) -> GridTrackSize
      {
        return GridTrackSize::FitContent {.Parameters = computed::GridTrackFitContentLength {
                                            css::ToComputed(fitContent.Parameters, context)}};
      });
  }

  computed::GridTrackSize Blend<computed::GridTrackSize>::operator()(const computed::GridTrackSize &from,
                                                                     const computed::GridTrackSize &to,
                                                                     const BlendingContext &context) noexcept
  {
    if (from.GetType() != to.GetType())
    {
      return context.Progress < 0.5 ? from : to;
    }

    switch (from.GetType())
    {
      case computed::GridTrackSize::Type::Breadth:
        return css::Blend(from.MinTrackBreadth(), to.MinTrackBreadth(), context);

      case computed::GridTrackSize::Type::FitContent:
        return computed::GridTrackSize::FitContent {
          .Parameters = css::Blend(from.FitContentTrackLength(), to.FitContentTrackLength(), context),
        };

      case computed::GridTrackSize::Type::MinMax:
        return computed::GridTrackSize::MinMax {
          .Parameters = {
            .Min = css::Blend(from.MinTrackBreadth(), to.MinTrackBreadth(), context),
            .Max = css::Blend(from.MaxTrackBreadth(), to.MaxTrackBreadth(), context),
          }};
    }

    krys_unreachable();
  }
}
