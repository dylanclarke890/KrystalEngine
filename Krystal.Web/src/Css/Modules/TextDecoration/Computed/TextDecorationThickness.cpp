/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 * Copyright (C) 2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Modules/TextDecoration/Computed/TextDecorationThickness.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextDecorationThickness.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/SpecifiedFrom.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Graphics/Fonts/FontMetrics.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  constexpr static float textDecorationBaseFontSize = 16;

  // MARK: - Conversion
  css::computed::TextDecorationThickness
    CSSValueConversion<css::computed::TextDecorationThickness>::operator()(BuilderState &state,
                                                                           const css::Value &value) noexcept
  {
    auto specified = css::SpecifiedFrom<css::specified::TextDecorationThickness>(value);
    if (!specified)
    {
      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return css::keywords::Auto {};
    }

    return krys::SwitchOn(*specified,
                          [&](const auto &value) -> css::computed::TextDecorationThickness
                          {
                            if constexpr (css::specified::PrimitiveKeyword<remove_cvref_t<decltype(value)>>)
                            {
                              return value;
                            }
                            else
                            {
                              return css::computed::TextDecorationThicknessLength {ConvertToStyle(
                                css::specified::LengthPercentage<css::AllUnzoomed> {value}, state)};
                            }
                          });
  }

  // MARK: - Blending
  bool Blending<css::computed::TextDecorationThickness>::CanBlend(
    const css::computed::TextDecorationThickness &a, const css::computed::TextDecorationThickness &b,
    const RenderStyle &aStyle, const RenderStyle &bStyle) noexcept
  {
    if (a.IsAuto() || b.IsAuto())
    {
      return false;
    }
    return a.Resolve(aStyle) != b.Resolve(bStyle);
  }

  css::computed::TextDecorationThickness Blending<css::computed::TextDecorationThickness>::Blend(
    const css::computed::TextDecorationThickness &a, const css::computed::TextDecorationThickness &b,
    const RenderStyle &aStyle, const RenderStyle &bStyle, const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1.0);
      return context.Progress ? b : a;
    }

    return css::computed::TextDecorationThicknessLength {css::computed::TextDecorationThicknessLength::Fixed {
      web::Blend(a.Resolve(aStyle), b.Resolve(bStyle), context)}};
  }
}

namespace krys::web::css::computed
{
  float TextDecorationThickness::Resolve(const RenderStyle &style) const noexcept
  {
    return krys::SwitchOn(
      _value, [&](const css::keywords::Auto &)
      { return style.ComputedFontSize() / style::textDecorationBaseFontSize; },
      [&](const css::keywords::FromFont &)
      { return style.MetricsOfPrimaryFont().UnderlineThickness.value_or(0); },
      [&](const TextDecorationThicknessLength &length)
      { return style::Evaluate<float>(length, style.ComputedFontSize(), style.UsedZoomForLength()); });
  }
}
