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
  /// @brief Whether a flex container lays its items out on one line or several, and in which direction.
  // <'flex-wrap'> = nowrap | wrap | wrap-reverse
  // https://drafts.csswg.org/css-flexbox-1/#propdef-flex-wrap
  enum class FlexWrap : uint8
  {
    NoWrap,
    Wrap,
    Reverse,
  };

  consteval FlexWrap MaxEnumValue(FlexWrap) noexcept
  {
    return FlexWrap::Reverse;
  }
}

namespace krys::web
{
  KRYS_NODISCARD constexpr css::ValueId ToValueId(css::computed::FlexWrap e) noexcept
  {
    switch (e)
    {
      case css::computed::FlexWrap::NoWrap:  return css::ValueId::Nowrap;
      case css::computed::FlexWrap::Wrap:    return css::ValueId::Wrap;
      case css::computed::FlexWrap::Reverse: return css::ValueId::WrapReverse;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::ValueId::Invalid;
  }

  template <>
  KRYS_NODISCARD constexpr css::computed::FlexWrap FromValueId(css::ValueId valueID) noexcept
  {
    switch (valueID)
    {
      case css::ValueId::Nowrap:      return css::computed::FlexWrap::NoWrap;
      case css::ValueId::Wrap:        return css::computed::FlexWrap::Wrap;
      case css::ValueId::WrapReverse: return css::computed::FlexWrap::Reverse;
      default:                        break;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::computed::FlexWrap::NoWrap;
  }
}
