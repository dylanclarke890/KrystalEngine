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

#include "Krystal.Web/Css/Modules/Fonts/Computed/FontVariantLigatures.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontVariantLigatures.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::FontVariantLigatures
    CSSValueConversion<css::computed::FontVariantLigatures>::operator()(BuilderState &state,
                                                                        const css::Value &value) noexcept
  {
    using Computed = css::computed::FontVariantLigatures;
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::FontVariantLigatures>>(state, value);
    if (!typed)
    {
      return css::keywords::Normal {};
    }
    // Each component's first alternative is `yes`, its second `no`.
    auto platform = [](const auto &component)
    {
      using enum web::FontVariantLigatures;
      return !component ? Normal : component->index() == 0 ? Yes : No;
    };
    return krys::SwitchOn(
      typed->Get().Value,
      [&](const css::specified::FontVariantLigaturesKeywords &ligatures) -> Computed
      {
        return Computed::Platform {platform(ligatures.Common), platform(ligatures.Discretionary),
                                   platform(ligatures.Historical), platform(ligatures.Contextual)};
      },
      [](auto keyword) -> Computed { return keyword; });
  }

  Ref<css::Value> CSSValueCreation<css::computed::FontVariantLigatures>::operator()(
    css::ValuePool &, const RenderStyle &, const css::computed::FontVariantLigatures &value) noexcept
  {
    using css::specified::FontVariantLigatures;
    // The computed value's tuple holds the specified keywords' members.
    auto specified =
      value.SwitchOn([](css::keywords::Normal) -> FontVariantLigatures { return {css::keywords::Normal {}}; },
                     [](css::keywords::None) -> FontVariantLigatures { return {css::keywords::None {}}; },
                     [](const auto &tuple) -> FontVariantLigatures
                     {
                       return {css::specified::FontVariantLigaturesKeywords {get<0>(tuple), get<1>(tuple),
                                                                             get<2>(tuple), get<3>(tuple)}};
                     });
    return css::TypedValue<FontVariantLigatures>::Create(krys::move(specified));
  }
}
