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

#include "Krystal.Web/CSS/Fonts/Computed/FontVariantAlternates.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Fonts/FontsParsing.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/FontVariantAlternates.hpp"

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD specified::FontVariantAlternates
      SpecifiedFontVariantAlternates(const computed::FontVariantAlternates &alternates) noexcept
    {
      if (alternates.IsNormal())
      {
        return keywords::Normal {};
      }

      const auto &values = alternates.GetPlatform().GetValues();
      auto setName = []<typename TFunction>(Maybe<TFunction> &function, const Maybe<CSSOMString> &name)
      {
        if (name)
        {
          function = TFunction {{CustomIdentifier {CSSOMStringAtom {*name}}}};
        }
      };
      auto setNames = []<typename TFunction>(Maybe<TFunction> &function, const List<CSSOMString> &names)
      {
        if (!names.empty())
        {
          function = TFunction {{CommaSeparated<SmallList<CustomIdentifier, 0>>(
            std::from_range,
            names
              | std::views::transform([](const CSSOMString &name)
                                      { return CustomIdentifier {CSSOMStringAtom {name}}; }))}};
        }
      };
      Maybe<specified::StylisticFunction> stylistic;
      Maybe<keywords::HistoricalForms> historicalForms;
      Maybe<specified::StylesetFunction> styleset;
      Maybe<specified::CharacterVariantFunction> characterVariant;
      Maybe<specified::SwashFunction> swash;
      Maybe<specified::OrnamentsFunction> ornaments;
      Maybe<specified::AnnotationFunction> annotation;
      setName(stylistic, values.Stylistic);
      if (values.HistoricalForms)
      {
        historicalForms.emplace();
      }
      setNames(styleset, values.Styleset);
      setNames(characterVariant, values.CharacterVariant);
      setName(swash, values.Swash);
      setName(ornaments, values.Ornaments);
      setName(annotation, values.Annotation);
      return Indirect<specified::FontVariantAlternatesFeatures> {specified::FontVariantAlternatesFeatures {
        krys::move(stylistic), historicalForms, krys::move(styleset), krys::move(characterVariant),
        krys::move(swash), krys::move(ornaments), krys::move(annotation)}};
    }
  }
}

namespace krys::web::css::traits
{
  computed::FontVariantAlternates ToComputed<computed::FontVariantAlternates>::operator()(
    const specified::FontVariantAlternates &value) noexcept
  {
    const auto *heldFeatures = std::get_if<Indirect<specified::FontVariantAlternatesFeatures>>(&value);
    if (!heldFeatures)
    {
      return keywords::Normal {};
    }
    const auto *features = &**heldFeatures;

    auto result = computed::FontVariantAlternates::Platform::Normal();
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
    setName(values.Stylistic, features->Get<specified::StylisticFunction>());
    values.HistoricalForms = features->Get<keywords::HistoricalForms>().has_value();
    setNames(values.Styleset, features->Get<specified::StylesetFunction>());
    setNames(values.CharacterVariant, features->Get<specified::CharacterVariantFunction>());
    setName(values.Swash, features->Get<specified::SwashFunction>());
    setName(values.Ornaments, features->Get<specified::OrnamentsFunction>());
    setName(values.Annotation, features->Get<specified::AnnotationFunction>());
    return result;
  }

  void Serialise<computed::FontVariantAlternates>::operator()(
    StringBuilder &builder, const computed::FontVariantAlternates &alternates) noexcept
  {
    css::Serialise(builder, css::SpecifiedFontVariantAlternates(alternates));
  }
}
