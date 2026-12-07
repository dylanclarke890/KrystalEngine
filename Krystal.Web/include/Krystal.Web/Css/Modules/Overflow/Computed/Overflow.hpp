/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief How a box treats content that overflows its padding box, in one axis.
  // <'overflow-x'> = visible | hidden | clip | scroll | auto
  // https://drafts.csswg.org/css-overflow-3/#propdef-overflow-x
  enum class Overflow : uint8
  {
    Visible,
    Hidden,
    Clip,
    Scroll,
    Auto,
  };

  consteval Overflow MaxEnumValue(Overflow) noexcept
  {
    return Overflow::Auto;
  }
}

namespace krys::web
{
  KRYS_NODISCARD constexpr css::ValueId ToValueId(css::computed::Overflow e) noexcept
  {
    switch (e)
    {
      case css::computed::Overflow::Visible: return css::ValueId::Visible;
      case css::computed::Overflow::Hidden:  return css::ValueId::Hidden;
      case css::computed::Overflow::Scroll:  return css::ValueId::Scroll;
      case css::computed::Overflow::Auto:    return css::ValueId::Auto;
      case css::computed::Overflow::Clip:    return css::ValueId::Clip;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::ValueId::Invalid;
  }

  template <>
  KRYS_NODISCARD constexpr css::computed::Overflow FromValueId(css::ValueId valueID) noexcept
  {
    switch (valueID)
    {
      case css::ValueId::Visible: return css::computed::Overflow::Visible;
      case css::ValueId::Hidden:  return css::computed::Overflow::Hidden;
      case css::ValueId::Scroll:  return css::computed::Overflow::Scroll;
      case css::ValueId::Overlay:
      case css::ValueId::Auto:    return css::computed::Overflow::Auto;
      case css::ValueId::Clip:    return css::computed::Overflow::Clip;
      default:                    break;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::computed::Overflow::Visible;
  }
}
