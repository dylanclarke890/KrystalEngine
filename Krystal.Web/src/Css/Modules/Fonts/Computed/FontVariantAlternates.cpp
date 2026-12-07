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

#include "Krystal.Web/Css/Modules/Fonts/Computed/FontVariantAlternates.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontVariantAlternates.hpp"
#include "Krystal.Web/Css/Values/SpecifiedFrom.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::FontVariantAlternates
    CSSValueConversion<css::computed::FontVariantAlternates>::operator()(BuilderState &state,
                                                                         const css::Value &value) noexcept
  {
    // The `font` shorthand's system fonts are the keyword until now.
    if (css::parse_property::IsSystemFontShorthand(value.ValueId()))
    {
      return css::keywords::Normal {};
    }
    auto alternates = css::SpecifiedFrom<css::specified::FontVariantAlternates>(value);
    if (!alternates)
    {
      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return css::keywords::Normal {};
    }

    const auto *features = std::get_if<css::specified::FontVariantAlternatesFeatures>(&*alternates);
    if (!features)
    {
      return css::keywords::Normal {};
    }

    auto result = css::computed::FontVariantAlternates::Platform::Normal();
    auto &values = result.ValuesRef();
    auto setName = [](Maybe<CSSOMString> &name, const auto &function)
    {
      if (function)
      {
        name = function->Parameters.Value.ToString();
      }
    };
    auto setNames = [](List<CSSOMString> &names, const auto &function)
    {
      if (function)
      {
        for (const auto &name : function->Parameters)
        {
          names.push_back(name.Value.ToString());
        }
      }
    };
    setName(values.Stylistic, features->Stylistic);
    values.HistoricalForms = features->HistoricalForms.has_value();
    setNames(values.Styleset, features->Styleset);
    setNames(values.CharacterVariant, features->CharacterVariant);
    setName(values.Swash, features->Swash);
    setName(values.Ornaments, features->Ornaments);
    setName(values.Annotation, features->Annotation);
    return result;
  }

  namespace
  {
    KRYS_NODISCARD css::specified::FontVariantAlternates
      SpecifiedFontVariantAlternates(const css::computed::FontVariantAlternates &alternates) noexcept
    {
      if (alternates.IsNormal())
      {
        return css::keywords::Normal {};
      }

      const auto &values = alternates.GetPlatform().GetValues();
      css::specified::FontVariantAlternatesFeatures features;
      auto setName = []<typename TFunction>(Maybe<TFunction> &function, const Maybe<CSSOMString> &name)
      {
        if (name)
        {
          function = TFunction {.Parameters = css::CustomIdentifier {CSSOMStringAtom {*name}}};
        }
      };
      auto setNames = []<typename TFunction>(Maybe<TFunction> &function, const List<CSSOMString> &names)
      {
        if (!names.empty())
        {
          function =
            TFunction {.Parameters = css::CommaSeparatedList<css::CustomIdentifier>(
                         std::from_range, names
                                            | std::views::transform(
                                              [](const CSSOMString &name)
                                              { return css::CustomIdentifier {CSSOMStringAtom {name}}; }))};
        }
      };
      setName(features.Stylistic, values.Stylistic);
      if (values.HistoricalForms)
      {
        features.HistoricalForms.emplace();
      }
      setNames(features.Styleset, values.Styleset);
      setNames(features.CharacterVariant, values.CharacterVariant);
      setName(features.Swash, values.Swash);
      setName(features.Ornaments, values.Ornaments);
      setName(features.Annotation, values.Annotation);
      return features;
    }
  }

  Ref<css::Value> CSSValueCreation<css::computed::FontVariantAlternates>::operator()(
    css::ValuePool &, const RenderStyle &, const css::computed::FontVariantAlternates &alternates) noexcept
  {
    return css::TypedValue<css::specified::FontVariantAlternates>::Create(
      SpecifiedFontVariantAlternates(alternates));
  }

  void Serialiser<css::computed::FontVariantAlternates>::operator()(
    StringBuilder &builder, const css::SerialisationContext &context, const RenderStyle &,
    const css::computed::FontVariantAlternates &alternates) noexcept
  {
    css::Serialise(builder, context, SpecifiedFontVariantAlternates(alternates));
  }
}
