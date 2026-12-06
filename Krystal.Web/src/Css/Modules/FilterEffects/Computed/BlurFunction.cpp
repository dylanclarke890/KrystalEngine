/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Modules/FilterEffects/Computed/BlurFunction.hpp"

#include "Krystal.Paint/FilterFunction.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/FilterFunctionDescriptor.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Specified/BlurFunction.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"

namespace krys::web::style
{
  KRYS_NODISCARD css::specified::Blur ToCSSBlur(const krys::FilterFunction &function,
                                                const RenderStyle &style) noexcept
  {
    return {css::specified::Blur::Parameter {
      ConvertToCSS(css::computed::Length<css::NonNegative> {static_cast<float>(function.Amount)}, style)}};
  }

  KRYS_NODISCARD css::computed::FilterValue CreateFilterValue(const css::specified::Blur &filter,
                                                              const BuilderState &state) noexcept
  {
    float stdDeviation = 0;
    if (auto parameter = filter.Value)
    {
      stdDeviation = ConvertToStyle(*parameter, state).ResolveZoom(style::ZoomNeeded {});
    }
    else
    {
      stdDeviation =
        static_cast<float>(css::FilterFunctionDefaultValue<css::specified::BlurFunction::Name>().Value);
    }

    return krys::FilterFunction::Blur(stdDeviation);
  }
}
