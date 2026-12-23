/*
 * Copyright (C) 2022 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY,
 * OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR
 * TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include "Krystal.Web/Rendering/Style/StyleGradientImage.hpp"
#include "Krystal.Web/CSS/Images/Specified/Image.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/Graphics/Images/GradientImage.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"

namespace krys::web
{
  StyleGradientImage::StyleGradientImage(css::computed::Gradient &&gradient) noexcept
      : StyleGeneratedImage {Kind::Gradient, StyleGradientImage::IsFixedSize},
        _gradient {krys::move(gradient)}, _knownCacheableBarringFilter {css::StopsAreCacheable(_gradient)}
  {
  }

  StyleGradientImage::~StyleGradientImage() noexcept = default;

  bool StyleGradientImage::Equals(const StyleImage &other) const noexcept
  {
    const auto *otherGradientImage = DynamicDowncast<StyleGradientImage>(other);
    return otherGradientImage && Equals(*otherGradientImage);
  }

  bool StyleGradientImage::Equals(const StyleGradientImage &other) const noexcept
  {
    return _gradient == other._gradient;
  }

  css::specified::Image StyleGradientImage::ToSpecified(const css::ComputedStyle &style) const noexcept
  {
    auto gradient = css::ToSpecified<VariantBase<css::specified::Gradient>>(_gradient, style);
    return krys::SwitchOn(gradient, [](const auto &function)
                          { return css::specified::Image {css::specified::Gradient {function}}; });
  }

  bool StyleGradientImage::IsPending() const noexcept
  {
    return false;
  }

  RefPtr<Image> StyleGradientImage::GetImage(const RenderElement *renderer, const SizeF &size,
                                             const GraphicsContext &, bool isForFirstLine) const noexcept
  {
    if (!renderer)
    {
      return ShareRefPtr(&Image::NullImage());
    }

    return ImageForStyle(isForFirstLine ? renderer->FirstLineStyle() : renderer->Style(), size);
  }

  RefPtr<Image> StyleGradientImage::ImageForStyle(const css::ComputedStyle &style,
                                                  const SizeF &size) const noexcept
  {
    if (size.IsEmpty())
    {
      return nullptr;
    }

    auto &self = const_cast<StyleGradientImage &>(*this);
    if (_knownCacheableBarringFilter)
    {
      if (auto *result = self.CachedImageForSize(size))
      {
        return ShareRefPtr(result);
      }
    }

    auto gradient = css::CreatePlatformGradient(_gradient, size, style);
    auto newImage = GradientImage::Create(*gradient, size);
    if (_knownCacheableBarringFilter)
    {
      self.SaveCachedImageForSize(size, *newImage);
    }
    return newImage;
  }

  bool StyleGradientImage::KnownToBeOpaque(const RenderElement &renderer) const noexcept
  {
    return css::IsOpaque(_gradient, renderer.Style());
  }

  SizeF StyleGradientImage::FixedSize(const RenderElement *, img::ImageOrientation) const noexcept
  {
    return {};
  }
}
