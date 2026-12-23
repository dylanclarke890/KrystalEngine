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

#include "Krystal.Web/Rendering/Style/StyleCrossfadeImage.hpp"
#include "Krystal.Core/Memory/PointerComparison.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageOrientation.hpp"
#include "Krystal.Web/CSS/Images/Specified/Image.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Graphics/Images/CrossfadeGeneratedImage.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/SVG/Graphics/SVGImage.hpp"
#include "Krystal.Web/SVG/Graphics/SVGImageForContainer.hpp"

namespace krys::web
{
  StyleCrossfadeImage::StyleCrossfadeImage(RefPtr<StyleImage> &&from, RefPtr<StyleImage> &&to,
                                           double percentage) noexcept
      : StyleGeneratedImage {Kind::Crossfade, StyleCrossfadeImage::IsFixedSize}, _from {krys::move(from)},
        _to {krys::move(to)}, _percentage {percentage}
  {
  }

  StyleCrossfadeImage::~StyleCrossfadeImage() noexcept
  {
    if (_cachedFromImage)
    {
      _cachedFromImage->RemoveClient(*this);
    }
    if (_cachedToImage)
    {
      _cachedToImage->RemoveClient(*this);
    }
  }

  bool StyleCrossfadeImage::Equals(const StyleImage &other) const noexcept
  {
    const auto *otherCrossfadeImage = DynamicDowncast<StyleCrossfadeImage>(other);
    return otherCrossfadeImage && Equals(*otherCrossfadeImage);
  }

  bool StyleCrossfadeImage::Equals(const StyleCrossfadeImage &other) const noexcept
  {
    return EqualInputImages(other) && _percentage == other._percentage;
  }

  bool StyleCrossfadeImage::EqualInputImages(const StyleCrossfadeImage &other) const noexcept
  {
    return ArePointingToEqualData(_from, other._from) && ArePointingToEqualData(_to, other._to);
  }

  RefPtr<StyleCrossfadeImage> StyleCrossfadeImage::Blend(const StyleCrossfadeImage &from,
                                                         const BlendingContext &context) const noexcept
  {
    krys_debug_assert(EqualInputImages(from));

    if (!_cachedToImage || !_cachedFromImage)
    {
      return nullptr;
    }

    auto newPercentage = web::Blend(from._percentage, _percentage, context);
    return StyleCrossfadeImage::Create(_from, _to, newPercentage);
  }

  css::specified::Image StyleCrossfadeImage::ToSpecified(const css::ComputedStyle &style) const noexcept
  {
    auto source = [&](const RefPtr<StyleImage> &image)
    {
      return image ? image->ToSpecified(style) : css::specified::Image {css::specified::ImageUrl::Invalid()};
    };
    css::specified::CrossFade crossFade;
    crossFade.Images->push_back(css::specified::CrossFadeImage {
      .Source = source(_from),
      .Weight = css::specified::Percentage<css::ClosedPercentageRange> {(1 - _percentage) * 100}});
    crossFade.Images->push_back(css::specified::CrossFadeImage {
      .Source = source(_to),
      .Weight = css::specified::Percentage<css::ClosedPercentageRange> {_percentage * 100}});
    return css::specified::Image {css::Indirect<css::specified::CrossFadeFunction> {
      css::specified::CrossFadeFunction {krys::move(crossFade)}}};
  }

  void StyleCrossfadeImage::Load(CachedResourceLoader &loader, const ResourceLoaderOptions &options) noexcept
  {
    auto oldCachedFromImage = _cachedFromImage;
    auto oldCachedToImage = _cachedToImage;

    if (_from)
    {
      if (_from->IsPending())
      {
        _from->Load(loader, options);
      }
      _cachedFromImage = _from->GetCachedImage();
    }
    else
    {
      _cachedFromImage = nullptr;
    }

    if (_to)
    {
      if (_to->IsPending())
      {
        _to->Load(loader, options);
      }
      _cachedToImage = _to->GetCachedImage();
    }
    else
    {
      _cachedToImage = nullptr;
    }

    if (_cachedFromImage != oldCachedFromImage)
    {
      if (oldCachedFromImage)
      {
        oldCachedFromImage->RemoveClient(*this);
      }
      if (_cachedFromImage)
      {
        _cachedFromImage->AddClient(*this);
      }
    }

    if (_cachedToImage != oldCachedToImage)
    {
      if (oldCachedToImage)
      {
        oldCachedToImage->RemoveClient(*this);
      }
      if (_cachedToImage)
      {
        _cachedToImage->AddClient(*this);
      }
    }

    _inputImagesAreReady = true;
  }

  RefPtr<Image> StyleCrossfadeImage::GetImage(const RenderElement *renderer, const SizeF &size,
                                              const GraphicsContext &destinationContext,
                                              bool isForFirstLine) const noexcept
  {
    if (!renderer)
    {
      return ShareRefPtr(&Image::NullImage());
    }

    if (size.IsEmpty())
    {
      return nullptr;
    }

    if (!_from || !_to)
    {
      return ShareRefPtr(&Image::NullImage());
    }

    return Blend(_from->GetImage(renderer, size, destinationContext, isForFirstLine),
                 _to->GetImage(renderer, size, destinationContext, isForFirstLine),
                 FixedSize(renderer, img::ImageOrientation::Orientation::FromImage), size);
  }

  RefPtr<Image> StyleCrossfadeImage::ImageForStyle(const css::ComputedStyle &style, const SizeF &size,
                                                   const GraphicsContext &destinationContext) const noexcept
  {
    if (size.IsEmpty())
    {
      return nullptr;
    }
    if (!_from || !_to)
    {
      return ShareRefPtr(&Image::NullImage());
    }
    return Blend(
      _from->ImageForStyle(style, size, destinationContext),
      _to->ImageForStyle(style, size, destinationContext),
      FixedSize(nullptr, css::ToPlatform<css::computed::ImageOrientation> {}(style.ImageOrientation())),
      size);
  }

  RefPtr<Image> StyleCrossfadeImage::Blend(RefPtr<Image> fromImage, RefPtr<Image> toImage,
                                           const SizeF &fixedSize, const SizeF &size) const noexcept
  {
    if (!fromImage || !toImage)
    {
      return ShareRefPtr(&Image::NullImage());
    }

    if (auto *fromSVGImage = DynamicDowncast<SVGImage>(fromImage.get()))
    {
      auto fromUrl = _cachedFromImage ? _cachedFromImage->Url() : net::Url();
      fromImage = SVGImageForContainer::Create(fromSVGImage, size, 1, fromUrl);
    }
    if (auto *toSVGImage = DynamicDowncast<SVGImage>(toImage.get()))
    {
      auto toUrl = _cachedToImage ? _cachedToImage->Url() : net::Url();
      toImage = SVGImageForContainer::Create(toSVGImage, size, 1, toUrl);
    }

    return CrossfadeGeneratedImage::Create(*fromImage, *toImage, static_cast<float>(_percentage), fixedSize,
                                           size);
  }

  bool StyleCrossfadeImage::KnownToBeOpaque(const RenderElement &renderer) const noexcept
  {
    if (_from && !_from->KnownToBeOpaque(renderer))
    {
      return false;
    }
    if (_to && !_to->KnownToBeOpaque(renderer))
    {
      return false;
    }
    return true;
  }

  void StyleCrossfadeImage::ImageChanged(CachedImage *, const RectI *) noexcept
  {
    if (!_inputImagesAreReady)
    {
      return;
    }
    for (const auto &[client, count] : Clients())
    {
      client->ImageChanged(static_cast<WrappedImagePtr>(this));
    }
  }

  bool StyleCrossfadeImage::IsPending() const noexcept
  {
    if (_from && _from->IsPending())
    {
      return true;
    }

    if (_to && _to->IsPending())
    {
      return true;
    }

    return false;
  }

  SizeF StyleCrossfadeImage::FixedSize(const RenderElement *renderer,
                                       img::ImageOrientation orientation) const noexcept
  {
    if (!_from || !_to)
    {
      return {};
    }

    auto fromImageSize = _from->ImageSize(renderer, 1, orientation);
    auto toImageSize = _to->ImageSize(renderer, 1, orientation);

    // Rounding issues can cause transitions between images of equal size to return a different fixed size;
    // avoid performing the interpolation if the images are the same size.
    if (fromImageSize == toImageSize)
    {
      return fromImageSize;
    }

    auto percentage = static_cast<float>(_percentage);
    auto inversePercentage = 1 - percentage;

    return fromImageSize * inversePercentage + toImageSize * percentage;
  }
}
