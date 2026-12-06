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

#include "Krystal.Web/Css/Modules/Text/Computed/TextAutospace.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Text/Specified/TextAutospace.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::TextAutospace
    CSSValueConversion<css::computed::TextAutospace>::operator()(BuilderState &state,
                                                                 const css::Value &value) noexcept
  {
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::TextAutospace>>(state, value);
    if (!typed)
    {
      return css::keywords::NoAutospace {};
    }
    return krys::SwitchOn(
      typed->Get().Value,
      [](const css::specified::TextAutospaceKeywords &combination) -> css::computed::TextAutospace
      {
        if (combination.IdeographAlpha && combination.IdeographNumeric)
        {
          return {css::keywords::IdeographAlpha {}, css::keywords::IdeographNumeric {}};
        }
        if (combination.IdeographAlpha)
        {
          return css::keywords::IdeographAlpha {};
        }
        return css::keywords::IdeographNumeric {};
      },
      [](auto keyword) -> css::computed::TextAutospace { return keyword; });
  }

  Ref<css::Value> CSSValueCreation<css::computed::TextAutospace>::operator()(
    css::ValuePool &, const RenderStyle &, const css::computed::TextAutospace &value) noexcept
  {
    using css::specified::TextAutospace;
    if (value.IsNormal())
    {
      return css::TypedValue<TextAutospace>::Create(TextAutospace {css::keywords::Normal {}});
    }
    if (value.IsAuto())
    {
      return css::TypedValue<TextAutospace>::Create(TextAutospace {css::keywords::Auto {}});
    }
    if (value.IsNoAutospace())
    {
      return css::TypedValue<TextAutospace>::Create(TextAutospace {css::keywords::NoAutospace {}});
    }

    css::specified::TextAutospaceKeywords combination;
    if (value.HasIdeographAlpha())
    {
      combination.IdeographAlpha = css::keywords::IdeographAlpha {};
    }
    if (value.HasIdeographNumeric())
    {
      combination.IdeographNumeric = css::keywords::IdeographNumeric {};
    }
    return css::TypedValue<TextAutospace>::Create(TextAutospace {krys::move(combination)});
  }
}
