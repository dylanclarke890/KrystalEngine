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
  /// @brief The positioning scheme a box is laid out with.
  // <'position'> = static | relative | absolute | sticky | fixed
  // https://drafts.csswg.org/css-position-3/#propdef-position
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
}

namespace krys::web
{
  KRYS_NODISCARD constexpr css::ValueId ToValueId(css::computed::PositionType e) noexcept
  {
    switch (e)
    {
      case css::computed::PositionType::Static:   return css::ValueId::Static;
      case css::computed::PositionType::Relative: return css::ValueId::Relative;
      case css::computed::PositionType::Absolute: return css::ValueId::Absolute;
      case css::computed::PositionType::Fixed:    return css::ValueId::Fixed;
      case css::computed::PositionType::Sticky:   return css::ValueId::Sticky;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::ValueId::Invalid;
  }

  template <>
  KRYS_NODISCARD constexpr css::computed::PositionType FromValueId(css::ValueId valueID) noexcept
  {
    switch (valueID)
    {
      case css::ValueId::Static:   return css::computed::PositionType::Static;
      case css::ValueId::Relative: return css::computed::PositionType::Relative;
      case css::ValueId::Absolute: return css::computed::PositionType::Absolute;
      case css::ValueId::Fixed:    return css::computed::PositionType::Fixed;
      case css::ValueId::Sticky:   return css::computed::PositionType::Sticky;
      default:                     break;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::computed::PositionType::Static;
  }
}
