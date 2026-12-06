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

#include "Krystal.Web/Css/Modules/Fonts/Computed/FontVariationSettings.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontOpentypeTag.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/FontVariationValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::FontVariationSettings
    CSSValueConversion<css::computed::FontVariationSettings>::operator()(BuilderState &state,
                                                                         const css::Value &value) noexcept
  {
    if (const auto *primitiveValue = DynamicDowncast<css::PrimitiveValue>(value))
    {
      switch (auto valueID = primitiveValue->ValueId(); valueID)
      {
        case css::ValueId::Normal: return css::keywords::Normal {};
        default:
          if (css::parse_property::IsSystemFontShorthand(valueID))
          {
            return css::keywords::Normal {};
          }
          state.SetCurrentPropertyInvalidAtComputedValueTime();
          return css::keywords::Normal {};
      }
    }

    auto list = RequiredListDowncast<css::ValueList, css::FontVariationValue>(state, value);
    if (!list)
    {
      return css::keywords::Normal {};
    }

    web::FontVariationSettings platformSettings;
    for (const auto &setting : *list)
    {
      platformSettings.insert(
        {setting.Tag(),
         ConvertCSSValueToStyle<css::computed::FontVariationSettings::Value>(state, setting.GetValue())
           .Value});
    }

    return {krys::move(platformSettings)};
  }

  Ref<css::Value> CSSValueCreation<css::computed::FontVariationSettings>::operator()(
    css::ValuePool &pool, const RenderStyle &style,
    const css::computed::FontVariationSettings &value) noexcept
  {
    if (value.Platform().empty())
    {
      return CreateCSSValue(pool, style, css::keywords::Normal {});
    }

    css::ValueListBuilder list;
    for (const auto &setting : value.Platform())
    {
      list.push_back(css::FontVariationValue::Create(
        setting.Tag(),
        CreateCSSValue(pool, style, css::computed::FontVariationSettings::Value {setting.Value()})));
    }
    return css::ValueList::CreateCommaSeparated(krys::move(list));
  }

  // MARK: - Serialization
  void Serialiser<css::computed::FontVariationSettings>::operator()(
    StringBuilder &builder, const css::SerialisationContext &context, const RenderStyle &style,
    const css::computed::FontVariationSettings &value) noexcept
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
      builder.Append(u8' ');
      Serialise(builder, context, style, css::computed::FontVariationSettings::Value {setting.Value()});
    }
  }

  // MARK: - Blending
  bool Blending<css::computed::FontVariationSettings>::CanBlend(
    const css::computed::FontVariationSettings &a, const css::computed::FontVariationSettings &b) noexcept
  {
    if (a.Platform().size() != b.Platform().size())
    {
      return false;
    }

    for (size_t i = 0; i < a.Platform().size(); ++i)
    {
      if (a.Platform()[i].Tag() != b.Platform()[i].Tag())
      {
        return false;
      }
    }

    return true;
  }

  css::computed::FontVariationSettings
    Blending<css::computed::FontVariationSettings>::Blend(const css::computed::FontVariationSettings &a,
                                                          const css::computed::FontVariationSettings &b,
                                                          const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1.0);
      return context.Progress ? b : a;
    }

    krys_debug_assert(CanBlend(a, b));

    web::FontVariationSettings platformSettingsResult;

    for (size_t i = 0; i < a.Platform().size(); ++i)
    {
      const auto &aSetting = a.Platform()[i];
      const auto &bSetting = b.Platform()[i];
      krys_debug_assert(aSetting.Tag() == bSetting.Tag());

      platformSettingsResult.insert(
        {aSetting.Tag(), style::Blend(css::computed::FontVariationSettings::Value {aSetting.Value()},
                                      css::computed::FontVariationSettings::Value {bSetting.Value()}, context)
                           .Value});
    }

    return {krys::move(platformSettingsResult)};
  }
}
