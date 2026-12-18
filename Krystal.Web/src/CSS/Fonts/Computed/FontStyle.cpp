/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/CSS/Fonts/Computed/FontStyle.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Fonts/FontsParsing.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/FontStyle.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::traits
{
  computed::FontStyle ToComputed<computed::FontStyle>::operator()(const specified::FontStyle &value,
                                                                  const ComputationContext &context) noexcept
  {
    return krys::SwitchOn(
      value, [&](const specified::FontObliqueWithAngle &oblique) -> computed::FontStyle
      { return css::ToComputed(GetPart<1>(oblique), context); },
      [](specified::PrimitiveKeyword auto keyword) -> computed::FontStyle { return keyword; });
  }

  bool Blend<computed::FontStyle>::CanBlend(const computed::FontStyle &a,
                                            const computed::FontStyle &b) noexcept
  {
    return a.PlatformAxis() == FontStyleAxis::slnt && b.PlatformAxis() == FontStyleAxis::slnt;
  }

  computed::FontStyle Blend<computed::FontStyle>::operator()(const computed::FontStyle &a,
                                                             const computed::FontStyle &b,
                                                             const BlendingContext &context) noexcept
  {
    if (!a.PlatformSlope() && !b.PlatformSlope())
    {
      return keywords::Normal {};
    }

    return css::Blend(a.GetAngle().value_or(computed::FontStyle::Angle {0}),
                      b.GetAngle().value_or(computed::FontStyle::Angle {0}), context);
  }
}
