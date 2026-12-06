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

#include "Krystal.Web/Css/Modules/TextDecoration/Computed/TextUnderlinePosition.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextUnderlinePosition.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  css::computed::TextUnderlinePosition
    CSSValueConversion<css::computed::TextUnderlinePosition>::operator()(BuilderState &state,
                                                                         const css::Value &value) noexcept
  {
    using css::computed::TextUnderlinePositionValue;
    const auto *typed =
      RequiredDowncast<css::TypedValue<css::specified::TextUnderlinePosition>>(state, value);
    if (!typed)
    {
      return css::keywords::Auto {};
    }
    return krys::SwitchOn(
      typed->Get().Value,
      [](css::keywords::Auto) -> css::computed::TextUnderlinePosition { return css::keywords::Auto {}; },
      [](const css::specified::TextUnderlinePositionKeywords &combination)
        -> css::computed::TextUnderlinePosition
      {
        css::computed::TextUnderlinePositionValueEnumSet result;
        if (combination.Vertical)
        {
          result.Value.Add(krys::SwitchOn(
            *combination.Vertical, [](css::keywords::Under) { return TextUnderlinePositionValue::Under; },
            [](css::keywords::FromFont) { return TextUnderlinePositionValue::FromFont; }));
        }
        if (combination.Side)
        {
          result.Value.Add(krys::SwitchOn(
            *combination.Side, [](css::keywords::Left) { return TextUnderlinePositionValue::Left; },
            [](css::keywords::Right) { return TextUnderlinePositionValue::Right; }));
        }
        return krys::move(result);
      });
  }

  Ref<css::Value> CSSValueCreation<css::computed::TextUnderlinePosition>::operator()(
    css::ValuePool &, const RenderStyle &, const css::computed::TextUnderlinePosition &value) noexcept
  {
    using css::computed::TextUnderlinePositionValue;
    using css::specified::TextUnderlinePosition;
    if (value.IsAuto())
    {
      return css::TypedValue<TextUnderlinePosition>::Create(TextUnderlinePosition {css::keywords::Auto {}});
    }

    css::specified::TextUnderlinePositionKeywords combination;
    if (value.Contains(TextUnderlinePositionValue::Under))
    {
      combination.Vertical = css::keywords::Under {};
    }
    else if (value.Contains(TextUnderlinePositionValue::FromFont))
    {
      combination.Vertical = css::keywords::FromFont {};
    }
    if (value.Contains(TextUnderlinePositionValue::Left))
    {
      combination.Side = css::keywords::Left {};
    }
    else if (value.Contains(TextUnderlinePositionValue::Right))
    {
      combination.Side = css::keywords::Right {};
    }
    return css::TypedValue<TextUnderlinePosition>::Create(TextUnderlinePosition {krys::move(combination)});
  }
}
