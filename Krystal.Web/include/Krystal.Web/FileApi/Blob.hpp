/*
 * Copyright (C) 2010 Google Inc. All rights reserved.
 * Copyright (C) 2012-2024 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 *     * Redistributions of source code must retain the above copyright
 * notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above
 * copyright notice, this list of conditions and the following disclaimer
 * in the documentation and/or other materials provided with the
 * distribution.
 *     * Neither the name of Google Inc. nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/SharedBuffer.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Net/BlobData.hpp"
#include "Krystal.Web/Dom/Types/ExceptionOr.hpp"
#include "Krystal.Web/FileApi/BlobPropertyBag.hpp"

namespace krys::web
{
  class Document;

  template <typename T>
  class Promise;

  class Blob;

  /// @brief A part a blob is made from: bytes, another blob, or a string (encoded as UTF-8).
  using BlobPartVariant = Variant<List<uint8>, RefPtr<Blob>, utf8_string>;

  /// @brief Immutable bytes with a type: made from parts, or a file's.
  /// @see https://w3c.github.io/FileAPI/#blob-section
  class Blob : public RefCounted<Blob>
  {
    KRYS_NON_COPY_MOVABLE(Blob);

  private:
    utf8_string _type;
    mutable Maybe<uint64> _size;
    size_t _memoryCost {0};
    Ref<net::BlobData> _data;

  public:
    /// @brief An empty blob.
    KRYS_NODISCARD static Ref<Blob> Create() noexcept;

    /// @see https://w3c.github.io/FileAPI/#constructorBlob
    KRYS_NODISCARD static Ref<Blob> Create(List<BlobPartVariant> blobPartVariants,
                                           const BlobPropertyBag &propertyBag) noexcept;

    KRYS_NODISCARD static Ref<Blob> Create(List<uint8> &&data, utf8_stringview contentType) noexcept;

    KRYS_NODISCARD static Ref<Blob> Create(Ref<SharedBuffer> &&buffer, utf8_stringview contentType) noexcept;

    virtual ~Blob() noexcept = default;

    /// @see https://w3c.github.io/FileAPI/#dfn-type
    KRYS_NODISCARD utf8_stringview Type() const noexcept
    {
      return _type;
    }

    /// @see https://w3c.github.io/FileAPI/#dfn-size
    KRYS_NODISCARD uint64 Size() const noexcept;

    KRYS_NODISCARD virtual bool IsFile() const noexcept
    {
      return false;
    }

    /// @brief The ranges of memory and files the blob's bytes are in.
    KRYS_NODISCARD const net::BlobData &Data() const noexcept
    {
      return *_data;
    }

    // The checks described in the File API spec.
    KRYS_NODISCARD static bool IsValidContentType(utf8_stringview contentType) noexcept;

    // The normalization procedure described in the File API spec.
    KRYS_NODISCARD static utf8_string NormalizedContentType(utf8_stringview contentType) noexcept;

    /// @see https://w3c.github.io/FileAPI/#dfn-slice
    KRYS_NODISCARD Ref<Blob> Slice(int64 start, int64 end, utf8_stringview contentType) const noexcept;

    /// @brief A promise of the blob's bytes, settled in a task of @p document on the file reading task
    /// source: rejected with a `NotFoundError` if a file it's from has gone, or a `NotReadableError` if one
    /// can't be read.
    /// @see https://w3c.github.io/FileAPI/#dom-blob-bytes
    KRYS_NODISCARD Ref<Promise<List<uint8>>> Bytes(Document &document) const noexcept;

    /// @brief A promise of the blob's bytes decoded as UTF-8, settled as `Bytes()`'s is.
    /// @see https://w3c.github.io/FileAPI/#dom-blob-text
    KRYS_NODISCARD Ref<Promise<utf8_string>> Text(Document &document) const noexcept;

    /// @brief Reads the blob's bytes at once, as `Bytes()` does in a task.
    /// @return The bytes, or `NotFoundError` if a file it's from has gone, or `NotReadableError` if one
    /// can't be read.
    KRYS_NODISCARD ExceptionOr<List<uint8>> ReadBytes() const noexcept;

    /// @brief Reads the blob's bytes at once, decoded as UTF-8, as `Text()` does in a task.
    KRYS_NODISCARD ExceptionOr<utf8_string> ReadText() const noexcept;

    KRYS_NODISCARD size_t MemoryCost() const noexcept
    {
      return _memoryCost;
    }

  protected:
    enum ReferencingExistingBlobConstructor : bool
    {
      ReferencingExistingBlob,
    };

    Blob(Ref<net::BlobData> &&data, utf8_stringview type, Maybe<uint64> size, size_t memoryCost) noexcept;

    Blob(List<BlobPartVariant> blobPartVariants, const BlobPropertyBag &propertyBag) noexcept;

    /// @brief A blob with @p blob's bytes and type.
    Blob(ReferencingExistingBlobConstructor, const Blob &blob) noexcept;
  };
}
