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
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Sizing/Computed/AspectRatio.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"

#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Sizing/Specified/AspectRatio.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css
{
  computed::AspectRatio
    ToComputed<computed::AspectRatio>::operator()(const specified::AspectRatio &aspectRatio,
                                                  const style::BuilderState &state) noexcept
  {
    if (!aspectRatio.Ratio)
    {
      return keywords::Auto {};
    }
    auto ratio = ConvertToComputed<computed::Ratio>(*aspectRatio.Ratio, state);
    if (aspectRatio.Auto)
    {
      return {keywords::Auto {}, ratio};
    }
    return ratio;
  }

  bool Blending<computed::AspectRatio>::CanBlend(const computed::AspectRatio &a,
                                                 const computed::AspectRatio &b) noexcept
  {
    return (a.IsRatio() && b.IsRatio()) || (a.IsAutoAndRatio() && b.IsAutoAndRatio());
  }

  computed::AspectRatio Blending<computed::AspectRatio>::Blend(const computed::AspectRatio &a,
                                                               const computed::AspectRatio &b,
                                                               const css::lerp::Context &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1);
      return context.Progress ? b : a;
    }

    krys_debug_assert(a._type == b._type);
    auto blendedRatio = web::Blend(std::log(context.FromStyle.LogicalAspectRatio()),
                                   std::log(context.ToStyle.LogicalAspectRatio()), context);
    return computed::AspectRatio {
      a._type, computed::Ratio {.Numerator = {std::exp(blendedRatio)}, .Denominator = {1}}};
  }
}
