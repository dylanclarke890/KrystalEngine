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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief How a box treats content that overflows its padding box, in one axis.
  /// @see https://drafts.csswg.org/css-overflow-3/#propdef-overflow-x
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

  consteval auto EnumKeywords(Overflow) noexcept
  {
    return KeywordTable<Overflow>({
      {Overflow::Visible, KeywordId::Visible},
      {Overflow::Hidden, KeywordId::Hidden},
      {Overflow::Clip, KeywordId::Clip},
      {Overflow::Scroll, KeywordId::Scroll},
      {Overflow::Auto, KeywordId::Auto},
    });
  }

  /// @brief Whether @p overflow clips the box's content: `hidden`, `scroll` or `clip`.
  KRYS_NODISCARD constexpr bool IsNonVisibleOverflow(Overflow overflow) noexcept
  {
    return overflow == Overflow::Hidden || overflow == Overflow::Scroll || overflow == Overflow::Clip;
  }

  KRYS_NODISCARD constexpr bool IsVisibleOrClip(Overflow overflow) noexcept
  {
    return overflow == Overflow::Visible || overflow == Overflow::Clip;
  }

  /// @brief The computed value of one axis' @p overflow, given the other's: `visible` and `clip` compute to
  /// `auto` and `hidden` unless the other axis is one of them too.
  /// @see https://drafts.csswg.org/css-overflow-3/#overflow-properties
  KRYS_NODISCARD constexpr Overflow ResolveOverflow(Overflow overflow, Overflow otherAxis) noexcept
  {
    if (!IsVisibleOrClip(overflow) || IsVisibleOrClip(otherAxis))
    {
      return overflow;
    }
    return overflow == Overflow::Visible ? Overflow::Auto : Overflow::Hidden;
  }

  KRYS_NODISCARD constexpr Overflow InitialOverflowX() noexcept
  {
    return Overflow::Visible;
  }

  KRYS_NODISCARD constexpr Overflow InitialOverflowY() noexcept
  {
    return Overflow::Visible;
  }
}
