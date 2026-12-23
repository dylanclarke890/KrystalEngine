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

#pragma once

#include "Krystal.Web/CSS/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/Loader/Cache/CachedImageClient.hpp"
#include "Krystal.Web/Loader/Cache/CachedResourceHandle.hpp"
#include "Krystal.Web/Rendering/Style/StyleGeneratedImage.hpp"

namespace krys::web
{
  class CachedImage;

  /// @brief A `filter()` image: an image with filters applied. It follows its input image's cached image, so
  /// its renderers hear when it changes.
  class StyleFilterImage final : public StyleGeneratedImage, private CachedImageClient
  {
  private:
    RefPtr<StyleImage> _image;
    css::computed::Filter _filter;
    CachedResourceHandle<CachedImage> _cachedImage;
    bool _inputImageIsReady {false};

  public:
    constexpr static bool IsFixedSize = true;

    KRYS_NODISCARD static Ref<StyleFilterImage> Create(RefPtr<StyleImage> image,
                                                       css::computed::Filter filter) noexcept
    {
      return AdoptRef(*new StyleFilterImage(krys::move(image), krys::move(filter)));
    }

    ~StyleFilterImage() noexcept override;

    KRYS_NODISCARD bool Equals(const StyleImage &other) const noexcept final;

    KRYS_NODISCARD bool Equals(const StyleFilterImage &) const noexcept;

    KRYS_NODISCARD bool EqualInputImages(const StyleFilterImage &) const noexcept;

    KRYS_NODISCARD RefPtr<StyleImage> InputImage() const noexcept
    {
      return _image;
    }

    KRYS_NODISCARD const css::computed::Filter &GetFilter() const noexcept
    {
      return _filter;
    }

  private:
    StyleFilterImage(RefPtr<StyleImage> &&, css::computed::Filter &&) noexcept;

    KRYS_NODISCARD css::specified::Image ToSpecified(const css::ComputedStyle &) const noexcept final;

    KRYS_NODISCARD bool IsPending() const noexcept final;

    void Load(CachedResourceLoader &, const ResourceLoaderOptions &) noexcept final;

    KRYS_NODISCARD RefPtr<Image>
      ImageForStyle(const css::ComputedStyle &style, const SizeF &size,
                    const GraphicsContext &destinationContext) const noexcept final;

    KRYS_NODISCARD RefPtr<Image> GetImage(const RenderElement *, const SizeF &,
                                          const GraphicsContext &destinationContext,
                                          bool isForFirstLine) const noexcept final;

    /// @brief Whether its input image has.
    KRYS_NODISCARD bool ImageHasNaturalDimensions() const noexcept final
    {
      return _image && _image->ImageHasNaturalDimensions();
    }

    KRYS_NODISCARD bool ErrorOccurred() const noexcept final
    {
      return _image && _image->ErrorOccurred();
    }

    KRYS_NODISCARD bool KnownToBeOpaque(const RenderElement &) const noexcept final
    {
      return false;
    }

    KRYS_NODISCARD SizeF FixedSize(const RenderElement *, img::ImageOrientation) const noexcept final;

    // CachedImageClient.
    void ImageChanged(CachedImage *, const RectI *) noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_TRAITS_STYLE_IMAGE(StyleFilterImage, IsFilterImage)
