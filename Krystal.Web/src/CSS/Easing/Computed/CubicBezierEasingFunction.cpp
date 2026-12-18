/*
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/CSS/Easing/Computed/CubicBezierEasingFunction.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css
{
  TimingFunction CreateTimingFunction(const ComputationContext &context,
                                      const specified::CubicBezierEasingFunction &function) noexcept
  {
    const auto &points = **function;
    return CubicBezierTimingFunction {
      ToComputed(points.First()->X(), context).Value, ToComputed(points.First()->Y(), context).Value,
      ToComputed(points.Second()->X(), context).Value, ToComputed(points.Second()->Y(), context).Value};
  }

  TimingFunction CreateTimingFunctionDeprecated(const specified::CubicBezierEasingFunction &function) noexcept
  {
    if (!CollectDependencies(function).CanResolveDependenciesWithConversionData({}))
    {
      return CubicBezierTimingFunction::Ease();
    }

    const auto &points = **function;
    return CubicBezierTimingFunction {ToComputed(points.First()->X(), NoConversionDataRequiredTag {}).Value,
                                      ToComputed(points.First()->Y(), NoConversionDataRequiredTag {}).Value,
                                      ToComputed(points.Second()->X(), NoConversionDataRequiredTag {}).Value,
                                      ToComputed(points.Second()->Y(), NoConversionDataRequiredTag {}).Value};
  }
}
