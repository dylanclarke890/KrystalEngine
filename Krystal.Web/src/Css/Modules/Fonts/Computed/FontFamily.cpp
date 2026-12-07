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

#include "Krystal.Web/Css/Modules/Fonts/Computed/FontFamily.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Modules/Fonts/GenericFontFamilyNames.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontFamilies.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/SpecifiedFrom.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::FontFamilies
    CSSValueConversion<css::computed::FontFamilies>::operator()(BuilderState &state,
                                                                const css::Value &value) noexcept
  {
    auto valueId = value.ValueId();
    if (css::parse_property::IsSystemFontShorthand(valueId))
    {
      // The host's family for the keyword, or else the standard family.
      const auto &font = state.GetDocument()
                           .GetSettings()
                           .Values.SystemFonts[css::parse_property::LowerFontShorthand(valueId)];
      if (font.Family == null || font.Family.View().empty())
      {
        return {css::generic_font_family_names::StandardFamily(), css::computed::FontFamilyKind::Generic};
      }
      return {font.Family, css::computed::FontFamilyKind::Specified};
    }

    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::FontFamilies>>(state, value);
    if (!typed)
    {
      return {null, css::computed::FontFamilyKind::Generic};
    }

    using Kind = css::computed::FontFamilyKind;
    Maybe<Kind> firstFontKind;
    List<CSSOMStringAtom> families;
    for (const auto &item : typed->Get())
    {
      auto kind = krys::SwitchOn(
        item,
        [&](const css::specified::FontFamilyName &name)
        {
          families.push_back(name.Value);
          return Kind::Specified;
        },
        [&]<css::ValueId Id>(css::KeywordValueConstant<Id>)
        {
          families.push_back(css::parse_property::GenericFontFamily(Id));
          // FIXME: Treat system-ui like the other generic families.
          return Id == css::ValueId::SystemUi ? Kind::Specified : Kind::Generic;
        });
      if (!firstFontKind)
      {
        firstFontKind = kind;
      }
    }
    return {krys::move(families), *firstFontKind};
  }

  Ref<css::Value> CSSValueCreation<css::computed::FontFamilies>::operator()(
    css::ValuePool &, const RenderStyle &, const css::computed::FontFamilies &value) noexcept
  {
    css::specified::FontFamilies families;
    for (const auto &family : value)
    {
      krys::SwitchOn(
        family, [&](const css::computed::FontFamilyName &name)
        { families.Value.push_back(css::specified::FontFamilyName {name.Value}); },
        [&](css::specified::PrimitiveKeyword auto keyword)
        { families.Value.push_back(css::specified::FontFamily {keyword}); });
    }
    return css::TypedValue<css::specified::FontFamilies>::Create(krys::move(families));
  }
}
