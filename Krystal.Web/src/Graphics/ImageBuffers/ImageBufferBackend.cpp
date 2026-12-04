/*
 * Copyright (C) 2020-2024 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Graphics/ImageBuffers/ImageBufferBackend.hpp"
#include "Krystal.Colour/DestinationColourSpace.hpp"
#include "Krystal.Image/Bitmap.hpp"
#include "Krystal.Image/PixelBufferConversion.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContextStateSaver.hpp"
#include "Krystal.Web/Graphics/ImageBuffers/PixelBuffer.hpp"
#include "Krystal.Web/Graphics/Images/ImagePaintingOptions.hpp"
#include "Krystal.Web/Graphics/Images/NativeImage.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerContentsDisplayDelegate.hpp"

namespace krys::web
{
  ImageBufferBackend::ImageBufferBackend(const Parameters &parameters) noexcept : _parameters(parameters)
  {
  }

  ImageBufferBackend::~ImageBufferBackend() noexcept = default;

  AffineTransform ImageBufferBackend::CalculateBaseTransform(const Parameters &parameters) noexcept
  {
    AffineTransform baseTransform;
    baseTransform.Scale(parameters.ResolutionScale);
    return baseTransform;
  }

  RefPtr<GraphicsLayerContentsDisplayDelegate>
    ImageBufferBackend::LayerContentsDisplayDelegate() const noexcept
  {
    return nullptr;
  }

  RefPtr<NativeImage> ImageBufferBackend::CopyNativeImage() noexcept
  {
    return nullptr;
  }

  RefPtr<NativeImage> ImageBufferBackend::CreateNativeImageReference() noexcept
  {
    return CopyNativeImage();
  }

  RefPtr<NativeImage> ImageBufferBackend::SinkIntoNativeImage() noexcept
  {
    return CreateNativeImageReference();
  }

  uint32 ImageBufferBackend::BytesPerRow() const noexcept
  {
    return static_cast<uint32>(Size().Width()) * PixelBuffer::BytesPerPixel(GetPixelFormat());
  }

  DestinationColourSpace ImageBufferBackend::ColorSpace() noexcept
  {
    return DestinationColourSpace::SRGB;
  }

  void ImageBufferBackend::GetPixelBuffer(const RectI &, PixelBuffer &destination) noexcept
  {
    destination.ZeroFill();
  }

  void ImageBufferBackend::PutPixelBuffer(const PixelBufferSourceView &sourcePixelBuffer,
                                          const RectI &sourceRect, const PointI &destinationPoint,
                                          AlphaPremultiplication) noexcept
  {
    RectI backendRect {{}, Size()};
    auto sourceRectClipped = Intersection({PointI::Zero(), sourcePixelBuffer.Size()}, sourceRect);
    auto destinationRect = sourceRectClipped;
    destinationRect.MoveBy(destinationPoint);
    if (sourceRect.X() < 0)
    {
      destinationRect.SetX(destinationRect.X() - sourceRect.X());
    }
    if (sourceRect.Y() < 0)
    {
      destinationRect.SetY(destinationRect.Y() - sourceRect.Y());
    }
    destinationRect.Intersect(backendRect);
    sourceRectClipped.SetSize(destinationRect.Size());
    if (destinationRect.IsEmpty())
    {
      return;
    }

    // The pixels are drawn as an image: premultiplied ARGB (BGRA in memory), the destination's size.
    auto bitmap = img::Bitmap::Create(destinationRect.Size(), AlphaPremultiplication::Premultiplied);
    auto pixels = bitmap->MutablePixels();
    auto sourceBytesPerPixel = PixelBuffer::BytesPerPixel(sourcePixelBuffer.Format().Format);
    auto sourceBytesPerRow = static_cast<uint32>(sourcePixelBuffer.Size().Width()) * sourceBytesPerPixel;
    img::ConstPixelBufferConversionView source {
      sourcePixelBuffer.Format(), sourceBytesPerRow,
      sourcePixelBuffer.Bytes().subspan(static_cast<size_t>(sourceRectClipped.Y()) * sourceBytesPerRow
                                        + static_cast<size_t>(sourceRectClipped.X()) * sourceBytesPerPixel)};
    img::PixelBufferConversionView destination {
      {AlphaPremultiplication::Premultiplied, img::PixelFormat::BGRA8, ColorSpace()},
      static_cast<uint32>(destinationRect.Width()) * 4u,
      {reinterpret_cast<uint8 *>(pixels.data()), pixels.size_bytes()}};
    img::ConvertImagePixels(source, destination, destinationRect.Size());

    auto image = NativeImage::Create(krys::move(bitmap));
    if (!image)
    {
      return;
    }

    auto &context = Context();
    GraphicsContextStateSaver stateSaver(context);
    context.SetTransform(CalculateBaseTransform(_parameters));
    context.ResetClip();
    context.SetAlpha(1);
    context.ClearDropShadow();
    context.SetImageInterpolationQuality(InterpolationQuality::DoNotInterpolate);
    context.Clip(RectF(destinationRect));
    context.DrawNativeImage(*image, RectF(destinationRect), RectF({}, SizeF(destinationRect.Size())),
                            ImagePaintingOptions(CompositeOperator::Copy));
  }

  void ImageBufferBackend::GetPixelBuffer(const RectI &sourceRect, Span<const uint8> sourceData,
                                          PixelBuffer &destinationPixelBuffer) noexcept
  {
    RectI backendRect {{}, Size()};
    auto sourceRectClipped = Intersection(backendRect, sourceRect);
    RectI destinationRect {PointI::Zero(), sourceRectClipped.Size()};

    if (sourceRect.X() < 0)
    {
      destinationRect.SetX(-sourceRect.X());
    }

    if (sourceRect.Y() < 0)
    {
      destinationRect.SetY(-sourceRect.Y());
    }

    if (destinationRect.Size() != sourceRect.Size())
    {
      destinationPixelBuffer.ZeroFill();
    }
    if (destinationRect.IsEmpty())
    {
      return;
    }

    auto sourcePixelFormat = GetPixelFormat();
    uint32 sourceBytesPerRow = BytesPerRow();
    img::ConstPixelBufferConversionView source {
      {AlphaPremultiplication::Premultiplied, sourcePixelFormat, ColorSpace()},
      sourceBytesPerRow,
      sourceData.subspan(static_cast<size_t>(sourceRectClipped.Y()) * sourceBytesPerRow
                         + static_cast<size_t>(sourceRectClipped.X())
                             * PixelBuffer::BytesPerPixel(sourcePixelFormat))};

    auto destinationBytesPerPixel = PixelBuffer::BytesPerPixel(destinationPixelBuffer.Format().Format);
    auto destinationBytesPerRow = static_cast<uint32>(sourceRect.Width()) * destinationBytesPerPixel;
    size_t offset = static_cast<size_t>(destinationRect.Y()) * destinationBytesPerRow
                    + static_cast<size_t>(destinationRect.X()) * destinationBytesPerPixel;
    if (offset > destinationPixelBuffer.Bytes().size())
    {
      return;
    }

    img::PixelBufferConversionView destination {destinationPixelBuffer.Format(), destinationBytesPerRow,
                                                destinationPixelBuffer.Bytes().subspan(offset)};

    img::ConvertImagePixels(source, destination, destinationRect.Size());
  }

  void ImageBufferBackend::PutPixelBuffer(const PixelBufferSourceView &sourcePixelBuffer,
                                          const RectI &sourceRect, const PointI &destinationPoint,
                                          AlphaPremultiplication destinationAlphaFormat,
                                          Span<uint8> destinationData) noexcept
  {
    RectI backendRect {{}, Size()};
    auto sourceRectClipped = Intersection({PointI::Zero(), sourcePixelBuffer.Size()}, sourceRect);
    auto destinationRect = sourceRectClipped;
    destinationRect.MoveBy(destinationPoint);

    if (sourceRect.X() < 0)
    {
      destinationRect.SetX(destinationRect.X() - sourceRect.X());
    }

    if (sourceRect.Y() < 0)
    {
      destinationRect.SetY(destinationRect.Y() - sourceRect.Y());
    }

    destinationRect.Intersect(backendRect);
    sourceRectClipped.SetSize(destinationRect.Size());
    if (destinationRect.IsEmpty())
    {
      return;
    }

    auto sourceBytesPerPixel = PixelBuffer::BytesPerPixel(sourcePixelBuffer.Format().Format);
    auto sourceBytesPerRow = static_cast<uint32>(sourcePixelBuffer.Size().Width()) * sourceBytesPerPixel;

    img::ConstPixelBufferConversionView source {
      sourcePixelBuffer.Format(), sourceBytesPerRow,
      sourcePixelBuffer.Bytes().subspan(static_cast<size_t>(sourceRectClipped.Y()) * sourceBytesPerRow
                                        + static_cast<size_t>(sourceRectClipped.X()) * sourceBytesPerPixel)};

    auto destinationPixelFormat = GetPixelFormat();
    uint32 destinationBytesPerRow = BytesPerRow();

    img::PixelBufferConversionView destination {
      {destinationAlphaFormat, destinationPixelFormat, ColorSpace()},
      destinationBytesPerRow,
      destinationData.subspan(static_cast<size_t>(destinationRect.Y()) * destinationBytesPerRow
                              + static_cast<size_t>(destinationRect.X())
                                  * PixelBuffer::BytesPerPixel(destinationPixelFormat))};

    img::ConvertImagePixels(source, destination, destinationRect.Size());
  }
}
