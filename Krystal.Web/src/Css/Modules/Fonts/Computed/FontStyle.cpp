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

#include "Krystal.Web/Css/Modules/Fonts/Computed/FontStyle.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontStyle.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Values/SpecifiedFrom.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::FontStyle
    CSSValueConversion<css::computed::FontStyle>::operator()(BuilderState &state,
                                                             const css::Value &value) noexcept
  {
    // The `font` shorthand's system fonts are the keyword until now.
    if (css::parse_property::IsSystemFontShorthand(value.ValueId()))
    {
      return css::keywords::Normal {};
    }
    auto fontStyle = css::SpecifiedFrom<css::specified::FontStyle>(value);
    if (!fontStyle)
    {
      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return css::keywords::Normal {};
    }

    return krys::SwitchOn(
      *fontStyle, [&](const css::specified::FontObliqueWithAngle &oblique) -> css::computed::FontStyle
      { return ConvertToStyle(get<1>(oblique), state); },
      [](css::specified::PrimitiveKeyword auto keyword) -> css::computed::FontStyle { return keyword; });
  }

  Ref<css::Value>
    CSSValueCreation<css::computed::FontStyle>::operator()(css::ValuePool &, const RenderStyle &style,
                                                           const css::computed::FontStyle &value) noexcept
  {
    return krys::SwitchOn(value,
                          [&](const auto &alternative) -> Ref<css::Value>
                          {
                            return css::TypedValue<css::specified::FontStyle>::Create(
                              css::specified::FontStyle {ConvertToCSS(alternative, style)});
                          });
  }

  // MARK: - Blending
  bool Blending<css::computed::FontStyle>::CanBlend(const css::computed::FontStyle &a,
                                                    const css::computed::FontStyle &b) noexcept
  {
    return a.PlatformAxis() == FontStyleAxis::slnt && b.PlatformAxis() == FontStyleAxis::slnt;
  }

  css::computed::FontStyle Blending<css::computed::FontStyle>::Blend(const css::computed::FontStyle &a,
                                                                     const css::computed::FontStyle &b,
                                                                     const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      return context.Progress < 0.5 ? a : b;
    }

    if (!a.PlatformSlope() && !b.PlatformSlope())
    {
      return css::keywords::Normal {};
    }

    return style::Blend(a.GetAngle().value_or(css::computed::FontStyle::Angle {0}),
                        b.GetAngle().value_or(css::computed::FontStyle::Angle {0}), context);
  }
}
