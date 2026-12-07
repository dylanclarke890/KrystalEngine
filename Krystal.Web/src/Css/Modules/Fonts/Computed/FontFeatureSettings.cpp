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

#include "Krystal.Web/Css/Modules/Fonts/Computed/FontFeatureSettings.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontOpentypeTag.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontFeatureSettings.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/SpecifiedFrom.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::FontFeatureSettings
    CSSValueConversion<css::computed::FontFeatureSettings>::operator()(BuilderState &state,
                                                                       const css::Value &value) noexcept
  {
    // The `font` shorthand's system fonts are the keyword until now.
    if (css::parse_property::IsSystemFontShorthand(value.ValueId()))
    {
      return css::keywords::Normal {};
    }
    auto settings = css::SpecifiedFrom<css::specified::FontFeatureSettings>(value);
    if (!settings)
    {
      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return css::keywords::Normal {};
    }

    return krys::SwitchOn(
      *settings, [](css::keywords::Normal keyword) -> css::computed::FontFeatureSettings { return keyword; },
      [&](const auto &features) -> css::computed::FontFeatureSettings
      {
        web::FontFeatureSettings platformSettings;
        for (const auto &feature : features)
        {
          platformSettings.insert(
            {feature.Tag.Value, feature.Value ? ConvertToStyle(*feature.Value, state).Value : 1});
        }
        return {krys::move(platformSettings)};
      });
  }

  Ref<css::Value> CSSValueCreation<css::computed::FontFeatureSettings>::operator()(
    css::ValuePool &pool, const RenderStyle &style, const css::computed::FontFeatureSettings &value) noexcept
  {
    if (value.Platform().empty())
    {
      return CreateCSSValue(pool, style, css::keywords::Normal {});
    }

    css::CommaSeparatedList<css::specified::FontFeatureTagValue> features;
    for (const auto &setting : value.Platform())
    {
      css::specified::FontFeatureTagValue feature {.Tag = {setting.Tag()}};
      if (setting.Value() != 1)
      {
        feature.Value = ConvertToCSS(css::computed::FontFeatureSettings::Value {setting.Value()}, style);
      }
      features.Value.push_back(krys::move(feature));
    }
    return css::TypedValue<css::specified::FontFeatureSettings>::Create(
      css::specified::FontFeatureSettings {krys::move(features)});
  }

  // MARK: - Serialization
  void Serialiser<css::computed::FontFeatureSettings>::operator()(
    StringBuilder &builder, const css::SerialisationContext &context, const RenderStyle &style,
    const css::computed::FontFeatureSettings &value) noexcept
  {
    if (value.Platform().empty())
    {
      Serialise(builder, context, style, css::keywords::Normal {});
      return;
    }

    bool first = true;
    for (const auto &setting : value.Platform())
    {
      if (!first)
      {
        builder.Append(u8", ");
      }
      first = false;
      Serialise(builder, context, style, css::computed::FontOpentypeTag {setting.Tag()});
      if (setting.Value() != 1)
      {
        builder.Append(u8' ');
        Serialise(builder, context, style, css::computed::FontFeatureSettings::Value {setting.Value()});
      }
    }
  }
}
