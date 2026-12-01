#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/SharedBuffer.hpp"

namespace krys::net
{
  class Url;
}

namespace krys::web
{
  class Blob;
  class Document;

  /// @brief The `blob:` URLs pages make for their blobs, which loads of those URLs read.
  /// @note `CreateObjectUrl()` and `RevokeObjectUrl()` are the URL interface's `createObjectURL()` and
  /// `revokeObjectURL()`.
  /// @see https://w3c.github.io/FileAPI/#BlobURLStore
  /// @see https://w3c.github.io/FileAPI/#blob-url
  class BlobUrlStore final
  {
  public:
    /// @see https://w3c.github.io/FileAPI/#blob-url-entry
    struct Entry
    {
      /// @see https://w3c.github.io/FileAPI/#blob-url-entry-object
      Ref<Blob> Object;
      /// @brief The document whose script made it.
      /// @see https://w3c.github.io/FileAPI/#blob-url-entry-environment
      WeakPtr<Document> Environment;
    };

    /// @brief A new `blob:` URL for @p object, which loads read until it's revoked or @p document unloads.
    /// @see https://w3c.github.io/FileAPI/#dfn-createObjectURL
    KRYS_NODISCARD static utf8_string CreateObjectUrl(Document &document, Blob &object) noexcept;

    /// @brief Revokes @p url, if it's a `blob:` URL in the store.
    /// @see https://w3c.github.io/FileAPI/#dfn-revokeObjectURL
    static void RevokeObjectUrl(utf8_stringview url) noexcept;

    /// @brief The entry @p url names, if it's in the store.
    /// @see https://w3c.github.io/FileAPI/#blob-url-resolve
    KRYS_NODISCARD static Maybe<Entry> Resolve(const net::Url &url) noexcept;

    /// @brief The blob a load of @p url reads: its entry's object, or null if it isn't in the store.
    /// @see https://w3c.github.io/FileAPI/#blob-url-obtain-object
    KRYS_NODISCARD static RefPtr<Blob> ObtainBlobObject(const net::Url &url) noexcept;

    /// @brief What a load of a `blob:` URL gets: its blob's type and bytes.
    struct Response
    {
      /// @brief The blob's type's essence and charset parameter, or empty if it isn't a MIME type.
      utf8_string MimeType;
      utf8_string Charset;
      Ref<SharedBuffer> Data;
    };

    /// @brief What a load of @p url gets, or none (a network error) if it isn't in the store, or its blob
    /// can't be read.
    /// @see https://fetch.spec.whatwg.org/#scheme-fetch
    KRYS_NODISCARD static Maybe<Response> Fetch(const net::Url &url) noexcept;

    /// @brief Removes the entries @p document made, as it unloads.
    /// @see https://w3c.github.io/FileAPI/#lifeTime
    static void DocumentWillUnload(const Document &document) noexcept;

  private:
    /// @see https://w3c.github.io/FileAPI/#add-an-entry
    KRYS_NODISCARD static utf8_string AddEntry(Document &document, Blob &object) noexcept;

    /// @see https://w3c.github.io/FileAPI/#removeTheEntry
    static void RemoveEntry(const net::Url &url) noexcept;

    /// @see https://w3c.github.io/FileAPI/#unicodeBlobURL
    KRYS_NODISCARD static utf8_string GenerateNewBlobUrl() noexcept;
  };
}
