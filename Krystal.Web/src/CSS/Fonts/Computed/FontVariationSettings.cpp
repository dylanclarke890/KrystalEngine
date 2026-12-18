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

#include "Krystal.Web/CSS/Fonts/Computed/FontVariationSettings.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontOpentypeTag.hpp"
#include "Krystal.Web/CSS/Fonts/FontsParsing.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/FontVariationSettings.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::traits
{
  computed::FontVariationSettings
    ToComputed<computed::FontVariationSettings>::operator()(const specified::FontVariationSettings &value,
                                                            const ComputationContext &context) noexcept
  {
    return krys::SwitchOn(
      value, [](keywords::Normal keyword) -> computed::FontVariationSettings { return keyword; },
      [&](const auto &variations) -> computed::FontVariationSettings
      {
        web::FontVariationSettings platformSettings;
        for (const auto &variation : variations)
        {
          platformSettings.insert(
            {variation.Tag().Value,
             css::ToComputed<computed::Number<All, float>>(variation.Value(), context).Value});
        }
        return {krys::move(platformSettings)};
      });
  }

  void Serialise<computed::FontVariationSettings>::operator()(
    StringBuilder &builder, const computed::FontVariationSettings &value) noexcept
  {
    if (value.Platform().empty())
    {
      css::Serialise(builder, keywords::Normal {});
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
      css::Serialise(builder, computed::FontOpentypeTag {setting.Tag()});
      builder.Append(u8' ');
      css::Serialise(builder, computed::FontVariationSettings::Value {setting.Value()});
    }
  }

  bool Blend<computed::FontVariationSettings>::CanBlend(const computed::FontVariationSettings &a,
                                                        const computed::FontVariationSettings &b) noexcept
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

  computed::FontVariationSettings
    Blend<computed::FontVariationSettings>::operator()(const computed::FontVariationSettings &a,
                                                       const computed::FontVariationSettings &b,
                                                       const BlendingContext &context) noexcept
  {
    krys_debug_assert(CanBlend(a, b));

    web::FontVariationSettings platformSettingsResult;

    for (size_t i = 0; i < a.Platform().size(); ++i)
    {
      const auto &aSetting = a.Platform()[i];
      const auto &bSetting = b.Platform()[i];
      krys_debug_assert(aSetting.Tag() == bSetting.Tag());

      platformSettingsResult.insert(
        {aSetting.Tag(), css::Blend(computed::FontVariationSettings::Value {aSetting.Value()},
                                    computed::FontVariationSettings::Value {bSetting.Value()}, context)
                           .Value});
    }

    return {krys::move(platformSettingsResult)};
  }
}
