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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToPlatform.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"

namespace krys::web::css::computed
{
  /// @brief How thick a box's scrollbars are: the platform's default, a thinner variant, or none.
  /// @see https://drafts.csswg.org/css-scrollbars-1/#propdef-scrollbar-width
  enum class ScrollbarWidth : uint8
  {
    Auto,
    Thin,
    None,
  };

  consteval ScrollbarWidth MaxEnumValue(ScrollbarWidth) noexcept
  {
    return ScrollbarWidth::None;
  }

  consteval auto EnumKeywords(ScrollbarWidth) noexcept
  {
    return KeywordTable<ScrollbarWidth>({
      {ScrollbarWidth::Auto, KeywordId::Auto},
      {ScrollbarWidth::Thin, KeywordId::Thin},
      {ScrollbarWidth::None, KeywordId::None},
    });
  }

  KRYS_NODISCARD constexpr ScrollbarWidth InitialScrollbarWidth() noexcept
  {
    return ScrollbarWidth::Auto;
  }
}

namespace krys::web::css
{
  template <>
  struct ToPlatform<computed::ScrollbarWidth>
  {
    KRYS_NODISCARD web::ScrollbarWidth operator()(computed::ScrollbarWidth value) noexcept
    {
      switch (value)
      {
        case computed::ScrollbarWidth::Auto: return web::ScrollbarWidth::Auto;
        case computed::ScrollbarWidth::Thin: return web::ScrollbarWidth::Thin;
        case computed::ScrollbarWidth::None: return web::ScrollbarWidth::None;
      }
      krys_unreachable();
    }
  };
}
