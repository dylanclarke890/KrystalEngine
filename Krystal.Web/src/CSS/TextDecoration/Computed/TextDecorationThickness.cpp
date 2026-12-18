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

#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationThickness.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/TextDecoration/Specified/TextDecorationThickness.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Graphics/Fonts/FontMetrics.hpp"

namespace krys::web::css
{
  constexpr static float textDecorationBaseFontSize = 16;
}

namespace krys::web::css::computed
{
  float TextDecorationThickness::Resolve(const ComputedStyle &style) const noexcept
  {
    return krys::SwitchOn(
      _value,
      [&](const keywords::Auto &) { return style.ComputedFontSize() / css::textDecorationBaseFontSize; },
      [&](const keywords::FromFont &) { return style.MetricsOfPrimaryFont().UnderlineThickness.value_or(0); },
      [&](const TextDecorationThicknessLength &length)
      { return css::ToUsed<float>(length, style.ComputedFontSize(), style.UsedZoomForLength()); });
  }
}

namespace krys::web::css::traits
{
  computed::TextDecorationThickness
    ToComputed<computed::TextDecorationThickness>::operator()(const specified::TextDecorationThickness &value,
                                                              const ComputationContext &context) noexcept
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
                                css::ToComputed(specified::LengthPercentage<All> {value}, context)};
                            }
                          });
  }

  bool Blend<computed::TextDecorationThickness>::CanBlend(const computed::TextDecorationThickness &a,
                                                          const computed::TextDecorationThickness &b,
                                                          const lerp::Context &context) noexcept
  {
    if (a.IsAuto() || b.IsAuto())
    {
      return false;
    }
    return a.Resolve(context.FromStyle) != b.Resolve(context.ToStyle);
  }

  computed::TextDecorationThickness
    Blend<computed::TextDecorationThickness>::operator()(const computed::TextDecorationThickness &a,
                                                         const computed::TextDecorationThickness &b,
                                                         const lerp::Context &context) noexcept
  {
    return computed::TextDecorationThicknessLength {computed::TextDecorationThicknessLength::Fixed {
      web::Blend(a.Resolve(context.FromStyle), b.Resolve(context.ToStyle), context)}};
  }
}
