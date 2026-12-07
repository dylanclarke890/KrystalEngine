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

#include "Krystal.Web/Css/Modules/SVG/Computed/SVGGlyphOrientationVertical.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/SVG/Specified/SVGGlyphOrientation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Values/SpecifiedFrom.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include <cmath>

namespace krys::web::style
{
  css::computed::SVGGlyphOrientationVertical
    CSSValueConversion<css::computed::SVGGlyphOrientationVertical>::operator()(
      BuilderState &state, const css::Value &value) noexcept
  {
    auto specified = css::SpecifiedFrom<css::specified::SVGGlyphOrientationVertical>(value);
    if (!specified)
    {
      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return css::computed::SVGGlyphOrientationVertical::Auto;
    }

    if (specified->HoldsAlternative<css::keywords::Auto>())
    {
      return css::computed::SVGGlyphOrientationVertical::Auto;
    }

    auto specifiedAngle = krys::SwitchOn(
      *specified, [](css::keywords::Auto) { return css::specified::Angle<> {css::AngleUnit::Deg, 0.0}; },
      [](const auto &angle) { return css::specified::Angle<> {angle}; });
    auto angle = std::abs(std::fmod(ConvertToStyle(specifiedAngle, state).Value, 360.0f));
    if (angle <= 45.0f || angle > 315.0f)
    {
      return css::computed::SVGGlyphOrientationVertical::Degrees0;
    }
    if (angle > 45.0f && angle <= 135.0f)
    {
      return css::computed::SVGGlyphOrientationVertical::Degrees90;
    }
    if (angle > 135.0f && angle <= 225.0f)
    {
      return css::computed::SVGGlyphOrientationVertical::Degrees180;
    }
    return css::computed::SVGGlyphOrientationVertical::Degrees270;
  }
}
