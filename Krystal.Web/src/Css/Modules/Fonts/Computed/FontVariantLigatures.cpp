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

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::FontVariantLigatures SpecifiedConversion<css::computed::FontVariantLigatures>::operator()(
    BuilderState &, const css::specified::FontVariantLigatures &value) noexcept
  {
    using Computed = css::computed::FontVariantLigatures;
    // Each component's first alternative is `yes`, its second `no`.
    auto platform = [](const auto &component)
    {
      using enum web::FontVariantLigatures;
      return !component ? Normal : component->index() == 0 ? Yes : No;
    };
    return krys::SwitchOn(
      value.Value,
      [&](const css::specified::FontVariantLigaturesKeywords &ligatures) -> Computed
      {
        return Computed::Platform {platform(ligatures.Common), platform(ligatures.Discretionary),
                                   platform(ligatures.Historical), platform(ligatures.Contextual)};
      },
      [](auto keyword) -> Computed { return keyword; });
  }
}
