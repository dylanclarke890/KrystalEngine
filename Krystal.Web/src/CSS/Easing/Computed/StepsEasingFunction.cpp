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

#include "Krystal.Web/CSS/Easing/Computed/StepsEasingFunction.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css
{
  KRYS_NODISCARD static StepPosition ToStepPosition(keywords::JumpStart) noexcept
  {
    return StepPosition::JumpStart;
  }

  KRYS_NODISCARD static StepPosition ToStepPosition(keywords::JumpEnd) noexcept
  {
    return StepPosition::JumpEnd;
  }

  KRYS_NODISCARD static StepPosition ToStepPosition(keywords::JumpBoth) noexcept
  {
    return StepPosition::JumpBoth;
  }

  KRYS_NODISCARD static StepPosition ToStepPosition(keywords::Start) noexcept
  {
    return StepPosition::Start;
  }

  KRYS_NODISCARD static StepPosition ToStepPosition(keywords::End) noexcept
  {
    return StepPosition::End;
  }

  KRYS_NODISCARD static StepPosition ToStepPosition(keywords::JumpNone) noexcept
  {
    return StepPosition::JumpNone;
  }

  TimingFunction CreateTimingFunction(const ComputationContext &context,
                                      const specified::StepsEasingFunction &function) noexcept
  {
    return krys::SwitchOn(function->Value,
                          [&](const auto &value) -> TimingFunction
                          {
                            return StepsTimingFunction {ToComputed(value.Steps, context).Value,
                                                        ToStepPosition(value.Keyword)};
                          });
  }

  TimingFunction CreateTimingFunctionDeprecated(const specified::StepsEasingFunction &function) noexcept
  {
    if (!CollectDependencies(function).CanResolveDependenciesWithConversionData({}))
    {
      return StepsTimingFunction {};
    }

    return krys::SwitchOn(function->Value,
                          [&](const auto &value) -> TimingFunction
                          {
                            return StepsTimingFunction {
                              ToComputed(value.Steps, NoConversionDataRequiredTag {}).Value,
                              ToStepPosition(value.Keyword)};
                          });
  }
}
