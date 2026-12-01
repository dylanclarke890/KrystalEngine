/*
 * Copyright (C) 2008-2023 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 * 3.  Neither the name of Apple Inc. ("Apple") nor the names of
 *     its contributors may be used to endorse or promote products derived
 *     from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE AND ITS CONTRIBUTORS "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/Dom/Types/ExceptionOr.hpp"
#include "Krystal.Web/Graphics/ImageBuffers/ByteArrayPixelBuffer.hpp"
#include "Krystal.Web/Html/Canvas/PredefinedColorSpace.hpp"
#include "Krystal.Web/Html/ImageData/ImageDataArray.hpp"
#include "Krystal.Web/Html/ImageData/ImageDataSettings.hpp"

namespace krys
{
  class TextStream;
}

namespace krys::web::html
{
  /// @brief A rectangle of unpremultiplied pixels a 2D context reads and writes.
  /// @see https://html.spec.whatwg.org/multipage/imagebitmap-and-animations.html#the-imagedata-interface
  class ImageData final : public RefCounted<ImageData>
  {
  private:
    SizeI _size;
    ImageDataArray _data;
    PredefinedColorSpace _colorSpace;

  public:
    /// @brief Image data sharing @p pixelBuffer's bytes.
    KRYS_NODISCARD static Ref<ImageData> Create(const Ref<ByteArrayPixelBuffer> &pixelBuffer,
                                                Maybe<ImageDataPixelFormat> = {}) noexcept;

    KRYS_NODISCARD static RefPtr<ImageData> Create(const Ref<PixelBuffer> &pixelBuffer,
                                                   Maybe<ImageDataPixelFormat> = {}) noexcept;

    KRYS_NODISCARD static RefPtr<ImageData> Create(RefPtr<ByteArrayPixelBuffer> &&pixelBuffer,
                                                   Maybe<ImageDataPixelFormat> = {}) noexcept;

    /// @brief Transparent black image data of @p size; null if it's too big.
    KRYS_NODISCARD static RefPtr<ImageData>
      Create(const SizeI &size, PredefinedColorSpace,
             ImageDataPixelFormat = ImageDataPixelFormat::RgbaUnorm8) noexcept;

    /// @brief Image data of @p size holding @p array; null if it's not as long as @p size's pixels.
    KRYS_NODISCARD static RefPtr<ImageData> Create(const SizeI &size, ImageDataArray &&array,
                                                   PredefinedColorSpace) noexcept;

    /// @brief `new ImageData(sw, sh, settings)` in @p defaultColorSpace, a copy of @p bytes or transparent
    /// black when it's empty.
    KRYS_NODISCARD static ExceptionOr<Ref<ImageData>> Create(uint32 sw, uint32 sh,
                                                             PredefinedColorSpace defaultColorSpace,
                                                             Maybe<ImageDataSettings> = {},
                                                             Span<const uint8> bytes = {}) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/imagebitmap-and-animations.html#dom-imagedata
    KRYS_NODISCARD static ExceptionOr<Ref<ImageData>> Create(uint32 sw, uint32 sh,
                                                             Maybe<ImageDataSettings>) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/imagebitmap-and-animations.html#dom-imagedata-with-data
    KRYS_NODISCARD static ExceptionOr<Ref<ImageData>> Create(ImageDataArray &&, uint32 sw, Maybe<uint32> sh,
                                                             Maybe<ImageDataSettings>) noexcept;

    ~ImageData() noexcept;

#pragma region ImageData - https://html.spec.whatwg.org/multipage/imagebitmap-and-animations.html#imagedata

    /// @see https://html.spec.whatwg.org/multipage/imagebitmap-and-animations.html#dom-imagedata-width
    KRYS_NODISCARD int32 Width() const noexcept
    {
      return _size.Width();
    }

    /// @see https://html.spec.whatwg.org/multipage/imagebitmap-and-animations.html#dom-imagedata-height
    KRYS_NODISCARD int32 Height() const noexcept
    {
      return _size.Height();
    }

    /// @see https://html.spec.whatwg.org/multipage/imagebitmap-and-animations.html#dom-imagedata-data
    KRYS_NODISCARD const ImageDataArray &Data() const noexcept
    {
      return _data;
    }

    /// @see https://html.spec.whatwg.org/multipage/imagebitmap-and-animations.html#dom-imagedata-pixelformat
    KRYS_NODISCARD ImageDataPixelFormat PixelFormat() const noexcept
    {
      return _data.PixelFormat();
    }

    /// @see https://html.spec.whatwg.org/multipage/imagebitmap-and-animations.html#dom-imagedata-colorspace
    KRYS_NODISCARD PredefinedColorSpace ColorSpace() const noexcept
    {
      return _colorSpace;
    }

#pragma endregion

    KRYS_NODISCARD static PredefinedColorSpace
      ComputeColorSpace(Maybe<ImageDataSettings>,
                        PredefinedColorSpace defaultColorSpace = PredefinedColorSpace::SRGB) noexcept;

    KRYS_NODISCARD const SizeI &Size() const noexcept
    {
      return _size;
    }

    /// @brief A pixel buffer sharing the pixels.
    KRYS_NODISCARD Ref<ByteArrayPixelBuffer> GetByteArrayPixelBuffer() const noexcept;

    KRYS_NODISCARD Ref<PixelBuffer> GetPixelBuffer() const noexcept;

  private:
    ImageData(const SizeI &, ImageDataArray &&, PredefinedColorSpace) noexcept;

    ImageData(const SizeI &, ImageDataArray &&, PredefinedColorSpace, Maybe<ImageDataPixelFormat>) noexcept;
  };

  TextStream &operator<<(TextStream &, const ImageData &) noexcept;
}
