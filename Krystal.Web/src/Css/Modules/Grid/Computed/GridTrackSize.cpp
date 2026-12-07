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

#include "Krystal.Web/Css/Modules/Grid/Computed/GridTrackSize.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  using namespace css::literals;

  // MARK: - Conversion

  css::computed::GridTrackSize
    ToStyle<css::specified::GridTrackSize>::operator()(const css::specified::GridTrackSize &value,
                                                       const BuilderState &state) noexcept
  {
    using css::computed::GridTrackBreadth;
    using css::computed::GridTrackSize;
    auto toBreadth = [&](const auto &breadth)
    {
      return krys::SwitchOn(
        breadth, [&](const css::specified::LengthPercentage<css::NonNegative> &length) -> GridTrackBreadth
        { return css::computed::GridTrackBreadthLength {ConvertToStyle(length, state)}; },
        [&](const css::specified::Flex<css::NonNegative> &flex) -> GridTrackBreadth
        { return ConvertToStyle(flex, state); },
        [](css::specified::PrimitiveKeyword auto keyword) -> GridTrackBreadth { return keyword; });
    };
    return krys::SwitchOn(
      value,
      [&](const css::specified::GridTrackBreadth &breadth) -> GridTrackSize { return toBreadth(breadth); },
      [&](const css::specified::GridTrackMinMax &minMax) -> GridTrackSize
      {
        return GridTrackSize::MinMax {.Parameters = {
                                        .Min = toBreadth(get<0>(minMax.Parameters)),
                                        .Max = toBreadth(get<1>(minMax.Parameters)),
                                      }};
      },
      [&](const css::specified::GridTrackFitContent &fitContent) -> GridTrackSize
      {
        return GridTrackSize::FitContent {.Parameters = css::computed::GridTrackFitContentLength {
                                            ConvertToStyle(fitContent.Parameters, state)}};
      });
  }

  css::specified::GridTrackSize
    ToCSS<css::computed::GridTrackSize>::operator()(const css::computed::GridTrackSize &value,
                                                    const RenderStyle &style) noexcept
  {
    auto toBreadth = [&]<typename T>(std::type_identity<T>,
                                     const css::computed::GridTrackBreadth &breadth) -> T
    {
      if (breadth.IsFlex())
      {
        if constexpr (SameType<T, css::specified::GridTrackBreadth>)
        {
          return ConvertToCSS(breadth.GetFlex(), style);
        }
        else
        {
          // A minimum is never flexible.
          krys_debug_assert(false);
          return css::keywords::Auto {};
        }
      }
      const auto &length = breadth.Length();
      if (auto specified = length.TrySpecified())
      {
        return ConvertToCSS(*specified, style);
      }
      if (length.IsMinContent())
      {
        return css::keywords::MinContent {};
      }
      if (length.IsMaxContent())
      {
        return css::keywords::MaxContent {};
      }
      return css::keywords::Auto {};
    };
    using Breadth = std::type_identity<css::specified::GridTrackBreadth>;
    using InflexibleBreadth = std::type_identity<css::specified::GridInflexibleBreadth>;
    return krys::SwitchOn(
      value, [&](const css::computed::GridTrackBreadth &breadth) -> css::specified::GridTrackSize
      { return toBreadth(Breadth {}, breadth); },
      // minmax(auto, <flex>)
      [&](const css::computed::Flex<css::NonNegative> &flex) -> css::specified::GridTrackSize
      { return css::specified::GridTrackBreadth {ConvertToCSS(flex, style)}; },
      [&](const css::computed::GridTrackMinMax &minMax) -> css::specified::GridTrackSize
      {
        return css::specified::GridTrackMinMax {
          .Parameters = {toBreadth(InflexibleBreadth {}, minMax->Min), toBreadth(Breadth {}, minMax->Max)}};
      },
      [&](const css::computed::GridTrackFitContent &fitContent) -> css::specified::GridTrackSize
      {
        return css::specified::GridTrackFitContent {
          .Parameters = ConvertToCSS(*fitContent.Parameters.TrySpecified(), style)};
      });
  }

  // MARK: - Blending
  css::computed::GridTrackSize
    Blending<css::computed::GridTrackSize>::Blend(const css::computed::GridTrackSize &from,
                                                  const css::computed::GridTrackSize &to,
                                                  const BlendingContext &context) noexcept
  {
    if (from.GetType() != to.GetType())
    {
      return context.Progress < 0.5 ? from : to;
    }

    switch (from.GetType())
    {
      case css::computed::GridTrackSize::Type::Breadth:
        return style::Blend(from.MinTrackBreadth(), to.MinTrackBreadth(), context);

      case css::computed::GridTrackSize::Type::FitContent:
        return css::computed::GridTrackSize::FitContent {
          .Parameters = style::Blend(from.FitContentTrackLength(), to.FitContentTrackLength(), context),
        };

      case css::computed::GridTrackSize::Type::MinMax:
        return css::computed::GridTrackSize::MinMax {
          .Parameters = {
            .Min = style::Blend(from.MinTrackBreadth(), to.MinTrackBreadth(), context),
            .Max = style::Blend(from.MaxTrackBreadth(), to.MaxTrackBreadth(), context),
          }};
    }

    krys_unreachable();
  }
}
