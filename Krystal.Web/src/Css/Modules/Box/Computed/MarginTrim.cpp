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

#include "Krystal.Web/Css/Modules/Box/Computed/MarginTrim.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  css::computed::MarginTrim
    CSSValueConversion<css::computed::MarginTrim>::operator()(BuilderState &state,
                                                              const css::Value &value) noexcept
  {
    // See if value is "block" or "inline" before trying to parse a list
    if (auto *primitiveValue = DynamicDowncast<css::PrimitiveValue>(value))
    {
      switch (primitiveValue->ValueId())
      {
        case css::ValueId::Block:
          return {css::computed::MarginTrimSide::BlockStart, css::computed::MarginTrimSide::BlockEnd};
        case css::ValueId::Inline:
          return {css::computed::MarginTrimSide::InlineStart, css::computed::MarginTrimSide::InlineEnd};
        case css::ValueId::BlockStart:  return {css::computed::MarginTrimSide::BlockStart};
        case css::ValueId::BlockEnd:    return {css::computed::MarginTrimSide::BlockEnd};
        case css::ValueId::InlineStart: return {css::computed::MarginTrimSide::InlineStart};
        case css::ValueId::InlineEnd:   return {css::computed::MarginTrimSide::InlineEnd};
        default:                        state.SetCurrentPropertyInvalidAtComputedValueTime(); return css::keywords::None {};
      }
    }

    auto list = RequiredListDowncast<css::ValueList, css::PrimitiveValue>(state, value);
    if (!list)
    {
      return css::keywords::None {};
    }

    css::computed::MarginTrimSideEnumSet result;
    for (const auto &item : *list)
    {
      switch (item.ValueId())
      {
        case css::ValueId::Block:
          result.Value.Add(
            {css::computed::MarginTrimSide::BlockStart, css::computed::MarginTrimSide::BlockEnd});
          break;
        case css::ValueId::Inline:
          result.Value.Add(
            {css::computed::MarginTrimSide::InlineStart, css::computed::MarginTrimSide::InlineEnd});
          break;
        case css::ValueId::BlockStart:  result.Value.Add(css::computed::MarginTrimSide::BlockStart); break;
        case css::ValueId::BlockEnd:    result.Value.Add(css::computed::MarginTrimSide::BlockEnd); break;
        case css::ValueId::InlineStart: result.Value.Add(css::computed::MarginTrimSide::InlineStart); break;
        case css::ValueId::InlineEnd:   result.Value.Add(css::computed::MarginTrimSide::InlineEnd); break;
        default:                        state.SetCurrentPropertyInvalidAtComputedValueTime(); return css::keywords::None {};
      }
    }
    return result;
  }
}
