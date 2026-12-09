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

#include "Krystal.Web/Css/Fonts/Specified/FontPalette.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
#include "Krystal.Web/Graphics/Fonts/FontPalette.hpp"

namespace krys::web::css::computed
{
  // <'font-palette'> = normal | light | dark | <palette-identifier> | <palette-mix()>
  // FIXME: <palette-mix()> is not yet supported.
  // https://drafts.csswg.org/css-fonts/#propdef-font-palette
  struct FontPalette
  {
    FontPalette(css::keywords::Normal) noexcept : _platform {web::FontPalette::Type::Normal, null}
    {
    }

    FontPalette(css::keywords::Light) noexcept : _platform {web::FontPalette::Type::Light, null}
    {
    }

    FontPalette(css::keywords::Dark) noexcept : _platform {web::FontPalette::Type::Dark, null}
    {
    }

    FontPalette(css::CustomIdentifier &&identifier) noexcept
        : _platform {web::FontPalette::Type::Custom, krys::move(identifier.Value)}
    {
    }

    FontPalette(web::FontPalette &&platform) noexcept : _platform {krys::move(platform)}
    {
    }

    FontPalette(const web::FontPalette &platform) noexcept : _platform {platform}
    {
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      switch (_platform.PaletteType)
      {
        case web::FontPalette::Type::Normal: return visitor(css::keywords::Normal {});
        case web::FontPalette::Type::Light:  return visitor(css::keywords::Light {});
        case web::FontPalette::Type::Dark:   return visitor(css::keywords::Dark {});
        case web::FontPalette::Type::Custom: return visitor(css::CustomIdentifier {_platform.Identifier});
      }
      krys_unreachable();
    }

    KRYS_NODISCARD const web::FontPalette &Platform() const noexcept
    {
      return _platform;
    }

    KRYS_NODISCARD web::FontPalette TakePlatform() noexcept
    {
      return krys::move(_platform);
    }

    KRYS_NODISCARD bool operator==(const FontPalette &) const noexcept = default;

  private:
    web::FontPalette _platform;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::FontPalette>
  {
    KRYS_NODISCARD computed::FontPalette operator()(const specified::FontPalette &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::FontPalette)
