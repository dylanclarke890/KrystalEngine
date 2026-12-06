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

#include "Krystal.Web/Css/Modules/FilterEffects/Computed/GrayscaleFunction.hpp"

#include "Krystal.Paint/FilterFunction.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/FilterFunctionDescriptor.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Specified/GrayscaleFunction.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesEvaluation.hpp"

namespace krys::web::style
{
  KRYS_NODISCARD css::specified::Grayscale ToCSSGrayscale(const krys::FilterFunction &function,
                                                          const RenderStyle &style) noexcept
  {
    return {css::specified::Grayscale::Parameter {
      ConvertToCSS(css::computed::Number<css::ClosedUnitRangeClampUpper> {function.Amount}, style)}};
  }

  KRYS_NODISCARD css::computed::FilterValue CreateFilterValue(const css::specified::Grayscale &filter,
                                                              const BuilderState &state) noexcept
  {
    double value;
    if (auto parameter = filter.Value)
    {
      value = Evaluate<double>(ConvertToStyle(*parameter, state));
    }
    else
    {
      value = css::FilterFunctionDefaultValue<css::specified::GrayscaleFunction::Name>().Value;
    }

    return krys::FilterFunction::ColourFunction(
      css::FilterFunctionOperationType<css::specified::GrayscaleFunction::Name>(), value);
  }
}
