/*
 * Copyright (C) 2016-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Graphics/Images/BitmapImageSource.hpp"
#include "Krystal.Core/Strings/TextStream.hpp"
#include "Krystal.Core/Types/SharedBuffer.hpp"
#include "Krystal.Image/Bitmap.hpp"
#include "Krystal.Image/ImageDecoder.hpp"
#include "Krystal.Web/Graphics/Images/BitmapImage.hpp"
#include "Krystal.Web/Graphics/Images/ImageObserver.hpp"
#include <limits>

namespace krys::web
{
  Ref<BitmapImageSource>
    BitmapImageSource::Create(BitmapImage &bitmapImage, img::AlphaOption alphaOption,
                              img::GammaAndColorProfileOption gammaAndColorProfileOption) noexcept
  {
    return AdoptRef(*new BitmapImageSource(bitmapImage, alphaOption, gammaAndColorProfileOption));
  }

  BitmapImageSource::BitmapImageSource(BitmapImage &bitmapImage, img::AlphaOption alphaOption,
                                       img::GammaAndColorProfileOption gammaAndColorProfileOption) noexcept
      : _bitmapImage(CreateWeakPtr(&bitmapImage)), _alphaOption(alphaOption),
        _gammaAndColorProfileOption(gammaAndColorProfileOption)
  {
  }

  img::EncodedDataStatus BitmapImageSource::GetEncodedDataStatus() const noexcept
  {
    return _decoder ? _decoder->GetEncodedDataStatus() : img::EncodedDataStatus::Unknown;
  }

  img::RepetitionCount BitmapImageSource::GetRepetitionCount() const noexcept
  {
    return IsSizeAvailable() ? _decoder->GetRepetitionCount() : img::RepetitionCountNone;
  }

  utf8_string BitmapImageSource::FilenameExtension() const noexcept
  {
    return IsSizeAvailable() ? _decoder->FilenameExtension() : utf8_string();
  }

  utf8_string BitmapImageSource::AccessibilityDescription() const noexcept
  {
    return IsSizeAvailable() ? _decoder->AccessibilityDescription() : utf8_string();
  }

  Maybe<PointI> BitmapImageSource::HotSpot() const noexcept
  {
    return IsSizeAvailable() ? _decoder->HotSpot() : null;
  }

  SizeI BitmapImageSource::Size(img::ImageOrientation orientation) const noexcept
  {
    auto densityCorrectedSize = DensityCorrectedSize();
    if (!densityCorrectedSize)
    {
      return SourceSize(orientation);
    }

    if (orientation == img::ImageOrientation::Orientation::FromImage)
    {
      orientation = Orientation();
    }

    return orientation.UsesWidthAsHeight() ? densityCorrectedSize->TransposedSize() : *densityCorrectedSize;
  }

  SizeI BitmapImageSource::SourceSize(img::ImageOrientation orientation) const noexcept
  {
    // The decoder can know the size before it knows any frames.
    auto size = _decoder && _frames.empty() ? _decoder->Size() : PrimaryImageFrame().Size();

    if (orientation == img::ImageOrientation::Orientation::FromImage)
    {
      orientation = Orientation();
    }

    return orientation.UsesWidthAsHeight() ? size.TransposedSize() : size;
  }

  bool BitmapImageSource::HasSolidColor() noexcept
  {
    return Size() == SizeI(1, 1) && FrameCount() == 1;
  }

  Maybe<Colour> BitmapImageSource::SinglePixelSolidColor() noexcept
  {
    if (!HasSolidColor())
    {
      return null;
    }

    auto nativeImage = PrimaryNativeImage();
    return nativeImage ? nativeImage->SinglePixelSolidColor() : null;
  }

  BitmapImageSource::~BitmapImageSource() noexcept
  {
    // A frame still being decoded is dropped when it arrives.
    if (_workQueue)
    {
      _workQueue->Detach();
    }
  }

  ImageFrameWorkQueue &BitmapImageSource::FrameWorkQueue() const noexcept
  {
    if (!_workQueue)
    {
      _workQueue = ImageFrameWorkQueue::Create(const_cast<BitmapImageSource &>(*this));
    }
    return *_workQueue;
  }

  bool BitmapImageSource::CanDecodeAsynchronously() const noexcept
  {
    return _allDataReceived && _bitmapImage && _bitmapImage->Data() && ImageFrameWorkQueue::HostWorkQueue();
  }

  BitmapImage *BitmapImageSource::Image() const noexcept
  {
    return _bitmapImage.get();
  }

  RefPtr<img::ImageDecoder> BitmapImageSource::CreateWorkQueueDecoder() const noexcept
  {
    auto *data = _bitmapImage ? _bitmapImage->Data() : nullptr;
    if (!data || !_allDataReceived)
    {
      return nullptr;
    }
    auto decoder = img::ImageDecoder::Create(*data, _alphaOption, _gammaAndColorProfileOption);
    if (decoder)
    {
      decoder->SetData(*data, true);
    }
    return decoder;
  }

  void BitmapImageSource::EncodedDataStatusChanged(img::EncodedDataStatus status) noexcept
  {
    krys_debug_assert(_decoder);

    if (status >= img::EncodedDataStatus::SizeAvailable)
    {
      _frames.resize(_decoder->FrameCount());
      _frames.shrink_to_fit();
    }

    if (auto imageObserver = GetImageObserver())
    {
      imageObserver->EncodedDataStatusChanged(*_bitmapImage, status);
    }
  }

  img::EncodedDataStatus BitmapImageSource::DataChanged(SharedBuffer *data, bool allDataReceived) noexcept
  {
    // The work queue's decoder has the old data.
    if (_workQueue)
    {
      _workQueue->Stop();
    }

    auto status = SetData(data, allDataReceived);
    if (status < img::EncodedDataStatus::TypeAvailable)
    {
      return status;
    }

    EncodedDataStatusChanged(status);
    return status;
  }

  void BitmapImageSource::DestroyDecodedData(bool destroyAll) noexcept
  {
    bool canDestroyDecodedData = destroyAll && CanDestroyDecodedData();

    uint32 primaryFrameIndex = PrimaryFrameIndex();
    uint32 currentFrameIndex = CurrentFrameIndex();
    uint32 decodedSize = 0;

    for (uint32 index = 0, framesSize = static_cast<uint32>(_frames.size()); index < framesSize; ++index)
    {
      if (!canDestroyDecodedData && (index == primaryFrameIndex || index == currentFrameIndex))
      {
        continue;
      }

      if (!destroyAll && index > currentFrameIndex)
      {
        break;
      }

      decodedSize += _frames[index].ClearImage();
    }

    DecodedSizeReset(decodedSize);

    // There's no need to throw away the decoder unless we're explicitly asked
    // to destroy all of the frames.
    if (destroyAll)
    {
      ResetData();
    }
    else
    {
      ClearFrameBufferCache();
    }
  }

  void BitmapImageSource::DecodedSizeChanged(int64 decodedSize) noexcept
  {
    if (!decodedSize)
    {
      return;
    }

    if (auto imageObserver = GetImageObserver())
    {
      imageObserver->DecodedSizeChanged(*_bitmapImage, decodedSize);
    }
  }

  void BitmapImageSource::DecodedSizeIncreased(uint32 decodedSize) noexcept
  {
    if (!decodedSize)
    {
      return;
    }

    _decodedSize += decodedSize;
    DecodedSizeChanged(decodedSize);
  }

  void BitmapImageSource::DecodedSizeDecreased(uint32 decodedSize) noexcept
  {
    if (!decodedSize)
    {
      return;
    }

    krys_debug_assert(_decodedSize >= decodedSize);
    _decodedSize -= decodedSize;
    DecodedSizeChanged(-static_cast<int64>(decodedSize));
  }

  void BitmapImageSource::DecodedSizeReset(uint32 decodedSize) noexcept
  {
    krys_debug_assert(_decodedSize >= decodedSize);
    _decodedSize -= decodedSize;
    DecodedSizeChanged(-static_cast<int64>(decodedSize));
  }

  void BitmapImageSource::DestroyNativeImageAtIndex(uint32 index) noexcept
  {
    if (index >= _frames.size())
    {
      return;
    }

    DecodedSizeDecreased(_frames[index].ClearImage());
  }

  bool BitmapImageSource::CanDestroyDecodedData() const noexcept
  {
    // Small image should be decoded synchronously. Deleting its decoded frame is fine.
    if (!IsLargeForDecoding())
    {
      return true;
    }

    if (auto imageObserver = GetImageObserver())
    {
      return imageObserver->CanDestroyDecodedData(*_bitmapImage);
    }

    return true;
  }

  void BitmapImageSource::ClearFrameBufferCache() noexcept
  {
    if (!_decoder)
    {
      return;
    }

    _decoder->ClearFrameBufferCache(CurrentFrameIndex());
  }

  img::EncodedDataStatus BitmapImageSource::SetData(SharedBuffer *data, bool allDataReceived) noexcept
  {
    if (!data)
    {
      return img::EncodedDataStatus::Unknown;
    }

    if (!_decoder)
    {
      _decoder = img::ImageDecoder::Create(*data, _alphaOption, _gammaAndColorProfileOption);
      if (!_decoder)
      {
        return img::EncodedDataStatus::Unknown;
      }
    }

    _decoder->SetData(*data, allDataReceived);
    _allDataReceived = allDataReceived;
    return GetEncodedDataStatus();
  }

  void BitmapImageSource::ResetData() noexcept
  {
    _decoder = nullptr;

    if (_bitmapImage)
    {
      (void)SetData(_bitmapImage->Data(), _allDataReceived);
    }
  }

  ImageFrameAnimator *BitmapImageSource::FrameAnimator() const noexcept
  {
    if (_frameAnimator)
    {
      return _frameAnimator.get();
    }

    // Number of frames can only be known for sure when loading the image is complete.
    if (GetEncodedDataStatus() != img::EncodedDataStatus::Complete)
    {
      return nullptr;
    }

    if (!IsAnimated())
    {
      return nullptr;
    }

    _frameAnimator = CreateUnique<ImageFrameAnimator>(const_cast<BitmapImageSource &>(*this));
    return _frameAnimator.get();
  }

  void BitmapImageSource::StartAnimation() noexcept
  {
    // A frame's duration is known once it's decoded, so the frame shown first is decoded before its timer
    // starts, as drawing it would.
    if (IsAnimated())
    {
      (void)CurrentNativeImage();
    }
    (void)StartAnimation(DecodingMode::Synchronous);
  }

  bool BitmapImageSource::StartAnimation(DecodingMode decodingMode) noexcept
  {
    auto *frameAnimator = FrameAnimator();
    if (!frameAnimator)
    {
      return false;
    }

    return frameAnimator->StartAnimation(decodingMode);
  }

  void BitmapImageSource::StopAnimation() noexcept
  {
    if (!_frameAnimator || !_frameAnimator->IsAnimating())
    {
      return;
    }

    _frameAnimator->StopAnimation();
    StopDecodingWorkQueue();
  }

  void BitmapImageSource::ResetAnimation() noexcept
  {
    if (!_frameAnimator)
    {
      return;
    }

    _frameAnimator->ResetAnimation();
  }

  bool BitmapImageSource::IsAnimating() const noexcept
  {
    return _frameAnimator && _frameAnimator->IsAnimating();
  }

  bool BitmapImageSource::HasEverAnimated() const noexcept
  {
    return _frameAnimator && _frameAnimator->HasEverAnimated();
  }

  bool BitmapImageSource::IsAnimated() const noexcept
  {
    return FrameCount() > 1 && GetRepetitionCount() != img::RepetitionCountNone;
  }

  bool BitmapImageSource::IsAnimationAllowed() const noexcept
  {
    if (_frameAnimator && !_frameAnimator->IsAnimationAllowed())
    {
      return false;
    }

    // ImageObserver may disallow animation.
    if (auto imageObserver = GetImageObserver())
    {
      return imageObserver->AllowsAnimation(*_bitmapImage);
    }

    return true;
  }

  bool BitmapImageSource::IsLargeForDecoding() const noexcept
  {
    constexpr uint64 KB = 1'024;
    auto sizeInBytes = Size(img::ImageOrientation::Orientation::None).UnclampedArea() * sizeof(uint32);
    return sizeInBytes > (IsAnimated() ? 100 * KB : 500 * KB);
  }

  void BitmapImageSource::StopDecodingWorkQueue() noexcept
  {
    if (!_workQueue || !_workQueue->IsIdle())
    {
      return;
    }

    _workQueue->Stop();
  }

  bool BitmapImageSource::IsPendingDecodingAtIndex(uint32 index) const noexcept
  {
    return _workQueue && _workQueue->IsPendingDecodingAtIndex(index);
  }

  void BitmapImageSource::Decode(Func<void(img::DecodingStatus)> &&decodeCallback) noexcept
  {
    _decodeCallbacks.push_back(krys::move(decodeCallback));
    uint32 index = CurrentFrameIndex();

    if (IsPendingDecodingAtIndex(index))
    {
      return;
    }

    bool hasCompleteNativeImage = FrameAtIndex(index).HasCompleteNativeImage();

    auto *frameAnimator = FrameAnimator();
    if (frameAnimator && (frameAnimator->HasEverAnimated() || hasCompleteNativeImage))
    {
      // startAnimation() always decodes the nextFrame which is currentFrameIndex + 1.
      // If primaryFrameIndex = 0, then the sequence of decoding is { 1, 2, .., n, 0, 1, ...}.
      if (StartAnimation(DecodingMode::Asynchronous))
      {
        // Frames decode as they're drawn, so the current one is as decoded as it will be.
        CallDecodeCallbacks(FrameDecodingStatusAtIndex(index));
        return;
      }
    }

    if (!hasCompleteNativeImage && CanDecodeAsynchronously())
    {
      (void)RequestNativeImageAtIndex(index, ImageAnimatingState::No);
      return;
    }

    // Without the work queue, the frame decodes now, and the callbacks are called before this returns.
    auto nativeImage = NativeImageAtIndexCacheIfNeeded(index);
    CallDecodeCallbacks(nativeImage ? FrameDecodingStatusAtIndex(index) : img::DecodingStatus::Invalid);
  }

  void BitmapImageSource::CallDecodeCallbacks(img::DecodingStatus status) noexcept
  {
    if (_decodeCallbacks.empty())
    {
      return;
    }
    auto decodeCallbacks = krys::move(_decodeCallbacks);
    _decodeCallbacks.clear();
    for (auto &decodeCallback : decodeCallbacks)
    {
      decodeCallback(status);
    }
  }

  void BitmapImageSource::ImageFrameAtIndexAvailable(uint32 index, ImageAnimatingState animatingState,
                                                     img::DecodingStatus decodingStatus) noexcept
  {
    krys_debug_assert(index < FrameCount());
    (void)index;

    // Decode callbacks have to called regardless of the decoding status.
    // Decoding promises have to resolved or rejected.
    CallDecodeCallbacks(decodingStatus);

    if (decodingStatus == img::DecodingStatus::Invalid)
    {
      return;
    }

    if (auto imageObserver = GetImageObserver())
    {
      imageObserver->ImageFrameAvailable(*_bitmapImage, animatingState, nullptr, decodingStatus);
    }
  }

  void BitmapImageSource::ImageFrameDecodeAtIndexHasFinished(uint32 index, ImageAnimatingState animatingState,
                                                             img::DecodingStatus decodingStatus) noexcept
  {
    // Depending on its timer, the animator may call or postpone calling imageFrameAvailable().
    if (_frameAnimator
        && _frameAnimator->ImageFrameDecodeAtIndexHasFinished(index, animatingState, decodingStatus))
    {
      return;
    }

    ImageFrameAtIndexAvailable(index, animatingState, decodingStatus);
  }

  void BitmapImageSource::ImageFrameDecodeAtIndexHasFinished(uint32 index, ImageAnimatingState animatingState,
                                                             RefPtr<NativeImage> &&nativeImage) noexcept
  {
    krys_debug_assert(index < _frames.size());

    if (!nativeImage || !_decoder)
    {
      DestroyNativeImageAtIndex(index);
      ImageFrameDecodeAtIndexHasFinished(index, animatingState, img::DecodingStatus::Invalid);
    }
    else
    {
      Ref<NativeImage> image = krys::move(nativeImage);
      CacheNativeImageAtIndex(index, DecodingMode::Asynchronous, krys::move(image));
      ImageFrameDecodeAtIndexHasFinished(index, animatingState, FrameDecodingStatusAtIndex(index));
    }

    // Do not leave any decoding work queue idle for static images.
    if (animatingState == ImageAnimatingState::No)
    {
      StopDecodingWorkQueue();
    }
  }

  uint32 BitmapImageSource::CurrentFrameIndex() const noexcept
  {
    return _frameAnimator ? _frameAnimator->CurrentFrameIndex() : PrimaryFrameIndex();
  }

  void BitmapImageSource::CacheMetadataAtIndex(uint32 index) noexcept
  {
    krys_debug_assert(_decoder);

    if (index >= _frames.size())
    {
      return;
    }

    auto &frame = _frames[index];

    frame._size = _decoder->FrameSizeAtIndex(index);
    frame._densityCorrectedSize = _decoder->FrameDensityCorrectedSizeAtIndex(index);
    frame._hasAlpha = _decoder->FrameHasAlphaAtIndex(index);
    frame._orientation = _decoder->FrameOrientationAtIndex(index);
    frame._decodingStatus =
      _decoder->FrameIsCompleteAtIndex(index) ? img::DecodingStatus::Complete : img::DecodingStatus::Partial;

    if (GetRepetitionCount())
    {
      frame._duration = _decoder->FrameDurationAtIndex(index);
    }
  }

  void BitmapImageSource::CacheNativeImageAtIndex(uint32 index, DecodingMode decodingMode,
                                                  Ref<NativeImage> &&nativeImage) noexcept
  {
    krys_debug_assert(_decoder);

    if (index >= _frames.size())
    {
      return;
    }

    DestroyNativeImageAtIndex(index);

    // Do not cache NativeImage if adding its sizeInBytes to MemoryCache will cause numerical overflow.
    auto sizeInBytes = nativeImage->Size().UnclampedArea() * sizeof(uint32);
    if (sizeInBytes + _decodedSize > std::numeric_limits<uint32>::max())
    {
      return;
    }

    auto &frame = _frames[index];
    frame._nativeImage = krys::move(nativeImage);
    frame._decodingMode = decodingMode;

    CacheMetadataAtIndex(index);
    DecodedSizeIncreased(frame.SizeInBytes());
  }

  const ImageFrame &BitmapImageSource::FrameAtIndex(uint32 index) const noexcept
  {
    if (index >= _frames.size())
    {
      return ImageFrame::DefaultFrame();
    }

    return _frames[index];
  }

  const ImageFrame &BitmapImageSource::PrimaryImageFrame() const noexcept
  {
    auto index = PrimaryFrameIndex();
    if (index < _frames.size() && _frames[index].HasMetadata())
    {
      return _frames[index];
    }
    // Reading the metadata fills the frame in.
    return const_cast<BitmapImageSource &>(*this).FrameAtIndexCacheIfNeeded(index);
  }

  const ImageFrame &BitmapImageSource::FrameAtIndexCacheIfNeeded(uint32 index) noexcept
  {
    if (!_decoder)
    {
      return ImageFrame::DefaultFrame();
    }

    if (index >= _frames.size())
    {
      return ImageFrame::DefaultFrame();
    }

    auto &frame = _frames[index];
    if (frame.IsComplete())
    {
      return frame;
    }

    DestroyNativeImageAtIndex(index);

    // Retrieve the metadata from ImageDecoder if the ImageFrame isn't complete.
    CacheMetadataAtIndex(index);
    return frame;
  }

  Expected<Ref<NativeImage>, img::DecodingStatus>
    BitmapImageSource::NativeImageAtIndexCacheIfNeeded(uint32 index) noexcept
  {
    if (!_decoder)
    {
      return Unexpected<img::DecodingStatus>(img::DecodingStatus::Invalid);
    }

    if (index >= _frames.size())
    {
      return Unexpected<img::DecodingStatus>(img::DecodingStatus::Invalid);
    }

    if (!FrameAtIndex(index).HasCompleteNativeImage())
    {
      RefPtr<NativeImage> nativeImage = NativeImage::Create(_decoder->CreateFrameImageAtIndex(index));
      if (!nativeImage)
      {
        return Unexpected<img::DecodingStatus>(img::DecodingStatus::Invalid);
      }

      CacheNativeImageAtIndex(index, DecodingMode::Synchronous, krys::move(nativeImage));
    }

    if (RefPtr<NativeImage> nativeImage = FrameAtIndex(index).GetNativeImage())
    {
      return krys::move(nativeImage);
    }

    return Unexpected<img::DecodingStatus>(img::DecodingStatus::Invalid);
  }

  img::DecodingStatus
    BitmapImageSource::RequestNativeImageAtIndex(uint32 index, ImageAnimatingState animatingState) noexcept
  {
    if (index >= _frames.size())
    {
      return img::DecodingStatus::Invalid;
    }

    FrameWorkQueue().Dispatch({index, animatingState});
    return img::DecodingStatus::Decoding;
  }

  img::DecodingStatus
    BitmapImageSource::RequestNativeImageAtIndexIfNeeded(uint32 index,
                                                         ImageAnimatingState animatingState) noexcept
  {
    if (index >= _frames.size())
    {
      return img::DecodingStatus::Invalid;
    }

    // Never decode the same frame twice on the work queue.
    if (IsPendingDecodingAtIndex(index))
    {
      return img::DecodingStatus::Decoding;
    }

    if (FrameAtIndex(index).HasCompleteNativeImage())
    {
      return img::DecodingStatus::Complete;
    }

    return RequestNativeImageAtIndex(index, animatingState);
  }

  Expected<Ref<NativeImage>, img::DecodingStatus>
    BitmapImageSource::NativeImageAtIndexRequestIfNeeded(uint32 index) noexcept
  {
    if (!_decoder)
    {
      return Unexpected<img::DecodingStatus>(img::DecodingStatus::Invalid);
    }

    auto status = RequestNativeImageAtIndexIfNeeded(index, ImageAnimatingState::No);
    if (status == img::DecodingStatus::Invalid || status == img::DecodingStatus::Decoding)
    {
      return Unexpected<img::DecodingStatus>(status);
    }

    if (RefPtr<NativeImage> nativeImage = FrameAtIndex(index).GetNativeImage())
    {
      return krys::move(nativeImage);
    }

    return Unexpected<img::DecodingStatus>(img::DecodingStatus::Invalid);
  }

  Expected<Ref<NativeImage>, img::DecodingStatus>
    BitmapImageSource::NativeImageAtIndexForDrawing(uint32 index, DecodingMode decodingMode) noexcept
  {
    // A frame on its way from the work queue is drawn when it arrives, rather than decoded twice.
    if (IsPendingDecodingAtIndex(index))
    {
      return Unexpected<img::DecodingStatus>(img::DecodingStatus::Decoding);
    }

    // If this is an animated image and the frame is not available, we have no
    // choice but to decode it synchronously. Otherwise, a flicker will happen.
    // Without the host's work queue, every frame decodes synchronously.
    if (decodingMode == DecodingMode::Asynchronous && !IsAnimated() && CanDecodeAsynchronously())
    {
      return NativeImageAtIndexRequestIfNeeded(index);
    }
    return NativeImageAtIndexCacheIfNeeded(index);
  }

  Expected<Ref<NativeImage>, img::DecodingStatus>
    BitmapImageSource::CurrentNativeImageForDrawing(DecodingMode decodingMode) noexcept
  {
    // The current frame decodes before the animation starts, so its duration (known once it's decoded) times
    // the frame; starting it asks the work queue for the next frame.
    auto nativeImage = NativeImageAtIndexForDrawing(CurrentFrameIndex(), decodingMode);
    (void)StartAnimation(decodingMode);
    return nativeImage;
  }

  RefPtr<NativeImage> BitmapImageSource::NativeImageAtIndex(uint32 index) noexcept
  {
    auto nativeImage = NativeImageAtIndexCacheIfNeeded(index);
    if (!nativeImage)
    {
      return nullptr;
    }
    return krys::move(*nativeImage);
  }

  RefPtr<NativeImage>
    BitmapImageSource::PreTransformedNativeImageAtIndex(uint32 index, img::ImageOrientation orientation,
                                                        bool scaleToDensityCorrectedSize) noexcept
  {
    RefPtr<NativeImage> nativeImage = NativeImageAtIndex(index);
    if (!nativeImage)
    {
      return nullptr;
    }

    auto size = Size();
    auto sourceSize = SourceSize();

    if (orientation == img::ImageOrientation::Orientation::FromImage)
    {
      orientation = FrameOrientationAtIndex(index);
    }

    if (orientation == img::ImageOrientation::Orientation::None
        && (size == sourceSize || !scaleToDensityCorrectedSize))
    {
      return nativeImage;
    }

    // Laid out as drawn with the orientation, then scaled to the density-corrected size.
    const auto *source = nativeImage->Bitmap();
    if (!source || source->Size().IsEmpty())
    {
      return nativeImage;
    }

    Ref<const img::Bitmap> bitmap = ShareRef(*source);
    if (orientation != img::ImageOrientation::Orientation::None)
    {
      bitmap = img::OrientedBitmap(*bitmap, orientation);
    }

    if (auto targetSize = Size(orientation);
        scaleToDensityCorrectedSize && targetSize != bitmap->Size() && !targetSize.IsEmpty())
    {
      bitmap = img::ScaledBitmap(*bitmap, targetSize);
    }
    return NativeImage::Create(krys::move(bitmap));
  }

  seconds BitmapImageSource::FrameDurationAtIndex(uint32 index) const noexcept
  {
    return const_cast<BitmapImageSource &>(*this).FrameAtIndexCacheIfNeeded(index).Duration();
  }

  img::ImageOrientation BitmapImageSource::FrameOrientationAtIndex(uint32 index) noexcept
  {
    return FrameAtIndexCacheIfNeeded(index).Orientation();
  }

  img::DecodingStatus BitmapImageSource::FrameDecodingStatusAtIndex(uint32 index) noexcept
  {
    return FrameAtIndexCacheIfNeeded(index).GetDecodingStatus();
  }

  RefPtr<ImageObserver> BitmapImageSource::GetImageObserver() const noexcept
  {
    return _bitmapImage ? _bitmapImage->GetImageObserver() : nullptr;
  }

  void BitmapImageSource::Dump(TextStream &ts) noexcept
  {
    if (_frameAnimator)
    {
      _frameAnimator->Dump(ts);
    }

    ts.DumpProperty(u8"size", Size());
    ts.DumpProperty(u8"density-corrected-size", DensityCorrectedSize());
    ts.DumpProperty(u8"primary-frame-index", PrimaryFrameIndex());
    ts.DumpProperty(u8"frame-count", FrameCount());
    ts.DumpProperty(u8"repetition-count", GetRepetitionCount());
    ts.DumpProperty(u8"filename-extension", FilenameExtension());
    ts.DumpProperty(u8"accessibility-description", AccessibilityDescription());

    ts.DumpProperty(u8"decoded-size", _decodedSize);
  }
}
