/*
 * Copyright (C) 2006 Samuel Weinig (sam.weinig@gmail.com)
 * Copyright (C) 2004-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2008-2009 Torch Mobile, Inc.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Image/ImageTypes.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"

namespace krys::web
{
  class BitmapImageSource;
  class NativeImage;

  /// @brief An image decoded from encoded data (PNG, JPEG, WebP, GIF, BMP or ICO).
  class BitmapImage final : public Image
  {
  private:
    Ref<BitmapImageSource> _source;

  public:
    KRYS_NODISCARD static Ref<BitmapImage>
      Create(ImageObserver * = nullptr, img::AlphaOption = img::AlphaOption::Premultiplied,
             img::GammaAndColorProfileOption = img::GammaAndColorProfileOption::Applied) noexcept;

    ~BitmapImage() noexcept override;

    // Animation
    void StartAnimation() noexcept final;

    void StopAnimation() noexcept final;

    void ResetAnimation() noexcept final;

    KRYS_NODISCARD bool IsAnimated() const noexcept final;

    KRYS_NODISCARD bool HasEverAnimated() const noexcept;

    // Decoding
    KRYS_NODISCARD bool IsLargeForDecoding() const noexcept;

    void StopDecodingWorkQueue() noexcept;

    void Decode(Func<void(img::DecodingStatus)> &&decodeCallback) noexcept;

    // Current ImageFrame
    KRYS_NODISCARD uint32 CurrentFrameIndex() const noexcept;

    KRYS_NODISCARD bool CurrentFrameHasAlpha() const noexcept;

    KRYS_NODISCARD img::ImageOrientation CurrentFrameOrientation() const noexcept;

    /// @brief How the current frame was decoded; `Auto` if it isn't.
    KRYS_NODISCARD DecodingMode CurrentFrameDecodingMode() const noexcept;

    // Primary & current NativeImage
    KRYS_NODISCARD RefPtr<NativeImage> PrimaryNativeImage() noexcept;

    KRYS_NODISCARD RefPtr<NativeImage> GetNativeImage() noexcept final;

    KRYS_NODISCARD RefPtr<NativeImage> CurrentNativeImage() noexcept final;

    // Image Metadata
    KRYS_NODISCARD SizeF Size(
      img::ImageOrientation orientation = img::ImageOrientation::Orientation::FromImage) const noexcept final;

    KRYS_NODISCARD SizeF SourceSize(
      img::ImageOrientation orientation = img::ImageOrientation::Orientation::FromImage) const noexcept final;

    KRYS_NODISCARD img::ImageOrientation Orientation() const noexcept final;

    KRYS_NODISCARD uint32 FrameCount() const noexcept final;

    // ImageFrame
    KRYS_NODISCARD seconds FrameDurationAtIndex(uint32 index) const noexcept;

    // NativeImage
    KRYS_NODISCARD RefPtr<NativeImage> NativeImageAtIndex(uint32 index) noexcept final;

    // Encoded and decoded data
    img::EncodedDataStatus DataChanged(bool allDataReceived) noexcept final;

    void DestroyDecodedData(bool destroyAll = true) noexcept final;

    // Image Metadata
    KRYS_NODISCARD bool HasDensityCorrectedSize() const noexcept final;

    KRYS_NODISCARD utf8_string FilenameExtension() const noexcept final;

    KRYS_NODISCARD utf8_string AccessibilityDescription() const noexcept final;

    KRYS_NODISCARD Maybe<PointI> HotSpot() const noexcept final;

    // Image methods
    KRYS_NODISCARD bool IsBitmapImage() const noexcept final
    {
      return true;
    }

    KRYS_NODISCARD bool IsAnimating() const noexcept final;

    // Current ImageFrame
    KRYS_NODISCARD bool CurrentFrameKnownToBeOpaque() const noexcept final;

    KRYS_NODISCARD bool CurrentFrameIsComplete() const noexcept final;

    void DrawDensityCorrectedPattern(GraphicsContext &, const RectF &destinationRect, const RectF &tileRect,
                                     const AffineTransform &, const PointF &phase, const SizeF &spacing,
                                     ImagePaintingOptions) noexcept;

    void DrawPattern(GraphicsContext &, const RectF &destinationRect, const RectF &tileRect,
                     const AffineTransform &patternTransform, const PointF &phase, const SizeF &spacing,
                     ImagePaintingOptions = {}) noexcept final;

    void Dump(TextStream &) const noexcept final;

  private:
    BitmapImage(ImageObserver *, img::AlphaOption, img::GammaAndColorProfileOption) noexcept;

    /// @brief Draws the pattern of the tile turned into a luminance mask.
    void DrawLuminanceMaskPattern(GraphicsContext &, const RectF &destinationRect, const RectF &tileRect,
                                  const AffineTransform &, const PointF &phase, const SizeF &spacing,
                                  ImagePaintingOptions) noexcept;

    // Current NativeImage
    KRYS_NODISCARD RefPtr<NativeImage>
      CurrentPreTransformedNativeImage(img::ImageOrientation orientation) noexcept final;

    // Image Metadata
    KRYS_NODISCARD Maybe<Colour> SinglePixelSolidColor() const noexcept final;

    ImageDrawResult Draw(GraphicsContext &, const RectF &destinationRect, const RectF &sourceRect,
                         ImagePaintingOptions = {}) noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::BitmapImage)
  KRYS_NODISCARD static bool IsType(const krys::web::Image &image) noexcept
  {
    return image.IsBitmapImage();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
