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

#include "Krystal.Core/Memory/PointerComparison.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Values/Traits/Blend.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/Rendering/Style/StyleImage.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::specified
{
  struct Image;
}

namespace krys::web::css::lerp
{
  struct Context;
}

namespace krys::web::css::computed
{
  // Utility type that wraps a StyleImage for use with the strong style type system.
  struct ImageWrapper
  {
    Ref<StyleImage> Value;

    KRYS_NODISCARD bool operator==(const ImageWrapper &other) const noexcept
    {
      return ArePointingToEqualData(Value, other.Value);
    }
  };
}

namespace krys::web::css::traits
{
  /// @brief Makes the image that renders @p image. One that can't be rendered is still an image: an invalid
  /// one.
  template <>
  struct ToComputed<computed::ImageWrapper>
  {
    KRYS_NODISCARD computed::ImageWrapper operator()(const specified::Image &image,
                                                     const ComputationContext &context) noexcept;
  };

  template <>
  struct Serialise<computed::ImageWrapper>
  {
    void operator()(StringBuilder &, const computed::ImageWrapper &, const ComputedStyle &) noexcept;
  };

  template <>
  struct Blend<computed::ImageWrapper>
  {
    KRYS_NODISCARD computed::ImageWrapper operator()(const computed::ImageWrapper &,
                                                     const computed::ImageWrapper &,
                                                     const lerp::Context &) noexcept;
  };
}
