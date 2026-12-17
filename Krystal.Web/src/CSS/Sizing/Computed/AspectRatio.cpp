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

#include "Krystal.Web/CSS/Sizing/Computed/AspectRatio.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Sizing/Specified/AspectRatio.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::traits
{
  computed::AspectRatio
    ToComputed<computed::AspectRatio>::operator()(const specified::AspectRatio &aspectRatio,
                                                  const ComputationContext &context) noexcept
  {
    if (!aspectRatio.Get<specified::Ratio>())
    {
      return keywords::Auto {};
    }
    auto ratio = css::ToComputed<computed::Ratio>(*aspectRatio.Get<specified::Ratio>(), context);
    if (aspectRatio.Get<keywords::Auto>())
    {
      return {keywords::Auto {}, ratio};
    }
    return ratio;
  }

  bool Blend<computed::AspectRatio>::CanBlend(const computed::AspectRatio &a,
                                              const computed::AspectRatio &b) noexcept
  {
    return (a.IsRatio() && b.IsRatio()) || (a.IsAutoAndRatio() && b.IsAutoAndRatio());
  }

  computed::AspectRatio
    Blend<computed::AspectRatio>::operator()(const computed::AspectRatio &a,
                                             KRYS_MAYBE_UNUSED const computed::AspectRatio &b,
                                             const lerp::Context &context) noexcept
  {
    krys_debug_assert(a._type == b._type);
    auto blendedRatio = web::Blend(std::log(context.FromStyle.LogicalAspectRatio()),
                                   std::log(context.ToStyle.LogicalAspectRatio()), context);
    return computed::AspectRatio {
      a._type, computed::Ratio {.Numerator = {std::exp(blendedRatio)}, .Denominator = {1}}};
  }
}
