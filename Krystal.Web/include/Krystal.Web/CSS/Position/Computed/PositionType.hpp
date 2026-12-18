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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief The positioning scheme a box is laid out with.
  /// @see https://drafts.csswg.org/css-position-3/#propdef-position
  enum class PositionType : uint8
  {
    Static = 0,
    Relative = 1,
    Absolute = 2,
    Sticky = 3,
    // This value is required to pack our bits efficiently in RenderObject.
    Fixed = 6,
  };

  consteval PositionType MaxEnumValue(PositionType) noexcept
  {
    return PositionType::Fixed;
  }

  consteval auto EnumKeywords(PositionType) noexcept
  {
    return KeywordTable<PositionType>({
      {PositionType::Static, KeywordId::Static},
      {PositionType::Relative, KeywordId::Relative},
      {PositionType::Absolute, KeywordId::Absolute},
      {PositionType::Sticky, KeywordId::Sticky},
      {PositionType::Fixed, KeywordId::Fixed},
    });
  }

  /// @brief Whether @p position takes the box out of flow: `absolute` or `fixed`.
  KRYS_NODISCARD constexpr bool IsOutOfFlow(PositionType position) noexcept
  {
    return position == PositionType::Absolute || position == PositionType::Fixed;
  }

  /// @brief Whether @p position offsets the box from its place in flow: `relative` or `sticky`.
  KRYS_NODISCARD constexpr bool IsInFlowPositioned(PositionType position) noexcept
  {
    return position == PositionType::Relative || position == PositionType::Sticky;
  }

  /// @brief Whether @p position places the box relative to the viewport or a scroller: `fixed` or `sticky`.
  KRYS_NODISCARD constexpr bool IsViewportConstrained(PositionType position) noexcept
  {
    return position == PositionType::Fixed || position == PositionType::Sticky;
  }

  KRYS_NODISCARD constexpr PositionType InitialPosition() noexcept
  {
    return PositionType::Static;
  }
}
