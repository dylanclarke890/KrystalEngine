/*
 * Copyright (C) 2025 Igalia, S.L. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS BE LIABLE FOR
 * ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/MathML/Computed/MathDepth.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/MathML/Specified/MathDepth.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Values/SpecifiedFrom.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::MathDepth
    CSSValueConversion<css::computed::MathDepth>::operator()(BuilderState &state,
                                                             const css::Value &value) noexcept
  {
    auto specified = css::SpecifiedFrom<css::specified::MathDepth>(value);
    if (!specified)
    {
      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return {state.ParentStyle().MathDepth().Value};
    }

    auto parentDepth = state.ParentStyle().MathDepth().Value;
    return krys::SwitchOn(
      *specified, [&](css::keywords::AutoAdd) -> css::computed::MathDepth
      { return {parentDepth + (state.ParentStyle().MathStyle() == css::computed::MathStyle::Compact)}; },
      [&](const css::specified::Integer<> &depth) -> css::computed::MathDepth
      { return {ConvertToStyle(depth, state).Value}; },
      [&](const css::FunctionNotation<css::ValueId::Add, css::specified::Integer<>> &add)
        -> css::computed::MathDepth { return {parentDepth + ConvertToStyle(*add, state).Value}; });
  }
}
