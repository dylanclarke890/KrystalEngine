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

#include "Krystal.Web/Css/Modules/Borders/Computed/BorderImageRepeat.hpp"

#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImageRepeat.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::BorderImageRepeat
    CSSValueConversion<css::computed::BorderImageRepeat>::operator()(BuilderState &,
                                                                     const css::Value &value) noexcept
  {
    auto &repeat = Downcast<css::TypedValue<css::specified::BorderImageRepeat>>(value).Get();
    auto convert = [](const css::specified::BorderImageRepeatRule &rule)
    {
      return krys::SwitchOn(
        rule, [](const css::keywords::Stretch &) { return NinePieceImageRule::Stretch; },
        [](const css::keywords::Repeat &) { return NinePieceImageRule::Repeat; },
        [](const css::keywords::Round &) { return NinePieceImageRule::Round; },
        [](const css::keywords::Space &) { return NinePieceImageRule::Space; });
    };
    return css::computed::BorderImageRepeat {convert(repeat.Values.Width()), convert(repeat.Values.Height())};
  }

  Ref<css::Value> CSSValueCreation<css::computed::BorderImageRepeat>::operator()(
    css::ValuePool &, const RenderStyle &, const css::computed::BorderImageRepeat &value) noexcept
  {
    auto convert = [](NinePieceImageRule rule) -> css::specified::BorderImageRepeatRule
    {
      switch (rule)
      {
        case NinePieceImageRule::Stretch: return css::keywords::Stretch {};
        case NinePieceImageRule::Repeat:  return css::keywords::Repeat {};
        case NinePieceImageRule::Round:   return css::keywords::Round {};
        case NinePieceImageRule::Space:   return css::keywords::Space {};
      }
      krys_unreachable();
    };
    return css::TypedValue<css::specified::BorderImageRepeat>::Create(
      css::specified::BorderImageRepeat {{convert(value.HorizontalRule()), convert(value.VerticalRule())}});
  }
}
