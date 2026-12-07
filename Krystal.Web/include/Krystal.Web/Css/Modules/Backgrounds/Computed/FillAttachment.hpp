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

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether a background layer is fixed to the viewport, the element, or its contents.
  // <attachment> = scroll | fixed | local
  // https://drafts.csswg.org/css-backgrounds-4/#typedef-attachment
  enum class FillAttachment : uint8
  {
    ScrollBackground,
    LocalBackground,
    FixedBackground,
  };

  consteval FillAttachment MaxEnumValue(FillAttachment) noexcept
  {
    return FillAttachment::FixedBackground;
  }
}

namespace krys::web
{
  KRYS_NODISCARD constexpr css::ValueId ToValueId(css::computed::FillAttachment e) noexcept
  {
    switch (e)
    {
      case css::computed::FillAttachment::ScrollBackground: return css::ValueId::Scroll;
      case css::computed::FillAttachment::LocalBackground:  return css::ValueId::Local;
      case css::computed::FillAttachment::FixedBackground:  return css::ValueId::Fixed;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::ValueId::Invalid;
  }

  template <>
  KRYS_NODISCARD constexpr css::computed::FillAttachment FromValueId(css::ValueId valueID) noexcept
  {
    switch (valueID)
    {
      case css::ValueId::Scroll: return css::computed::FillAttachment::ScrollBackground;
      case css::ValueId::Local:  return css::computed::FillAttachment::LocalBackground;
      case css::ValueId::Fixed:  return css::computed::FillAttachment::FixedBackground;
      default:                   break;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::computed::FillAttachment::ScrollBackground;
  }
}
