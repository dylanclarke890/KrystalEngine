/*
 * Copyright (C) 2013 Apple Inc. All rights reserved.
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
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Graphics/GraphicsTypes.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web
{
  class GraphicsContext;
  class Image;
  class RenderElement;

  /// @brief Chooses how images are interpolated when they're drawn scaled.
  // FIXME: Low quality while an image is resized live (the per-renderer layer sizes and the high quality
  // repaint timer), once there are live resizes.
  class ImageQualityController
  {
  public:
    /// @brief The interpolation `image-rendering` asks for, or nothing for `auto`.
    KRYS_NODISCARD static Maybe<InterpolationQuality>
      InterpolationQualityFromStyle(const css::ComputedStyle &) noexcept;

    /// @brief Whether `image-rendering` says how @p image is drawn: whether it's a bitmap, or drawn from
    /// images that may be.
    KRYS_NODISCARD static bool AppliesTo(const Image &image) noexcept;

    /// @brief How @p image is interpolated where it's drawn with @p style.
    KRYS_NODISCARD static InterpolationQuality
      InterpolationQualityFor(const Image &image, const css::ComputedStyle &style) noexcept;

    /// @brief How an SVG `<image>` drawing @p image is interpolated.
    KRYS_NODISCARD static InterpolationQuality
      ChooseInterpolationQualityForSVG(GraphicsContext &, const RenderElement &, Image &) noexcept;

    /// @brief How @p image is interpolated when @p renderer draws it.
    KRYS_NODISCARD static InterpolationQuality
      ChooseInterpolationQuality(GraphicsContext &, const RenderElement &renderer, Image &image) noexcept;
  };
}
