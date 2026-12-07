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

#include "Krystal.Web/Css/Modules/Contain/Computed/Contain.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Contain/Specified/Contain.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  css::computed::Contain
    CSSValueConversion<css::computed::Contain>::operator()(BuilderState &state,
                                                           const css::Value &value) noexcept
  {
    using css::computed::ContainValue;
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::Contain>>(state, value);
    if (!typed)
    {
      return css::keywords::None {};
    }
    return krys::SwitchOn(
      typed->Get().Value,
      [](const css::specified::ContainKeywords &combination) -> css::computed::Contain
      {
        css::computed::ContainValueEnumSet result;
        if (combination.Size)
        {
          result.Value.Add(krys::SwitchOn(
            *combination.Size, [](css::keywords::Size) { return ContainValue::Size; },
            [](css::keywords::InlineSize) { return ContainValue::InlineSize; }));
        }
        if (combination.Layout)
        {
          result.Value.Add(ContainValue::Layout);
        }
        if (combination.Style)
        {
          result.Value.Add(ContainValue::Style);
        }
        if (combination.Paint)
        {
          result.Value.Add(ContainValue::Paint);
        }
        return krys::move(result);
      },
      [](auto keyword) -> css::computed::Contain { return keyword; });
  }
}
