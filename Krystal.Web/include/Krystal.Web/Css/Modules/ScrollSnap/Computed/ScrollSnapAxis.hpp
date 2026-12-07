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
  /// @brief The axes a scroll container snaps in.
  // <'scroll-snap-type'> = none | [ x | y | block | inline | both ] [ mandatory | proximity ]?
  // https://drafts.csswg.org/css-scroll-snap-1/#propdef-scroll-snap-type
  enum class ScrollSnapAxis : uint8
  {
    XAxis,
    YAxis,
    Block,
    Inline,
    Both,
  };

  consteval ScrollSnapAxis MaxEnumValue(ScrollSnapAxis) noexcept
  {
    return ScrollSnapAxis::Both;
  }
}

namespace krys::web
{
  KRYS_NODISCARD constexpr css::ValueId ToValueId(css::computed::ScrollSnapAxis axis) noexcept
  {
    switch (axis)
    {
      case css::computed::ScrollSnapAxis::XAxis:  return css::ValueId::X;
      case css::computed::ScrollSnapAxis::YAxis:  return css::ValueId::Y;
      case css::computed::ScrollSnapAxis::Block:  return css::ValueId::Block;
      case css::computed::ScrollSnapAxis::Inline: return css::ValueId::Inline;
      case css::computed::ScrollSnapAxis::Both:   return css::ValueId::Both;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::ValueId::Invalid;
  }

  template <>
  KRYS_NODISCARD constexpr css::computed::ScrollSnapAxis FromValueId(css::ValueId valueID) noexcept
  {
    switch (valueID)
    {
      case css::ValueId::X:      return css::computed::ScrollSnapAxis::XAxis;
      case css::ValueId::Y:      return css::computed::ScrollSnapAxis::YAxis;
      case css::ValueId::Block:  return css::computed::ScrollSnapAxis::Block;
      case css::ValueId::Inline: return css::computed::ScrollSnapAxis::Inline;
      case css::ValueId::Both:   return css::computed::ScrollSnapAxis::Both;
      default:                   break;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::computed::ScrollSnapAxis::Both;
  }
}
