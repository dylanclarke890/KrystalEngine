/*
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Modules/ColorAdjust/Computed/ColorScheme.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/ColorSchemeValue.hpp"
#include "Krystal.Web/Css/Values/ToLengthConversionData.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::css::computed
{
  EnumSet<web::ColorScheme> ColorScheme::GetColorScheme() const noexcept
  {
    EnumSet<web::ColorScheme> result;
    for (const auto &scheme : Schemes)
    {
      if (text::IsASCIICaselessEqual(scheme.Value.View(), CSSOMStringView {u8"light"}))
      {
        result.Add(web::ColorScheme::Light);
      }
      else if (text::IsASCIICaselessEqual(scheme.Value.View(), CSSOMStringView {u8"dark"}))
      {
        result.Add(web::ColorScheme::Dark);
      }
    }
    return result;
  }
}

namespace krys::web::style
{
  // MARK: - Conversion

  Ref<css::Value>
    CSSValueCreation<css::computed::ColorScheme>::operator()(css::ValuePool &, const RenderStyle &style,
                                                             const css::computed::ColorScheme &value) noexcept
  {
    return css::ColorSchemeValue::Create(ConvertToCSS(value, style));
  }

  css::computed::ColorScheme
    CSSValueConversion<css::computed::ColorScheme>::operator()(BuilderState &state,
                                                               const css::Value &value) noexcept
  {
    auto *colorSchemeValue = RequiredDowncast<css::ColorSchemeValue>(state, value);
    if (!colorSchemeValue)
    {
      return css::keywords::Normal {};
    }
    return ConvertToStyle(colorSchemeValue->GetColorScheme(), state);
  }

  // MARK: - Serialisation

  void Serialiser<css::computed::ColorScheme>::operator()(StringBuilder &builder,
                                                          const css::SerialisationContext &context,
                                                          const RenderStyle &style,
                                                          const css::computed::ColorScheme &value) noexcept
  {
    if (value.IsNormal())
    {
      Serialise(builder, context, style, css::keywords::Normal {});
      return;
    }

    Serialise(builder, context, style, value.Schemes);
    if (value.Only)
    {
      builder.Append(u8" ");
      Serialise(builder, context, style, *value.Only);
    }
  }
}
