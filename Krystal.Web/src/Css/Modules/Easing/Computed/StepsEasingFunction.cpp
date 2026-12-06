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

#include "Krystal.Web/Css/Modules/Easing/Computed/StepsEasingFunction.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"

namespace krys::web::style
{
  css::specified::StepsEasingFunction ToCSSStepsEasingFunction(const StepsTimingFunction &function,
                                                               const RenderStyle &) noexcept
  {
    switch (function.Position)
    {
      case StepPosition::JumpStart:
        return {{css::specified::StepsEasingParameters::JumpStart {{function.Steps}}}};
      case StepPosition::JumpEnd:
        return {{css::specified::StepsEasingParameters::JumpEnd {{function.Steps}}}};
      case StepPosition::JumpNone:
        return {{css::specified::StepsEasingParameters::JumpNone {{function.Steps}}}};
      case StepPosition::JumpBoth:
        return {{css::specified::StepsEasingParameters::JumpBoth {{function.Steps}}}};
      case StepPosition::Start: return {{css::specified::StepsEasingParameters::Start {{function.Steps}}}};
      case StepPosition::End:   return {{css::specified::StepsEasingParameters::End {{function.Steps}}}};
    }
    krys_unreachable();
  }

  KRYS_NODISCARD static StepPosition ToStepPosition(css::keywords::JumpStart) noexcept
  {
    return StepPosition::JumpStart;
  }

  KRYS_NODISCARD static StepPosition ToStepPosition(css::keywords::JumpEnd) noexcept
  {
    return StepPosition::JumpEnd;
  }

  KRYS_NODISCARD static StepPosition ToStepPosition(css::keywords::JumpBoth) noexcept
  {
    return StepPosition::JumpBoth;
  }

  KRYS_NODISCARD static StepPosition ToStepPosition(css::keywords::Start) noexcept
  {
    return StepPosition::Start;
  }

  KRYS_NODISCARD static StepPosition ToStepPosition(css::keywords::End) noexcept
  {
    return StepPosition::End;
  }

  KRYS_NODISCARD static StepPosition ToStepPosition(css::keywords::JumpNone) noexcept
  {
    return StepPosition::JumpNone;
  }

  TimingFunction CreateTimingFunction(const BuilderState &state,
                                      const css::specified::StepsEasingFunction &function) noexcept
  {
    return krys::SwitchOn(function->Value,
                          [&](const auto &value) -> TimingFunction
                          {
                            return StepsTimingFunction {ConvertToStyle(value.Steps, state).Value,
                                                        ToStepPosition(value.Keyword)};
                          });
  }

  TimingFunction CreateTimingFunctionDeprecated(const css::specified::StepsEasingFunction &function) noexcept
  {
    if (!css::CollectComputedStyleDependencies(function).CanResolveDependenciesWithConversionData({}))
    {
      return StepsTimingFunction {};
    }

    return krys::SwitchOn(function->Value,
                          [&](const auto &value) -> TimingFunction
                          {
                            return StepsTimingFunction {
                              ConvertToStyleNoConversionDataRequired(value.Steps).Value,
                              ToStepPosition(value.Keyword)};
                          });
  }
}
