/*
 * Copyright (C) 2021-2022 Apple Inc. All rights reserved.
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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Image/PixelBufferFormat.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/Html/ImageData/Uint8ClampedArray.hpp"

namespace krys::web
{
  /// @brief Pixels of 8 bits a channel, whose bytes are a clamped byte array it can share (with an
  /// `ImageData`, say).
  /// @note For functions that source pixel buffers, see `PixelBufferSourceView`.
  class PixelBuffer final : public RefCounted<PixelBuffer>
  {
    KRYS_NON_COPY_MOVABLE(PixelBuffer);

  private:
    img::PixelBufferFormat _format;
    SizeI _size;
    Ref<dom::Uint8ClampedArray> _data;

  public:
    /// @brief A buffer whose bytes are @p data, which must be as long as @p size's pixels.
    KRYS_NODISCARD static Ref<PixelBuffer> Create(const img::PixelBufferFormat &, const SizeI &size,
                                                  dom::Uint8ClampedArray &data) noexcept;

    /// @brief A buffer holding a copy of @p data; empty if it's not as long as @p size's pixels.
    KRYS_NODISCARD static Maybe<Ref<PixelBuffer>> Create(const img::PixelBufferFormat &, const SizeI &size,
                                                         Span<const uint8> data) noexcept;

    /// @brief A buffer of @p size, all zero; null if it's too big.
    KRYS_NODISCARD static RefPtr<PixelBuffer> TryCreate(const img::PixelBufferFormat &,
                                                        const SizeI &size) noexcept;

    /// @brief A buffer whose bytes are @p data; null if it's not as long as @p size's pixels.
    KRYS_NODISCARD static RefPtr<PixelBuffer> TryCreate(const img::PixelBufferFormat &, const SizeI &size,
                                                        Ref<dom::Uint8ClampedArray> data) noexcept;

    ~PixelBuffer() noexcept;

    KRYS_NODISCARD static constexpr uint32 BytesPerPixelComponent(img::PixelFormat) noexcept
    {
      return 1;
    }

    KRYS_NODISCARD static constexpr uint32 ComponentsPerPixel(img::PixelFormat) noexcept
    {
      return 4;
    }

    KRYS_NODISCARD static constexpr uint32 BytesPerPixel(img::PixelFormat pixelFormat) noexcept
    {
      return BytesPerPixelComponent(pixelFormat) * ComponentsPerPixel(pixelFormat);
    }

    /// @brief The pixels in @p size; empty if they don't fit in an `int32`.
    KRYS_NODISCARD static Maybe<uint32> ComputePixelCount(const SizeI &size) noexcept;

    /// @brief The channels in @p size's pixels; empty if they don't fit in an `int32`.
    KRYS_NODISCARD static Maybe<uint32> ComputePixelComponentCount(img::PixelFormat,
                                                                   const SizeI &size) noexcept;

    /// @brief The bytes in @p size's pixels; empty if they don't fit in an `int32`.
    KRYS_NODISCARD static Maybe<uint32> ComputeBufferSize(img::PixelFormat, const SizeI &size) noexcept;

    KRYS_NODISCARD static bool SupportedPixelFormat(img::PixelFormat) noexcept;

    KRYS_NODISCARD const img::PixelBufferFormat &Format() const noexcept
    {
      return _format;
    }

    KRYS_NODISCARD const SizeI &Size() const noexcept
    {
      return _size;
    }

    KRYS_NODISCARD Span<uint8> Bytes() const noexcept
    {
      return const_cast<dom::Uint8ClampedArray &>(*_data).MutableSpan();
    }

    KRYS_NODISCARD dom::Uint8ClampedArray &Data() const noexcept
    {
      return const_cast<dom::Uint8ClampedArray &>(*_data);
    }

    /// @brief The bytes, shared: what's written to them after shows in the buffer too.
    KRYS_NODISCARD Ref<dom::Uint8ClampedArray> TakeData() noexcept
    {
      return _data;
    }

    bool SetRange(Span<const uint8> data, size_t byteOffset) noexcept;

    bool ZeroRange(size_t byteOffset, size_t rangeByteLength) noexcept;

    void ZeroFill() noexcept
    {
      ZeroRange(0, Bytes().size());
    }

    KRYS_NODISCARD uint8 Item(size_t index) const noexcept;

    void Set(size_t index, double value) noexcept;

  private:
    PixelBuffer(const img::PixelBufferFormat &, const SizeI &, Ref<dom::Uint8ClampedArray> data) noexcept;
  };

  /// @brief Type to use for functions that use the PixelBuffer data as source during the call, but do not
  /// store a reference to the object or modify the data.
  class PixelBufferSourceView
  {
  private:
    img::PixelBufferFormat _format;
    SizeI _size;
    Span<const uint8> _bytes;

  public:
    PixelBufferSourceView() = delete;

    PixelBufferSourceView(const PixelBuffer &pixelBuffer) noexcept
        : PixelBufferSourceView(pixelBuffer.Format(), pixelBuffer.Size(), pixelBuffer.Bytes())
    {
    }

    /// @brief A view of @p bytes as @p size pixels of @p format; empty if they're the wrong length or the
    /// format isn't supported.
    KRYS_NODISCARD static Maybe<PixelBufferSourceView>
      Create(const img::PixelBufferFormat &format, const SizeI &size, Span<const uint8> bytes) noexcept
    {
      if (!PixelBuffer::SupportedPixelFormat(format.Format))
      {
        return {};
      }
      auto bufferSize = PixelBuffer::ComputeBufferSize(format.Format, size);
      if (!bufferSize || bytes.size() != *bufferSize)
      {
        return {};
      }
      return PixelBufferSourceView(format, size, bytes);
    }

    KRYS_NODISCARD const img::PixelBufferFormat &Format() const noexcept
    {
      return _format;
    }

    KRYS_NODISCARD SizeI Size() const noexcept
    {
      return _size;
    }

    KRYS_NODISCARD Span<const uint8> Bytes() const noexcept
    {
      return _bytes;
    }

  private:
    PixelBufferSourceView(const img::PixelBufferFormat &format, const SizeI &size,
                          Span<const uint8> bytes) noexcept
        : _format(format), _size(size), _bytes(bytes)
    {
    }
  };
}
