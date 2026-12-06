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

#include "Krystal.Web/Css/Modules/Speech/Computed/SpeakAs.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  css::computed::SpeakAs
    CSSValueConversion<css::computed::SpeakAs>::operator()(BuilderState &state,
                                                           const css::Value &value) noexcept
  {
    if (auto *primitiveValue = DynamicDowncast<css::PrimitiveValue>(value))
    {
      switch (primitiveValue->ValueId())
      {
        case css::ValueId::None:
        case css::ValueId::Normal:             return css::keywords::Normal {};
        case css::ValueId::SpellOut:           return {css::computed::SpeakAsValue::SpellOut};
        case css::ValueId::Digits:             return {css::computed::SpeakAsValue::Digits};
        case css::ValueId::LiteralPunctuation: return {css::computed::SpeakAsValue::LiteralPunctuation};
        case css::ValueId::NoPunctuation:      return {css::computed::SpeakAsValue::NoPunctuation};
        default:                               state.SetCurrentPropertyInvalidAtComputedValueTime(); return css::keywords::Normal {};
      }
    }

    auto list = RequiredListDowncast<css::ValueList, css::PrimitiveValue>(state, value);
    if (!list)
    {
      return css::keywords::Normal {};
    }

    css::computed::SpeakAsValueEnumSet result;
    for (const auto &item : *list)
    {
      switch (item.ValueId())
      {
        case css::ValueId::SpellOut: result.Value.Add(css::computed::SpeakAsValue::SpellOut); break;
        case css::ValueId::Digits:   result.Value.Add(css::computed::SpeakAsValue::Digits); break;
        case css::ValueId::LiteralPunctuation:
          if (result.contains(css::computed::SpeakAsValue::NoPunctuation))
          {
            state.SetCurrentPropertyInvalidAtComputedValueTime();
            return css::keywords::Normal {};
          }
          result.Value.Add(css::computed::SpeakAsValue::LiteralPunctuation);
          break;
        case css::ValueId::NoPunctuation:
          if (result.contains(css::computed::SpeakAsValue::LiteralPunctuation))
          {
            state.SetCurrentPropertyInvalidAtComputedValueTime();
            return css::keywords::Normal {};
          }
          result.Value.Add(css::computed::SpeakAsValue::NoPunctuation);
          break;
        default: state.SetCurrentPropertyInvalidAtComputedValueTime(); return css::keywords::Normal {};
      }
    }
    return result;
  }
}
