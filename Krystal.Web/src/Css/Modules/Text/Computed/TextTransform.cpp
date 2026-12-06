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

#include "Krystal.Web/Css/Modules/Text/Computed/TextTransform.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Text/Specified/TextTransform.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  css::computed::TextTransform
    CSSValueConversion<css::computed::TextTransform>::operator()(BuilderState &state,
                                                                 const css::Value &value) noexcept
  {
    using css::computed::TextTransformValue;
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::TextTransform>>(state, value);
    if (!typed)
    {
      return css::keywords::None {};
    }
    return krys::SwitchOn(
      typed->Get().Value,
      [](css::keywords::None) -> css::computed::TextTransform { return css::keywords::None {}; },
      [](css::keywords::MathAuto) -> css::computed::TextTransform { return {TextTransformValue::MathAuto}; },
      [](const css::specified::TextTransformKeywords &combination) -> css::computed::TextTransform
      {
        css::computed::TextTransformValueEnumSet result;
        if (combination.Case)
        {
          result.Value.Add(krys::SwitchOn(
            *combination.Case, [](css::keywords::Capitalize) { return TextTransformValue::Capitalize; },
            [](css::keywords::Uppercase) { return TextTransformValue::Uppercase; },
            [](css::keywords::Lowercase) { return TextTransformValue::Lowercase; }));
        }
        if (combination.FullWidth)
        {
          result.Value.Add(TextTransformValue::FullWidth);
        }
        if (combination.FullSizeKana)
        {
          result.Value.Add(TextTransformValue::FullSizeKana);
        }
        return krys::move(result);
      });
  }

  Ref<css::Value> CSSValueCreation<css::computed::TextTransform>::operator()(
    css::ValuePool &, const RenderStyle &, const css::computed::TextTransform &value) noexcept
  {
    using css::computed::TextTransformValue;
    using css::specified::TextTransform;
    if (value.IsNone())
    {
      return css::TypedValue<TextTransform>::Create(TextTransform {css::keywords::None {}});
    }
    if (value.Contains(TextTransformValue::MathAuto))
    {
      return css::TypedValue<TextTransform>::Create(TextTransform {css::keywords::MathAuto {}});
    }

    css::specified::TextTransformKeywords combination;
    if (value.Contains(TextTransformValue::Capitalize))
    {
      combination.Case = css::keywords::Capitalize {};
    }
    else if (value.Contains(TextTransformValue::Uppercase))
    {
      combination.Case = css::keywords::Uppercase {};
    }
    else if (value.Contains(TextTransformValue::Lowercase))
    {
      combination.Case = css::keywords::Lowercase {};
    }
    if (value.Contains(TextTransformValue::FullWidth))
    {
      combination.FullWidth = css::keywords::FullWidth {};
    }
    if (value.Contains(TextTransformValue::FullSizeKana))
    {
      combination.FullSizeKana = css::keywords::FullSizeKana {};
    }
    return css::TypedValue<TextTransform>::Create(TextTransform {krys::move(combination)});
  }
}
