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

#include "Krystal.Web/Css/FillStroke/Computed/SVGStrokeDashoffset.hpp"

#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/FillStroke/Specified/StrokeLength.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthPercentageConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"

namespace krys::web::css
{
  computed::SVGStrokeDashoffset
    traits::ToComputed<computed::SVGStrokeDashoffset>::operator()(const specified::StrokeDashoffset &value,
                                                                  const style::BuilderState &state) noexcept
  {
    return krys::SwitchOn(
      value, [&](const specified::LengthPercentage<All> &length) -> computed::SVGStrokeDashoffset
      { return computed::SVGStrokeDashoffsetLength {css::ToComputed(length, state)}; },
      // A number is in pixels.
      [&](const specified::Number<All> &number) -> computed::SVGStrokeDashoffset
      {
        return computed::SVGStrokeDashoffsetLength {computed::SVGStrokeDashoffsetLength::Fixed {
          static_cast<float>(css::ToComputed(number, state).Value)}};
      });
  }
}
