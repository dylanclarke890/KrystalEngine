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

#include "Krystal.Web/CSS/Fonts/Computed/FontWeight.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Fonts/FontsParsing.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/FontWeight.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascadeDescription.hpp"
#include "Krystal.Web/Page/Settings.hpp"

namespace krys::web::css::traits
{
  computed::FontWeight
    ToComputed<computed::FontWeight>::operator()(const specified::FontWeight &value,
                                                 const ComputationContext &context) noexcept
  {
    return krys::SwitchOn(
      value, [](keywords::Normal keyword) -> computed::FontWeight { return keyword; },
      [](keywords::Bold keyword) -> computed::FontWeight { return keyword; },
      [&](keywords::Bolder) -> computed::FontWeight
      {
        return FontCascadeDescription::BolderWeight(
          context.ParentStyle().GetFontDescription().Selection.Weight);
      },
      [&](keywords::Lighter) -> computed::FontWeight
      {
        return FontCascadeDescription::LighterWeight(
          context.ParentStyle().GetFontDescription().Selection.Weight);
      },
      [&](const specified::FontWeightNumber &number) -> computed::FontWeight
      { return css::ToComputed(number, context); });
  }

  computed::FontWeight Blend<computed::FontWeight>::operator()(const computed::FontWeight &a,
                                                               const computed::FontWeight &b,
                                                               const BlendingContext &context) noexcept
  {
    return css::Blend(a.GetNumber(), b.GetNumber(), context);
  }
}
