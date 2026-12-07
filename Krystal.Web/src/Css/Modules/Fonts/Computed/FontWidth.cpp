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

#include "Krystal.Web/Css/Modules/Fonts/Computed/FontWidth.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontWidth.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Values/SpecifiedFrom.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::FontWidth
    CSSValueConversion<css::computed::FontWidth>::operator()(BuilderState &state,
                                                             const css::Value &value) noexcept
  {
    // The `font` shorthand's system fonts are the keyword until now.
    if (css::parse_property::IsSystemFontShorthand(value.ValueId()))
    {
      return css::keywords::Normal {};
    }
    auto width = css::SpecifiedFrom<css::specified::FontWidth>(value);
    if (!width)
    {
      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return css::keywords::Normal {};
    }

    return krys::SwitchOn(
      *width, [&](const css::specified::Percentage<css::NonNegative> &percentage) -> css::computed::FontWidth
      { return ConvertToStyle(percentage, state); },
      [](css::specified::PrimitiveKeyword auto keyword) -> css::computed::FontWidth { return keyword; });
  }

  // MARK: Blending
  css::computed::FontWidth Blending<css::computed::FontWidth>::Blend(const css::computed::FontWidth &a,
                                                                     const css::computed::FontWidth &b,
                                                                     const BlendingContext &context) noexcept
  {
    return style::Blend(a.GetPercentage(), b.GetPercentage(), context);
  }
}
