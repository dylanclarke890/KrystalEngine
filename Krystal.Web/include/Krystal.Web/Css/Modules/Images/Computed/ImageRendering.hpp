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
  /// @brief Which scaling algorithm to use when an image is drawn at another size.
  // <'image-rendering'> = auto | smooth | high-quality | pixelated | crisp-edges
  // https://drafts.csswg.org/css-images-3/#propdef-image-rendering
  enum class ImageRendering : uint8
  {
    Auto = 0,
    OptimizeSpeed,
    OptimizeQuality,
    CrispEdges,
    Pixelated,
  };

  consteval ImageRendering MaxEnumValue(ImageRendering) noexcept
  {
    return ImageRendering::Pixelated;
  }
}

namespace krys::web
{
  KRYS_NODISCARD constexpr css::ValueId ToValueId(css::computed::ImageRendering imageRendering) noexcept
  {
    switch (imageRendering)
    {
      case css::computed::ImageRendering::Auto:            return css::ValueId::Auto;
      case css::computed::ImageRendering::CrispEdges:      return css::ValueId::CrispEdges;
      case css::computed::ImageRendering::Pixelated:       return css::ValueId::Pixelated;
      case css::computed::ImageRendering::OptimizeSpeed:   return css::ValueId::OptimizeSpeed;
      case css::computed::ImageRendering::OptimizeQuality: return css::ValueId::OptimizeQuality;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::ValueId::Invalid;
  }

  template <>
  KRYS_NODISCARD constexpr css::computed::ImageRendering FromValueId(css::ValueId valueID) noexcept
  {
    switch (valueID)
    {
      case css::ValueId::Auto:            return css::computed::ImageRendering::Auto;
      case css::ValueId::CrispEdges:      return css::computed::ImageRendering::CrispEdges;
      case css::ValueId::Pixelated:       return css::computed::ImageRendering::Pixelated;
      case css::ValueId::OptimizeSpeed:   return css::computed::ImageRendering::OptimizeSpeed;
      case css::ValueId::OptimizeQuality: return css::computed::ImageRendering::OptimizeQuality;
      default:                            break;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::computed::ImageRendering::Auto;
  }
}
