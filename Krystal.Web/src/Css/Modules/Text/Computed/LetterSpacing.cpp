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

#include "Krystal.Web/Css/Modules/Text/Computed/LetterSpacing.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Text/Specified/TextSpacing.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthResolution.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Values/SpecifiedFrom.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  css::computed::LetterSpacing
    CSSValueConversion<css::computed::LetterSpacing>::operator()(BuilderState &state,
                                                                 const css::Value &value) noexcept
  {
    auto specified = css::SpecifiedFrom<css::specified::TextSpacing>(value);
    if (!specified)
    {
      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return css::keywords::Normal {};
    }

    auto conversionData = [&]() -> css::ToLengthConversionData
    {
      const auto &data = state.CssToLengthConversionData();
      if (state.UseSVGZoomRulesForLength())
      {
        return data.CopyWithAdjustedZoom(1.0f);
      }
      auto zoom = state.ZoomWithTextZoomFactor();
      if (zoom == data.Zoom())
      {
        return data;
      }
      return data.CopyWithAdjustedZoom(zoom, css::computed::LetterSpacing::Fixed::Range.ZoomOptions);
    }();

    return krys::SwitchOn(
      *specified, [](css::keywords::Normal keyword) -> css::computed::LetterSpacing { return keyword; },
      [&](const auto &length) -> css::computed::LetterSpacing
      {
        return css::computed::LetterSpacing {
          ConvertToStyle(css::specified::LengthPercentage<css::AllUnzoomed> {length}, conversionData)};
      });
  }
}
