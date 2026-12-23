/*
 * Copyright (C) 2022-2023 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Rendering/Style/StyleFilterImage.hpp"
#include "Krystal.Core/Memory/PointerComparison.hpp"
#include "Krystal.Web/CSS/Images/Specified/Image.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Context/NullGraphicsContext.hpp"
#include "Krystal.Web/Graphics/Filters/FilterFunctions.hpp"
#include "Krystal.Web/Graphics/Filters/ResolvedFilter.hpp"
#include "Krystal.Web/Graphics/Images/FilterGeneratedImage.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Rendering/Painting/CSSFilterChain.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"

namespace krys::web
{
  StyleFilterImage::StyleFilterImage(RefPtr<StyleImage> &&image, css::computed::Filter &&filter) noexcept
      : StyleGeneratedImage {Kind::Filter, StyleFilterImage::IsFixedSize}, _image {krys::move(image)},
        _filter {krys::move(filter)}
  {
  }

  StyleFilterImage::~StyleFilterImage() noexcept
  {
    if (_cachedImage)
    {
      _cachedImage->RemoveClient(*this);
    }
  }

  bool StyleFilterImage::Equals(const StyleImage &other) const noexcept
  {
    const auto *otherFilterImage = DynamicDowncast<StyleFilterImage>(other);
    return otherFilterImage && Equals(*otherFilterImage);
  }

  bool StyleFilterImage::Equals(const StyleFilterImage &other) const noexcept
  {
    return EqualInputImages(other) && _filter == other._filter;
  }

  bool StyleFilterImage::EqualInputImages(const StyleFilterImage &other) const noexcept
  {
    return ArePointingToEqualData(_image, other._image);
  }

  css::specified::Image StyleFilterImage::ToSpecified(const css::ComputedStyle &style) const noexcept
  {
    return css::specified::Image {css::Indirect<css::specified::FilterImageFunction> {
      css::specified::FilterImageFunction {css::specified::FilterImage {
        .Source =
          _image ? _image->ToSpecified(style) : css::specified::Image {css::specified::ImageUrl::Invalid()},
        .Effects = css::ToSpecified<css::specified::Filter>(_filter, style)}}}};
  }

  void StyleFilterImage::Load(CachedResourceLoader &cachedResourceLoader,
                              const ResourceLoaderOptions &options) noexcept
  {
    auto oldCachedImage = _cachedImage;

    if (_image)
    {
      if (_image->IsPending())
      {
        _image->Load(cachedResourceLoader, options);
      }
      _cachedImage = _image->GetCachedImage();
    }
    else
    {
      _cachedImage = nullptr;
    }

    if (_cachedImage != oldCachedImage)
    {
      if (oldCachedImage)
      {
        oldCachedImage->RemoveClient(*this);
      }
      if (_cachedImage)
      {
        _cachedImage->AddClient(*this);
      }
    }

    // FIXME: Load the reference filters' external documents (loadExternalDocumentIfNeeded).
    _inputImageIsReady = true;
  }

  RefPtr<Image> StyleFilterImage::ImageForStyle(const css::ComputedStyle &style, const SizeF &size,
                                                const GraphicsContext &destinationContext) const noexcept
  {
    auto image = _image ? _image->ImageForStyle(style, size, destinationContext) : nullptr;
    // FIXME: SVG filters, which the fragments of a document would have to be searched for.
    auto functions = css::ToFilterFunctions(_filter, style);
    if (!image || image->IsNull() || size.IsEmpty() || !functions)
    {
      return nullptr;
    }
    auto filter = FilterChain {.CopiesSource = true};
    filter.Geometry = ClampedFilterGeometry({.FilterRegion = {{}, size}, .Scale = {1, 1}});
    for (const auto &function : *functions)
    {
      filter.Steps.push_back(FilterPrimitive {.Value = ToFilterPrimitive(function)});
    }
    return FilterGeneratedImage::Create(*image, krys::move(filter), size);
  }

  RefPtr<Image> StyleFilterImage::GetImage(const RenderElement *renderer, const SizeF &size,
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

    if (!_image)
    {
      return ShareRefPtr(&Image::NullImage());
    }

    auto image = _image->GetImage(renderer, size, destinationContext, isForFirstLine);
    if (!image || image->IsNull())
    {
      return ShareRefPtr(&Image::NullImage());
    }

    auto sourceImageRect = RectF {PointF(), size};
    auto filter = BuildFilterChain(const_cast<RenderElement &>(*renderer), _filter,
                                   ClampedFilterGeometry({
                                     .ReferenceBox = sourceImageRect,
                                     .FilterRegion = sourceImageRect,
                                     .Scale = {1, 1},
                                   }),
                                   NullGraphicsContext());
    if (!filter)
    {
      return ShareRefPtr(&Image::NullImage());
    }

    // Drawn through the filter as it's painted, rather than into a filtered bitmap here.
    return FilterGeneratedImage::Create(*image, krys::move(*filter), size);
  }

  void StyleFilterImage::ImageChanged(CachedImage *, const RectI *) noexcept
  {
    if (!_inputImageIsReady)
    {
      return;
    }
    for (const auto &[client, count] : Clients())
    {
      client->ImageChanged(static_cast<WrappedImagePtr>(this));
    }
  }

  bool StyleFilterImage::IsPending() const noexcept
  {
    return _image && _image->IsPending();
  }

  SizeF StyleFilterImage::FixedSize(const RenderElement *renderer,
                                    img::ImageOrientation orientation) const noexcept
  {
    if (_image)
    {
      return _image->ImageSize(renderer, 1, orientation);
    }
    return {};
  }
}
