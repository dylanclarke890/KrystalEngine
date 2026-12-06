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

#include "Krystal.Web/Css/Modules/Text/Computed/HangingPunctuation.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Text/Specified/HangingPunctuation.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  css::computed::HangingPunctuation
    CSSValueConversion<css::computed::HangingPunctuation>::operator()(BuilderState &state,
                                                                      const css::Value &value) noexcept
  {
    using css::computed::HangingPunctuationValue;
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::HangingPunctuation>>(state, value);
    if (!typed)
    {
      return css::keywords::None {};
    }
    return krys::SwitchOn(
      typed->Get().Value,
      [](css::keywords::None) -> css::computed::HangingPunctuation { return css::keywords::None {}; },
      [](const css::specified::HangingPunctuationKeywords &combination) -> css::computed::HangingPunctuation
      {
        css::computed::HangingPunctuationValueEnumSet result;
        if (combination.First)
        {
          result.Value.Add(HangingPunctuationValue::First);
        }
        if (combination.End)
        {
          result.Value.Add(krys::SwitchOn(
            *combination.End, [](css::keywords::ForceEnd) { return HangingPunctuationValue::ForceEnd; },
            [](css::keywords::AllowEnd) { return HangingPunctuationValue::AllowEnd; }));
        }
        if (combination.Last)
        {
          result.Value.Add(HangingPunctuationValue::Last);
        }
        return krys::move(result);
      });
  }

  Ref<css::Value> CSSValueCreation<css::computed::HangingPunctuation>::operator()(
    css::ValuePool &, const RenderStyle &, const css::computed::HangingPunctuation &value) noexcept
  {
    using css::computed::HangingPunctuationValue;
    using css::specified::HangingPunctuation;
    if (value.IsNone())
    {
      return css::TypedValue<HangingPunctuation>::Create(HangingPunctuation {css::keywords::None {}});
    }

    css::specified::HangingPunctuationKeywords combination;
    if (value.Contains(HangingPunctuationValue::First))
    {
      combination.First = css::keywords::First {};
    }
    if (value.Contains(HangingPunctuationValue::ForceEnd))
    {
      combination.End = css::keywords::ForceEnd {};
    }
    else if (value.Contains(HangingPunctuationValue::AllowEnd))
    {
      combination.End = css::keywords::AllowEnd {};
    }
    if (value.Contains(HangingPunctuationValue::Last))
    {
      combination.Last = css::keywords::Last {};
    }
    return css::TypedValue<HangingPunctuation>::Create(HangingPunctuation {krys::move(combination)});
  }
}
