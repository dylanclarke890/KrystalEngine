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

#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyleProperties+GettersCustomInlines.hpp"
#include "Krystal.Web/Rendering/RenderTheme.hpp"

#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"

namespace krys::web::css
{
  const Colour &ComputedStyleProperties::Color() const noexcept
  {
    return _inheritedData->Color;
  }

  computed::LineWidth ComputedStyleProperties::OutlineWidth() const noexcept
  {
    const auto &ui = _nonInheritedData->RareData->UI;
    if (ui.OutlineStyle == computed::OutlineStyle::None)
    {
      return 0_css_px;
    }
    if (ui.OutlineStyle == computed::OutlineStyle::Auto)
    {
      return computed::LineWidth {
        std::max(ui.OutlineWidth.Value.UnresolvedValue(), RenderTheme::PlatformFocusRingWidth())};
    }
    return ui.OutlineWidth;
  }

  computed::Length<> ComputedStyleProperties::OutlineOffset() const noexcept
  {
    const auto &ui = _nonInheritedData->RareData->UI;
    if (ui.OutlineStyle == computed::OutlineStyle::Auto)
    {
      return computed::Length<> {
        ui.OutlineOffset.UnresolvedValue()
        + RenderTheme::PlatformFocusRingOffset(ui.OutlineWidth.Value.UnresolvedValue())};
    }
    return ui.OutlineOffset;
  }
}
