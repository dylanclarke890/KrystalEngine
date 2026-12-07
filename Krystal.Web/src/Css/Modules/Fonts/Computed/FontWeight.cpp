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

#include "Krystal.Web/Css/Modules/Fonts/Computed/FontWeight.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontWeight.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Values/SpecifiedFrom.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascadeDescription.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::FontWeight
    CSSValueConversion<css::computed::FontWeight>::operator()(BuilderState &state,
                                                              const css::Value &value) noexcept
  {
    auto valueId = value.ValueId();
    if (css::parse_property::IsSystemFontShorthand(valueId))
    {
      return state.GetDocument()
        .GetSettings()
        .Values.SystemFonts[css::parse_property::LowerFontShorthand(valueId)]
        .Weight;
    }
    auto weight = css::SpecifiedFrom<css::specified::FontWeight>(value);
    if (!weight)
    {
      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return css::keywords::Normal {};
    }

    return krys::SwitchOn(
      *weight, [](css::keywords::Normal keyword) -> css::computed::FontWeight { return keyword; },
      [](css::keywords::Bold keyword) -> css::computed::FontWeight { return keyword; },
      [&](css::keywords::Bolder) -> css::computed::FontWeight
      {
        return FontCascadeDescription::BolderWeight(
          state.ParentStyle().GetFontDescription().Selection.Weight);
      },
      [&](css::keywords::Lighter) -> css::computed::FontWeight
      {
        return FontCascadeDescription::LighterWeight(
          state.ParentStyle().GetFontDescription().Selection.Weight);
      },
      [&](const css::specified::FontWeightNumber &number) -> css::computed::FontWeight
      { return ConvertToStyle(number, state); });
  }

  // MARK: Blending
  css::computed::FontWeight
    Blending<css::computed::FontWeight>::Blend(const css::computed::FontWeight &a,
                                               const css::computed::FontWeight &b,
                                               const BlendingContext &context) noexcept
  {
    return style::Blend(a.GetNumber(), b.GetNumber(), context);
  }
}
