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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Text/Specified/ContentLanguage.hpp"
#include "Krystal.Web/Css/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Identifiers/String.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/Css/Values/Traits/ToPlatform.hpp"

namespace krys::web::css::computed
{
  /// @brief The language of an element's content, from its `lang` attribute; `auto` if it isn't known.
  /// @see https://drafts.csswg.org/css-text-3/#content-language
  struct ContentLanguage
  {
    ContentLanguage(keywords::Auto) noexcept : _platform {null}
    {
    }

    ContentLanguage(const CSSOMStringAtom &value) noexcept : _platform {value}
    {
    }

    ContentLanguage(CSSOMStringAtom &&value) noexcept : _platform {krys::move(value)}
    {
    }

    KRYS_NODISCARD const CSSOMStringAtom &GetPlatform() const noexcept KRYS_LIFETIME_BOUND
    {
      return _platform;
    }

    KRYS_NODISCARD CSSOMStringAtom TakePlatform() noexcept
    {
      return krys::move(_platform);
    }

    KRYS_NODISCARD bool IsAuto() const noexcept
    {
      return _platform == null;
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (IsAuto())
      {
        return visitor(keywords::Auto {});
      }

      // FIXME: It seems wrong that we extract/serialize the value as a <custom-ident>, given it is parsed as
      // a <string>, but this maintains existing behavior.
      // @see https://bugs.webkit.org/show_bug.cgi?id=302724
      return visitor(CustomIdentifier {_platform});
    }

    KRYS_NODISCARD bool operator==(const ContentLanguage &) const noexcept = default;

  private:
    CSSOMStringAtom _platform;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::ContentLanguage>
  {
    KRYS_NODISCARD computed::ContentLanguage operator()(const specified::ContentLanguage &) noexcept;
  };
}

namespace krys::web::css
{
  template <>
  struct ToPlatform<computed::ContentLanguage>
  {
    const CSSOMStringAtom &operator()(const computed::ContentLanguage &value KRYS_LIFETIME_BOUND) noexcept
    {
      return value.GetPlatform();
    }
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<computed::ContentLanguage> : VariantShape
  {
  };
}
