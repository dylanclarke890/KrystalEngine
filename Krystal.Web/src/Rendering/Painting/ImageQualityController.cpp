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

#include "Krystal.Web/Rendering/Painting/ImageQualityController.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"

namespace krys::web
{
  Maybe<InterpolationQuality>
    ImageQualityController::InterpolationQualityFromStyle(const css::ComputedStyle &style) noexcept
  {
    switch (style.ImageRendering())
    {
      case css::computed::ImageRendering::OptimizeSpeed:   return InterpolationQuality::Low;
      case css::computed::ImageRendering::CrispEdges:
      case css::computed::ImageRendering::Pixelated:       return InterpolationQuality::DoNotInterpolate;
      // FIXME: CSS 3 Images says that optimizeQuality should behave like 'auto', but that prevents authors
      // from overriding this low quality rendering behavior.
      case css::computed::ImageRendering::OptimizeQuality: return InterpolationQuality::Default;
      case css::computed::ImageRendering::Auto:            break;
    }
    return null;
  }

  bool ImageQualityController::AppliesTo(const Image &image) noexcept
  {
    return image.IsBitmapImage() || (image.IsGeneratedImage() && !image.IsGradientImage());
  }

  InterpolationQuality
    ImageQualityController::InterpolationQualityFor(const Image &image,
                                                    const css::ComputedStyle &style) noexcept
  {
    auto quality = AppliesTo(image) ? InterpolationQualityFromStyle(style) : null;
    return quality.value_or(InterpolationQuality::Default);
  }

  InterpolationQuality ImageQualityController::ChooseInterpolationQualityForSVG(
    GraphicsContext &context, const RenderElement &renderElement, Image &image) noexcept
  {
    return ChooseInterpolationQuality(context, renderElement, image);
  }

  InterpolationQuality ImageQualityController::ChooseInterpolationQuality(GraphicsContext &context,
                                                                          const RenderElement &renderer,
                                                                          Image &image) noexcept
  {
    if (!AppliesTo(image) || context.PaintingDisabled())
    {
      return InterpolationQuality::Default;
    }

    if (auto styleInterpolation = InterpolationQualityFromStyle(renderer.Style()))
    {
      return *styleInterpolation;
    }

    return InterpolationQuality::Default;
  }
}
