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
#include "Krystal.Web/Css/Modules/Speech/Specified/SpeakAs.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  css::computed::SpeakAs
    CSSValueConversion<css::computed::SpeakAs>::operator()(BuilderState &state,
                                                           const css::Value &value) noexcept
  {
    using css::computed::SpeakAsValue;
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::SpeakAs>>(state, value);
    if (!typed)
    {
      return css::keywords::Normal {};
    }
    return krys::SwitchOn(
      typed->Get().Value,
      [](css::keywords::Normal) -> css::computed::SpeakAs { return css::keywords::Normal {}; },
      [](const css::specified::SpeakAsKeywords &combination) -> css::computed::SpeakAs
      {
        css::computed::SpeakAsValueEnumSet result;
        if (combination.SpellOut)
        {
          result.Value.Add(SpeakAsValue::SpellOut);
        }
        if (combination.Digits)
        {
          result.Value.Add(SpeakAsValue::Digits);
        }
        if (combination.Punctuation)
        {
          result.Value.Add(krys::SwitchOn(
            *combination.Punctuation,
            [](css::keywords::LiteralPunctuation) { return SpeakAsValue::LiteralPunctuation; },
            [](css::keywords::NoPunctuation) { return SpeakAsValue::NoPunctuation; }));
        }
        return krys::move(result);
      });
  }

  Ref<css::Value>
    CSSValueCreation<css::computed::SpeakAs>::operator()(css::ValuePool &, const RenderStyle &,
                                                         const css::computed::SpeakAs &value) noexcept
  {
    using css::computed::SpeakAsValue;
    using css::specified::SpeakAs;
    if (value.IsNormal())
    {
      return css::TypedValue<SpeakAs>::Create(SpeakAs {css::keywords::Normal {}});
    }

    css::specified::SpeakAsKeywords combination;
    if (value.Contains(SpeakAsValue::SpellOut))
    {
      combination.SpellOut = css::keywords::SpellOut {};
    }
    if (value.Contains(SpeakAsValue::Digits))
    {
      combination.Digits = css::keywords::Digits {};
    }
    if (value.Contains(SpeakAsValue::LiteralPunctuation))
    {
      combination.Punctuation = css::keywords::LiteralPunctuation {};
    }
    else if (value.Contains(SpeakAsValue::NoPunctuation))
    {
      combination.Punctuation = css::keywords::NoPunctuation {};
    }
    return css::TypedValue<SpeakAs>::Create(SpeakAs {krys::move(combination)});
  }
}
