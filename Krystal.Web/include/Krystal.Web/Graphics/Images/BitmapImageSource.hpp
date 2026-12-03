/*
 * Copyright (C) 2024-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Types/Expected.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Image/ImageDecoder.hpp"
#include "Krystal.Image/ImageOrientation.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Web/Graphics/Images/ImageFrame.hpp"
#include "Krystal.Web/Graphics/Images/ImageFrameAnimator.hpp"
#include "Krystal.Web/Graphics/Images/ImageFrameWorkQueue.hpp"
#include "Krystal.Web/Graphics/Images/ImageTypes.hpp"

namespace krys
{
  class SharedBuffer;
  class TextStream;
}

namespace krys::web
{
  class BitmapImage;
  class ImageObserver;

  /// @brief The source of a bitmap image: its decoder, the frames decoded from it and their metadata.
  /// Asynchronous decoding decodes a frame on the host's work queue (`ImageFrameWorkQueue`), once all the
  /// image's data has arrived; without a work queue, or before then, frames decode synchronously. An
  /// animation decodes its next frame on the work queue while the current one shows.
  /// @note The image's metadata comes from its decoder, or from its primary frame's, which the frame keeps
  /// once it's read.
  // FIXME: The colour space, HDR gain map and UTI, once there are colour spaces and HDR.
  class BitmapImageSource final : public RefCounted<BitmapImageSource>
  {
    friend class ImageFrameAnimator;
    friend class ImageFrameWorkQueue;

  private:
    // State
    WeakPtr<BitmapImage> _bitmapImage;
    img::AlphaOption _alphaOption {img::AlphaOption::Premultiplied};
    img::GammaAndColorProfileOption _gammaAndColorProfileOption {img::GammaAndColorProfileOption::Applied};
    bool _allDataReceived {false};

    RefPtr<img::ImageDecoder> _decoder;
    mutable UniquePtr<ImageFrameAnimator> _frameAnimator;
    mutable RefPtr<ImageFrameWorkQueue> _workQueue;
    List<Func<void(img::DecodingStatus)>> _decodeCallbacks;

    // ImageFrame
    /// @brief One for each of the decoder's frames, counted when the data changes.
    List<ImageFrame> _frames;
    uint32 _decodedSize {0};

  public:
    KRYS_NODISCARD static Ref<BitmapImageSource> Create(BitmapImage &, img::AlphaOption,
                                                        img::GammaAndColorProfileOption) noexcept;

    ~BitmapImageSource() noexcept;

    // Encoded and decoded data
    img::EncodedDataStatus DataChanged(SharedBuffer *, bool allDataReceived) noexcept;

    void DestroyDecodedData(bool destroyAll) noexcept;

    // Animation
    void StartAnimation() noexcept;

    void StopAnimation() noexcept;

    void ResetAnimation() noexcept;

    KRYS_NODISCARD bool IsAnimated() const noexcept;

    KRYS_NODISCARD bool IsAnimating() const noexcept;

    KRYS_NODISCARD bool HasEverAnimated() const noexcept;

    // Decoding
    KRYS_NODISCARD bool IsLargeForDecoding() const noexcept;

    void StopDecodingWorkQueue() noexcept;

    void Decode(Func<void(img::DecodingStatus)> &&decodeCallback) noexcept;

    // ImageFrame
    KRYS_NODISCARD uint32 CurrentFrameIndex() const noexcept;

    const ImageFrame &CurrentImageFrame() noexcept
    {
      return FrameAtIndexCacheIfNeeded(CurrentFrameIndex());
    }

    KRYS_NODISCARD seconds FrameDurationAtIndex(uint32 index) const noexcept;

    // NativeImage
    KRYS_NODISCARD RefPtr<NativeImage> PrimaryNativeImage() noexcept
    {
      return NativeImageAtIndex(PrimaryFrameIndex());
    }

    KRYS_NODISCARD RefPtr<NativeImage> CurrentNativeImage() noexcept
    {
      return NativeImageAtIndex(CurrentFrameIndex());
    }

    KRYS_NODISCARD RefPtr<NativeImage> NativeImageAtIndex(uint32 index) noexcept;

    /// @brief The current frame to draw, decoded as @p decodingMode asks; `Decoding` while the work queue
    /// decodes it.
    KRYS_NODISCARD Expected<Ref<NativeImage>, img::DecodingStatus>
      CurrentNativeImageForDrawing(DecodingMode decodingMode) noexcept;

    KRYS_NODISCARD RefPtr<NativeImage>
      CurrentPreTransformedNativeImage(img::ImageOrientation orientation) noexcept
    {
      return PreTransformedNativeImageAtIndex(CurrentFrameIndex(), orientation);
    }

    KRYS_NODISCARD RefPtr<NativeImage> CurrentOrientedNativeImage(img::ImageOrientation orientation) noexcept
    {
      return PreTransformedNativeImageAtIndex(CurrentFrameIndex(), orientation, false);
    }

    // Image metadata
    /// @brief The density-corrected size, laid out as drawn with @p orientation; the source size without one.
    KRYS_NODISCARD SizeI
      Size(img::ImageOrientation orientation = img::ImageOrientation::Orientation::FromImage) const noexcept;

    /// @brief The size of the pixels, laid out as drawn with @p orientation.
    KRYS_NODISCARD SizeI SourceSize(
      img::ImageOrientation orientation = img::ImageOrientation::Orientation::FromImage) const noexcept;

    KRYS_NODISCARD bool HasDensityCorrectedSize() const noexcept
    {
      return DensityCorrectedSize().has_value();
    }

    KRYS_NODISCARD img::ImageOrientation Orientation() const noexcept
    {
      return PrimaryImageFrame().Orientation();
    }

    KRYS_NODISCARD uint32 FrameCount() const noexcept
    {
      return static_cast<uint32>(_frames.size());
    }

    /// @brief The colour of an image of one pixel in one frame; null for any other.
    KRYS_NODISCARD Maybe<Colour> SinglePixelSolidColor() noexcept;

    KRYS_NODISCARD utf8_string FilenameExtension() const noexcept;

    KRYS_NODISCARD utf8_string AccessibilityDescription() const noexcept;

    KRYS_NODISCARD Maybe<PointI> HotSpot() const noexcept;

    void Dump(TextStream &) noexcept;

  private:
    BitmapImageSource(BitmapImage &, img::AlphaOption, img::GammaAndColorProfileOption) noexcept;

    // State
    KRYS_NODISCARD ImageFrameAnimator *FrameAnimator() const noexcept;

    KRYS_NODISCARD BitmapImage *Image() const noexcept;

    KRYS_NODISCARD RefPtr<ImageObserver> GetImageObserver() const noexcept;

    // Encoded and decoded data
    KRYS_NODISCARD img::EncodedDataStatus GetEncodedDataStatus() const noexcept;

    /// @brief Whether the decoder knows the image's size, so its metadata can be read.
    KRYS_NODISCARD bool IsSizeAvailable() const noexcept
    {
      return GetEncodedDataStatus() >= img::EncodedDataStatus::SizeAvailable;
    }

    img::EncodedDataStatus SetData(SharedBuffer *, bool allDataReceived) noexcept;

    void EncodedDataStatusChanged(img::EncodedDataStatus) noexcept;

    void ResetData() noexcept;

    KRYS_NODISCARD uint32 DecodedSize() const noexcept
    {
      return _decodedSize;
    }

    void DecodedSizeChanged(int64 decodedSize) noexcept;

    void DecodedSizeIncreased(uint32 decodedSize) noexcept;

    void DecodedSizeDecreased(uint32 decodedSize) noexcept;

    void DecodedSizeReset(uint32 decodedSize) noexcept;

    KRYS_NODISCARD bool CanDestroyDecodedData() const noexcept;

    void ClearFrameBufferCache() noexcept;

    // Animation
    bool StartAnimation(DecodingMode) noexcept;

    KRYS_NODISCARD bool IsAnimationAllowed() const noexcept;

    KRYS_NODISCARD img::RepetitionCount GetRepetitionCount() const noexcept;

    // Decoding
    /// @brief Whether the frame at @p index is being decoded on the work queue: drawing it waits for that
    /// frame rather than decode it twice.
    KRYS_NODISCARD bool IsPendingDecodingAtIndex(uint32 index) const noexcept;

    KRYS_NODISCARD ImageFrameWorkQueue &FrameWorkQueue() const noexcept;

    /// @brief Whether frames can decode on the host's work queue: it has one, and all the data has arrived.
    KRYS_NODISCARD bool CanDecodeAsynchronously() const noexcept;

    /// @brief A decoder of the work queue's own, over all the image's data; null if there's none to decode.
    KRYS_NODISCARD RefPtr<img::ImageDecoder> CreateWorkQueueDecoder() const noexcept;

    img::DecodingStatus RequestNativeImageAtIndex(uint32 index, ImageAnimatingState) noexcept;

    img::DecodingStatus RequestNativeImageAtIndexIfNeeded(uint32 index, ImageAnimatingState) noexcept;

    void CallDecodeCallbacks(img::DecodingStatus) noexcept;

    void ImageFrameAtIndexAvailable(uint32 index, ImageAnimatingState, img::DecodingStatus) noexcept;

    void ImageFrameDecodeAtIndexHasFinished(uint32 index, ImageAnimatingState, img::DecodingStatus) noexcept;

    /// @brief The frame at @p index was decoded on the work queue as @p nativeImage, or failed to (null).
    void ImageFrameDecodeAtIndexHasFinished(uint32 index, ImageAnimatingState,
                                            RefPtr<NativeImage> &&nativeImage) noexcept;

    // ImageFrame
    KRYS_NODISCARD uint32 PrimaryFrameIndex() const noexcept
    {
      // Every format's primary frame is its first.
      return 0;
    }

    /// @brief The primary frame, for the image's metadata: as it is once it has its metadata (which comes
    /// from the image's header, so doesn't change as the rest arrives), so asking doesn't throw away a partly
    /// decoded image.
    const ImageFrame &PrimaryImageFrame() const noexcept;

    void CacheMetadataAtIndex(uint32 index) noexcept;

    void CacheNativeImageAtIndex(uint32 index, DecodingMode, Ref<NativeImage> &&) noexcept;

    KRYS_NODISCARD const ImageFrame &FrameAtIndex(uint32 index) const noexcept;

    const ImageFrame &FrameAtIndexCacheIfNeeded(uint32 index) noexcept;

    KRYS_NODISCARD img::DecodingStatus FrameDecodingStatusAtIndex(uint32 index) noexcept;

    KRYS_NODISCARD img::ImageOrientation FrameOrientationAtIndex(uint32 index) noexcept;

    // NativeImage
    void DestroyNativeImageAtIndex(uint32 index) noexcept;

    /// @brief The frame at @p index, decoded now if it isn't yet.
    KRYS_NODISCARD Expected<Ref<NativeImage>, img::DecodingStatus>
      NativeImageAtIndexCacheIfNeeded(uint32 index) noexcept;

    KRYS_NODISCARD Expected<Ref<NativeImage>, img::DecodingStatus>
      NativeImageAtIndexRequestIfNeeded(uint32 index) noexcept;

    KRYS_NODISCARD Expected<Ref<NativeImage>, img::DecodingStatus>
      NativeImageAtIndexForDrawing(uint32 index, DecodingMode) noexcept;

    /// @brief The frame at @p index laid out as drawn with the orientation and, if
    /// @p scaleToDensityCorrectedSize, resampled to the density-corrected size.
    KRYS_NODISCARD RefPtr<NativeImage>
      PreTransformedNativeImageAtIndex(uint32 index, img::ImageOrientation,
                                       bool scaleToDensityCorrectedSize = true) noexcept;

    // Image metadata
    KRYS_NODISCARD Maybe<SizeI> DensityCorrectedSize() const noexcept
    {
      return PrimaryImageFrame().DensityCorrectedSize();
    }

    KRYS_NODISCARD bool HasSolidColor() noexcept;
  };
}
