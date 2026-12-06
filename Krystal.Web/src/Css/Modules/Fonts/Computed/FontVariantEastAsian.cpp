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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/Fonts/Computed/FontVariantEastAsian.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontVariantEastAsian.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::FontVariantEastAsian
    CSSValueConversion<css::computed::FontVariantEastAsian>::operator()(BuilderState &state,
                                                                        const css::Value &value) noexcept
  {
    using Computed = css::computed::FontVariantEastAsian;
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::FontVariantEastAsian>>(state, value);
    if (!typed)
    {
      return css::keywords::Normal {};
    }
    return krys::SwitchOn(
      typed->Get().Value, [](css::keywords::Normal) -> Computed { return css::keywords::Normal {}; },
      [](const css::specified::FontVariantEastAsianKeywords &eastAsian) -> Computed
      {
        auto variant = FontVariantEastAsianVariant::Normal;
        if (eastAsian.EastAsianVariant)
        {
          variant = krys::SwitchOn(
            *eastAsian.EastAsianVariant,
            [](css::keywords::Jis78) { return FontVariantEastAsianVariant::Jis78; },
            [](css::keywords::Jis83) { return FontVariantEastAsianVariant::Jis83; },
            [](css::keywords::Jis90) { return FontVariantEastAsianVariant::Jis90; },
            [](css::keywords::Jis04) { return FontVariantEastAsianVariant::Jis04; },
            [](css::keywords::Simplified) { return FontVariantEastAsianVariant::Simplified; },
            [](css::keywords::Traditional) { return FontVariantEastAsianVariant::Traditional; });
        }
        auto width = FontVariantEastAsianWidth::Normal;
        if (eastAsian.Width)
        {
          width = eastAsian.Width->index() == 0 ? FontVariantEastAsianWidth::Full
                                                : FontVariantEastAsianWidth::Proportional;
        }
        auto ruby = eastAsian.Ruby ? FontVariantEastAsianRuby::Yes : FontVariantEastAsianRuby::Normal;
        return Computed::Platform {variant, width, ruby};
      });
  }

  Ref<css::Value> CSSValueCreation<css::computed::FontVariantEastAsian>::operator()(
    css::ValuePool &, const RenderStyle &, const css::computed::FontVariantEastAsian &value) noexcept
  {
    using css::specified::FontVariantEastAsian;
    // The computed value's tuple holds the specified keywords' members.
    auto specified = value.SwitchOn(
      [](css::keywords::Normal) -> FontVariantEastAsian { return {css::keywords::Normal {}}; },
      [](const auto &tuple) -> FontVariantEastAsian
      {
        return {css::specified::FontVariantEastAsianKeywords {get<0>(tuple), get<1>(tuple), get<2>(tuple)}};
      });
    return css::TypedValue<FontVariantEastAsian>::Create(krys::move(specified));
  }
}
