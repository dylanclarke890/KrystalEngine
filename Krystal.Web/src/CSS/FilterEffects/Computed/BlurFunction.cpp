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

#include "Krystal.Web/CSS/FilterEffects/Computed/BlurFunction.hpp"

#include "Krystal.Paint/FilterFunction.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/CSS/FilterEffects/FilterFunctionDescriptor.hpp"
#include "Krystal.Web/CSS/FilterEffects/Specified/Types/BlurFunction.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"

namespace krys::web::css
{
  KRYS_NODISCARD specified::BlurFunction ToSpecifiedBlur(const krys::FilterFunction &function) noexcept
  {
    return {{specified::Length<NonNegative> {
      ToSpecified(computed::Length<NonNegative> {static_cast<float>(function.Amount)})}}};
  }

  KRYS_NODISCARD computed::FilterValue CreateFilterValue(const specified::BlurFunction &filter,
                                                         const ComputationContext &context) noexcept
  {
    float stdDeviation = 0;
    if (auto parameter = filter.Parameters)
    {
      stdDeviation = ToComputed(*parameter, context).UnresolvedValue();
    }
    else
    {
      stdDeviation =
        static_cast<float>(css::FilterFunctionDefaultValue<specified::BlurFunction::Name>().Value);
    }

    return krys::FilterFunction::Blur(stdDeviation);
  }
}
