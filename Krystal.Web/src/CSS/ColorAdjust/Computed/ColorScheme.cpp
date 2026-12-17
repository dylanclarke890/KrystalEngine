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

#include "Krystal.Web/CSS/ColorAdjust/Computed/ColorScheme.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/ColorAdjust/Specified/ColorScheme.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"

namespace krys::web::css::computed
{
  EnumSet<css::computed::ColorSchemeValue> ColorScheme::GetColorScheme() const noexcept
  {
    EnumSet<css::computed::ColorSchemeValue> result;
    for (const auto &scheme : Schemes)
    {
      if (text::IsASCIICaselessEqual(scheme.Value.View(), CSSOMStringView {u8"light"}))
      {
        result.Add(css::computed::ColorSchemeValue::Light);
      }
      else if (text::IsASCIICaselessEqual(scheme.Value.View(), CSSOMStringView {u8"dark"}))
      {
        result.Add(css::computed::ColorSchemeValue::Dark);
      }
    }
    return result;
  }
}

namespace krys::web::css::traits
{
  computed::ColorScheme ToComputed<computed::ColorScheme>::operator()(const specified::ColorScheme &value,
                                                                      const ComputationContext &) noexcept
  {
    return krys::SwitchOn(
      value, [](keywords::Normal) -> computed::ColorScheme { return keywords::Normal {}; },
      [](const specified::ColorSchemeNames &names) -> computed::ColorScheme
      {
        SpaceSeparated<SmallList<CustomIdentifier, 0>> schemes;
        for (const auto &name : names.Get<0>())
        {
          schemes->push_back(krys::SwitchOn(
            name, [](keywords::Light) { return CustomIdentifier {CSSOMStringAtom {u8"light"}}; },
            [](keywords::Dark) { return CustomIdentifier {CSSOMStringAtom {u8"dark"}}; },
            [](const CustomIdentifier &identifier) { return identifier; }));
        }
        return {krys::move(schemes), names.Get<1>()};
      });
  }

  void Serialise<computed::ColorScheme>::operator()(StringBuilder &builder,
                                                    const computed::ColorScheme &value) noexcept
  {
    if (value.IsNormal())
    {
      css::Serialise(builder, keywords::Normal {});
      return;
    }

    css::Serialise(builder, value.Schemes);
    if (value.Only)
    {
      builder.Append(u8" ");
      css::Serialise(builder, *value.Only);
    }
  }
}
