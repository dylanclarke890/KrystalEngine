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
  /// @brief Whether an element's children share its 3D space or are flattened into it.
  // <'transform-style'> = flat | preserve-3d
  // https://drafts.csswg.org/css-transforms-2/#propdef-transform-style
  enum class TransformStyle3D : uint8
  {
    Flat,
    Preserve3D,
  };

  consteval TransformStyle3D MaxEnumValue(TransformStyle3D) noexcept
  {
    return TransformStyle3D::Preserve3D;
  }
}

namespace krys::web
{
  KRYS_NODISCARD constexpr css::ValueId ToValueId(css::computed::TransformStyle3D e) noexcept
  {
    switch (e)
    {
      case css::computed::TransformStyle3D::Flat:       return css::ValueId::Flat;
      case css::computed::TransformStyle3D::Preserve3D: return css::ValueId::Preserve3d;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::ValueId::Invalid;
  }

  template <>
  KRYS_NODISCARD constexpr css::computed::TransformStyle3D FromValueId(css::ValueId valueID) noexcept
  {
    switch (valueID)
    {
      case css::ValueId::Flat:       return css::computed::TransformStyle3D::Flat;
      case css::ValueId::Preserve3d: return css::computed::TransformStyle3D::Preserve3D;
      default:                       break;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::computed::TransformStyle3D::Flat;
  }
}
