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
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/FunctionValue.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  using namespace css::literals;

  // MARK: - Conversion
  css::computed::GridTrackSize
    CSSValueConversion<css::computed::GridTrackSize>::operator()(BuilderState &state,
                                                                 const css::Value &value) noexcept
  {
    if (auto *primitiveValue = DynamicDowncast<css::PrimitiveValue>(value))
    {
      return ConvertCSSValueToStyle<css::computed::GridTrackSize::Breadth>(state, *primitiveValue);
    }

    auto function = RequiredListDowncast<css::FunctionValue, css::PrimitiveValue>(state, value);
    if (!function)
    {
      return css::computed::GridTrackSize::Breadth {0_css_px};
    }

    if (function->size() == 1)
    {
      return css::computed::GridTrackSize::FitContent {
        .Parameters = ConvertCSSValueToStyle<css::computed::GridTrackFitContentLength>(state, (*function)[0]),
      };
    }

    return css::computed::GridTrackSize::MinMax {
      .Parameters = {
        .Min = ConvertCSSValueToStyle<css::computed::GridTrackBreadth>(state, (*function)[0]),
        .Max = ConvertCSSValueToStyle<css::computed::GridTrackBreadth>(state, (*function)[1]),
      }};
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
