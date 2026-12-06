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
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::MathDepth
    CSSValueConversion<css::computed::MathDepth>::operator()(BuilderState &state,
                                                             const css::Value &value) noexcept
  {
    if (value.ValueId() == css::ValueId::AutoAdd)
    {
      return {state.ParentStyle().MathDepth().Value
              + (state.ParentStyle().MathStyle() == css::computed::MathStyle::Compact)};
    }
    if (auto *function = DynamicDowncast<css::FunctionValue>(value);
        function && function->Name() == css::ValueId::Add)
    {
      if (auto addFunction = RequiredListDowncast<css::FunctionValue, css::PrimitiveValue>(state, value))
      {
        const auto &first = (*addFunction)[0];
        auto addend = ConvertCSSValueToStyle<css::computed::MathDepth::Base>(state, first);
        return {state.ParentStyle().MathDepth().Value + addend.Value};
      }
    }
    return {ConvertCSSValueToStyle<css::computed::MathDepth::Base>(state, value).Value};
  }
}
