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

#include "Krystal.Web/Css/TextDecoration/Computed/TextDecorationThickness.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"

#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/TextDecoration/Specified/TextDecorationThickness.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthWrapperBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthWrapperConversion.hpp"
#include "Krystal.Web/Css/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Graphics/Fonts/FontMetrics.hpp"

namespace krys::web::style
{
  constexpr static float textDecorationBaseFontSize = 16;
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

namespace krys::web::css
{
  computed::TextDecorationThickness
    ToComputed<computed::TextDecorationThickness>::operator()(const specified::TextDecorationThickness &value,
                                                              const style::BuilderState &state) noexcept
  {
    return krys::SwitchOn(value,
                          [&](const auto &value) -> computed::TextDecorationThickness
                          {
                            if constexpr (specified::PrimitiveKeyword<remove_cvref_t<decltype(value)>>)
                            {
                              return value;
                            }
                            else
                            {
                              return computed::TextDecorationThicknessLength {
                                ConvertToComputed(specified::LengthPercentage<AllUnzoomed> {value}, state)};
                            }
                          });
  }

  bool Blending<computed::TextDecorationThickness>::CanBlend(const computed::TextDecorationThickness &a,
                                                             const computed::TextDecorationThickness &b,
                                                             const css::lerp::Context &context) noexcept
  {
    if (a.IsAuto() || b.IsAuto())
    {
      return false;
    }
    return a.Resolve(context.FromStyle) != b.Resolve(context.ToStyle);
  }

  computed::TextDecorationThickness
    Blending<computed::TextDecorationThickness>::Blend(const computed::TextDecorationThickness &a,
                                                       const computed::TextDecorationThickness &b,
                                                       const css::lerp::Context &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1.0);
      return context.Progress ? b : a;
    }

    return computed::TextDecorationThicknessLength {computed::TextDecorationThicknessLength::Fixed {
      web::Blend(a.Resolve(context.FromStyle), b.Resolve(context.ToStyle), context)}};
  }
}
