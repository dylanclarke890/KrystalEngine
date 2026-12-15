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

#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"

namespace krys::web::css::specified
{
  struct FontVariantEastAsian;
}

namespace krys::web::css::computed
{
  // <'font-variant-east-asian'> = normal | [ <east-asian-variant-values> || <east-asian-width-values> ||
  //   ruby ]
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-variant-east-asian
  struct FontVariantEastAsian
  {
    using Platform = web::FontVariantEastAsianValues;

    constexpr FontVariantEastAsian(keywords::Normal) noexcept : _platform {}
    {
    }

    constexpr FontVariantEastAsian(Platform value) noexcept : _platform {value}
    {
    }

    KRYS_NODISCARD constexpr Platform GetPlatform() const noexcept
    {
      return _platform;
    }

    KRYS_NODISCARD constexpr bool IsNormal() const noexcept
    {
      return _platform.Variant == FontVariantEastAsianVariant::Normal
             && _platform.Width == FontVariantEastAsianWidth::Normal
             && _platform.Ruby == FontVariantEastAsianRuby::Normal;
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (IsNormal())
      {
        return visitor(keywords::Normal {});
      }

      auto variantValue =
        [](auto value) -> Maybe<Variant<keywords::Jis78, keywords::Jis83, keywords::Jis90, keywords::Jis04,
                                        keywords::Simplified, keywords::Traditional>>
      {
        switch (value)
        {
          case FontVariantEastAsianVariant::Normal:      return null;
          case FontVariantEastAsianVariant::Jis78:       return keywords::Jis78 {};
          case FontVariantEastAsianVariant::Jis83:       return keywords::Jis83 {};
          case FontVariantEastAsianVariant::Jis90:       return keywords::Jis90 {};
          case FontVariantEastAsianVariant::Jis04:       return keywords::Jis04 {};
          case FontVariantEastAsianVariant::Simplified:  return keywords::Simplified {};
          case FontVariantEastAsianVariant::Traditional: return keywords::Traditional {};
        }
        krys_unreachable();
      };
      auto widthValue = [](auto value) -> Maybe<Variant<keywords::FullWidth, keywords::ProportionalWidth>>
      {
        switch (value)
        {
          case FontVariantEastAsianWidth::Normal:       return null;
          case FontVariantEastAsianWidth::Full:         return keywords::FullWidth {};
          case FontVariantEastAsianWidth::Proportional: return keywords::ProportionalWidth {};
        }
        krys_unreachable();
      };
      auto rubyValue = [](auto value) -> Maybe<keywords::Ruby>
      {
        switch (value)
        {
          case FontVariantEastAsianRuby::Normal: return null;
          case FontVariantEastAsianRuby::Yes:    return keywords::Ruby {};
        }
        krys_unreachable();
      };

      return visitor(css::CreateSpaceSeparated(variantValue(_platform.Variant), widthValue(_platform.Width),
                                               rubyValue(_platform.Ruby)));
    }

    KRYS_NODISCARD constexpr bool operator==(const FontVariantEastAsian &) const noexcept = default;

  private:
    Platform _platform;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::FontVariantEastAsian>
  {
    KRYS_NODISCARD computed::FontVariantEastAsian
      operator()(const specified::FontVariantEastAsian &) noexcept;
  };

  template <>
  struct Shape<computed::FontVariantEastAsian> : VariantShape
  {
  };
}
