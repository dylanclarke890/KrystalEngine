/*
 * Copyright (C) 2021-2022 Apple Inc. All rights reserved.
 * Copyright (C) 2022-2024 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Graphics/ImageBuffers/PixelBuffer.hpp"
#include "Krystal.Core/Assert.hpp"
#include <cstring>
#include <limits>

namespace krys::web
{
  namespace
  {
    KRYS_NODISCARD Maybe<uint32> MustFitInInt32(uint64 value) noexcept
    {
      if (value > static_cast<uint64>(std::numeric_limits<int32>::max()))
      {
        return {};
      }
      return static_cast<uint32>(value);
    }

    KRYS_NODISCARD uint64 ComputeRawPixelCount(const SizeI &size) noexcept
    {
      if (size.Width() < 0 || size.Height() < 0)
      {
        return std::numeric_limits<uint64>::max();
      }
      return static_cast<uint64>(size.Width()) * static_cast<uint64>(size.Height());
    }

    KRYS_NODISCARD uint64 ComputeRawPixelComponentCount(img::PixelFormat pixelFormat,
                                                        const SizeI &size) noexcept
    {
      krys_debug_assert(PixelBuffer::SupportedPixelFormat(pixelFormat));
      const auto pixels = ComputeRawPixelCount(size);
      if (pixels > std::numeric_limits<uint64>::max() / PixelBuffer::ComponentsPerPixel(pixelFormat))
      {
        return std::numeric_limits<uint64>::max();
      }
      return pixels * PixelBuffer::ComponentsPerPixel(pixelFormat);
    }
  }

  bool PixelBuffer::SupportedPixelFormat(img::PixelFormat pixelFormat) noexcept
  {
    switch (pixelFormat)
    {
      case img::PixelFormat::RGBA8:
      case img::PixelFormat::BGRA8: return true;
      case img::PixelFormat::BGRX8: return false;
    }
    return false;
  }

  Maybe<uint32> PixelBuffer::ComputePixelCount(const SizeI &size) noexcept
  {
    return MustFitInInt32(ComputeRawPixelCount(size));
  }

  Maybe<uint32> PixelBuffer::ComputePixelComponentCount(img::PixelFormat pixelFormat,
                                                        const SizeI &size) noexcept
  {
    return MustFitInInt32(ComputeRawPixelComponentCount(pixelFormat, size));
  }

  Maybe<uint32> PixelBuffer::ComputeBufferSize(img::PixelFormat pixelFormat, const SizeI &size) noexcept
  {
    const auto components = ComputeRawPixelComponentCount(pixelFormat, size);
    if (components > std::numeric_limits<uint64>::max() / BytesPerPixelComponent(pixelFormat))
    {
      return {};
    }
    return MustFitInInt32(components * BytesPerPixelComponent(pixelFormat));
  }

  Ref<PixelBuffer> PixelBuffer::Create(const img::PixelBufferFormat &format, const SizeI &size,
                                       dom::Uint8ClampedArray &data) noexcept
  {
    krys_assert(SupportedPixelFormat(format.Format));
    return AdoptRef(*new PixelBuffer(format, size, ShareRef(data)));
  }

  Maybe<Ref<PixelBuffer>> PixelBuffer::Create(const img::PixelBufferFormat &format, const SizeI &size,
                                              Span<const uint8> data) noexcept
  {
    if (!SupportedPixelFormat(format.Format))
    {
      krys_debug_assert(false);
      return {};
    }
    auto computedBufferSize = ComputeBufferSize(format.Format, size);
    if (!computedBufferSize || data.size_bytes() != *computedBufferSize)
    {
      krys_debug_assert(false);
      return {};
    }
    return AdoptRef(*new PixelBuffer(format, size, dom::Uint8ClampedArray::Create(data)));
  }

  RefPtr<PixelBuffer> PixelBuffer::TryCreate(const img::PixelBufferFormat &format, const SizeI &size) noexcept
  {
    if (!SupportedPixelFormat(format.Format))
    {
      krys_debug_assert(false);
      return nullptr;
    }
    auto bufferSize = ComputeBufferSize(format.Format, size);
    if (!bufferSize)
    {
      return nullptr;
    }
    return AdoptRef(*new PixelBuffer(format, size, dom::Uint8ClampedArray::Create(*bufferSize)));
  }

  RefPtr<PixelBuffer> PixelBuffer::TryCreate(const img::PixelBufferFormat &format, const SizeI &size,
                                             Ref<dom::Uint8ClampedArray> data) noexcept
  {
    if (!SupportedPixelFormat(format.Format))
    {
      krys_debug_assert(false);
      return nullptr;
    }
    auto bufferSize = ComputeBufferSize(format.Format, size);
    if (!bufferSize || *bufferSize != data->ByteLength())
    {
      return nullptr;
    }
    return AdoptRef(*new PixelBuffer(format, size, krys::move(data)));
  }

  PixelBuffer::PixelBuffer(const img::PixelBufferFormat &format, const SizeI &size,
                           Ref<dom::Uint8ClampedArray> data) noexcept
      : _format(format), _size(size), _data(krys::move(data))
  {
    krys_assert(ComputeBufferSize(format.Format, size).value_or(0u) <= _data->ByteLength());
  }

  PixelBuffer::~PixelBuffer() noexcept = default;

  bool PixelBuffer::SetRange(Span<const uint8> data, size_t byteOffset) noexcept
  {
    if (byteOffset > Bytes().size() || data.size() > Bytes().size() - byteOffset)
    {
      return false;
    }
    if (!data.empty())
    {
      std::memmove(Bytes().data() + byteOffset, data.data(), data.size());
    }
    return true;
  }

  bool PixelBuffer::ZeroRange(size_t byteOffset, size_t rangeByteLength) noexcept
  {
    if (byteOffset > Bytes().size() || rangeByteLength > Bytes().size() - byteOffset)
    {
      return false;
    }
    if (rangeByteLength)
    {
      std::memset(Bytes().data() + byteOffset, 0, rangeByteLength);
    }
    return true;
  }

  uint8 PixelBuffer::Item(size_t index) const noexcept
  {
    krys_assert(index < Bytes().size());
    return Bytes()[index];
  }

  void PixelBuffer::Set(size_t index, double value) noexcept
  {
    krys_assert(index < Bytes().size());
    Bytes()[index] = dom::Uint8ClampedArray::ToNativeFromDouble(value);
  }
}
