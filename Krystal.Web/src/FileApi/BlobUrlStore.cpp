#include "Krystal.Web/FileApi/BlobUrlStore.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Net/MimeType.hpp"
#include "Krystal.Net/Url.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/FileApi/Blob.hpp"
#include <random>

namespace krys::web
{
  namespace
  {
    /// @brief The user agent's blob URL store.
    /// @see https://w3c.github.io/FileAPI/#BlobURLStore
    KRYS_NODISCARD HashMap<utf8_string, BlobUrlStore::Entry> &TheBlobUrlStore() noexcept
    {
      static HashMap<utf8_string, BlobUrlStore::Entry> store;
      return store;
    }

    /// @brief A random (version 4) UUID, in its string form.
    /// @see https://www.rfc-editor.org/rfc/rfc4122#section-4.4
    KRYS_NODISCARD utf8_string GenerateBlobUrlUuid() noexcept
    {
      std::random_device random;
      uint8 bytes[16];
      for (size_t i = 0; i < 16; i += 4)
      {
        auto value = random();
        for (size_t j = 0; j < 4; ++j)
        {
          bytes[i + j] = static_cast<uint8>(value >> (j * 8));
        }
      }
      // The version is 4, and the variant RFC 4122's.
      bytes[6] = static_cast<uint8>((bytes[6] & 0x0F) | 0x40);
      bytes[8] = static_cast<uint8>((bytes[8] & 0x3F) | 0x80);

      constexpr char8 hexDigits[] = u8"0123456789abcdef";
      utf8_string uuid;
      uuid.reserve(36);
      for (size_t i = 0; i < 16; ++i)
      {
        if (i == 4 || i == 6 || i == 8 || i == 10)
        {
          uuid.push_back(u8'-');
        }
        uuid.push_back(hexDigits[bytes[i] >> 4]);
        uuid.push_back(hexDigits[bytes[i] & 0xF]);
      }
      return uuid;
    }
  }

  utf8_string BlobUrlStore::CreateObjectUrl(Document &document, Blob &object) noexcept
  {
    // The createObjectURL(obj) static method must return the result of adding an entry to the blob URL store
    // for obj.
    return AddEntry(document, object);
  }

  void BlobUrlStore::RevokeObjectUrl(utf8_stringview url) noexcept
  {
    // 1. Let urlRecord be the result of parsing url.
    net::Url urlRecord(url);

    // 2. If urlRecord's scheme is not "blob", return.
    if (!urlRecord.IsValid() || !urlRecord.ProtocolIsBlob())
    {
      return;
    }

    // 3. Let entry be urlRecord's blob URL entry.
    // 4. If entry is null, then return.
    if (!Resolve(urlRecord))
    {
      return;
    }

    // 5. Let isAuthorized be the result of checking for same-partition blob URL usage with entry and the
    //    current settings object.
    // 6. If isAuthorized is false, then return.
    // (Skipped: there are no origins, so no partitions; DIFFERENCES.md.)

    // 7. Remove an entry from the Blob URL Store for url.
    RemoveEntry(urlRecord);
  }

  Maybe<BlobUrlStore::Entry> BlobUrlStore::Resolve(const net::Url &url) noexcept
  {
    // 1. Assert: url's scheme is "blob".
    krys_debug_assert(url.ProtocolIsBlob());

    // 2. Let store be the user agent's blob URL store.
    auto &store = TheBlobUrlStore();

    // 3. Let url string be the result of serializing url with the exclude fragment flag set.
    auto urlString = url.StringWithoutFragmentIdentifier();

    // 4. If store[url string] exists, return store[url string]; otherwise return failure.
    if (auto it = store.find(urlString); it != store.end())
    {
      return it->second;
    }
    return null;
  }

  RefPtr<Blob> BlobUrlStore::ObtainBlobObject(const net::Url &url) noexcept
  {
    // The entry a load's URL names is resolved as it's loaded, rather than as the URL is parsed
    // (DIFFERENCES.md).
    auto blobUrlEntry = Resolve(url);
    if (!blobUrlEntry)
    {
      return nullptr;
    }

    // 1. Let isAuthorized be true.
    // 2. If environment is an environment, then set isAuthorized to the result of checking for same-partition
    //    blob URL usage with blobUrlEntry and environment.
    // 3. If isAuthorized is false, then return failure.
    // (Skipped: there are no origins, so no partitions; DIFFERENCES.md.)

    // 4. Return blobUrlEntry's object.
    return krys::move(blobUrlEntry->Object);
  }

  Maybe<BlobUrlStore::Response> BlobUrlStore::Fetch(const net::Url &url) noexcept
  {
    // Scheme fetch, for "blob":
    // 1. Let blobURLEntry be request's current URL's blob URL entry.
    // 2. If request's method is not `GET` or blobURLEntry is null, then return a network error.
    // 3. Let requestEnvironment be the result of determining the environment given request.
    // 4. Let isTopLevelNavigation be true if request's destination is "document"; otherwise, false.
    // 5. If isTopLevelNavigation is false and requestEnvironment is null, then return a network error.
    // 6. Let navigationOrEnvironment be the string "navigation" if isTopLevelNavigation is true; otherwise,
    //    requestEnvironment.
    // 7. Let blob be the result of obtaining a blob object given blobURLEntry and navigationOrEnvironment.
    // 8. If blob is not a Blob object, then return a network error.
    // (Loads are GETs, and there are no partitions to check.)
    auto blob = ObtainBlobObject(url);
    if (!blob)
    {
      return null;
    }

    // 9. Let response be a new response.
    // 10. Let fullLength be blob's size.
    // 11. Let serializedFullLength be fullLength, serialized and isomorphic encoded.
    // 12. Let type be blob's type.
    // 13. If request's header list does not contain `Range`:
    // 13a. Let bodyWithType be the result of safely extracting blob.
    // 13b. Set response's status message to `OK`.
    // 13c. Set response's body to bodyWithType's body.
    // 13d. Set response's header list to « (`Content-Length`, serializedFullLength), (`Content-Type`, type)
    // ».
    // 14. Otherwise: ...
    // (There's no `Range` header: the whole blob is read.)
    auto bytes = blob->ReadBytes();
    if (bytes.HasException())
    {
      return null;
    }
    Response response {.Data = SharedBuffer::Create(bytes.ReleaseValue())};
    if (auto type = net::MimeType::Parse(blob->Type()))
    {
      response.MimeType = type->Essence();
      for (auto &[name, value] : type->Parameters)
      {
        if (name == u8"charset")
        {
          response.Charset = value;
          break;
        }
      }
    }

    // 15. Return response.
    return response;
  }

  void BlobUrlStore::DocumentWillUnload(const Document &document) noexcept
  {
    // This specification extends the unloading document cleanup steps with the following steps:
    // 1. Let environment be the Document's relevant settings object.
    // 2. Let store be the user agent's blob URL store;
    // 3. Remove from store any entries for which the value's environment is equal to environment.
    // Entries whose document has gone are removed too.
    auto &store = TheBlobUrlStore();
    erase_if(store,
             [&](const auto &entry)
             {
               auto *environment = entry.second.Environment.get();
               return !environment || environment == &document;
             });
  }

  utf8_string BlobUrlStore::AddEntry(Document &document, Blob &object) noexcept
  {
    // 1. Let store be the user agent's blob URL store.
    auto &store = TheBlobUrlStore();

    // 2. Let url be the result of generating a new blob URL.
    auto url = GenerateNewBlobUrl();

    // 3. Let entry be a new blob URL entry consisting of object and the current settings object.
    // 4. Set store[url] to entry.
    store.insert_or_assign(url, Entry {ShareRef(object), CreateWeakPtr(&document)});

    // 5. Return url.
    return url;
  }

  void BlobUrlStore::RemoveEntry(const net::Url &url) noexcept
  {
    // 1. Let store be the user agent's blob URL store;
    // 2. Let url string be the result of serializing url.
    // 3. Remove store[url string].
    TheBlobUrlStore().erase(url.String());
  }

  utf8_string BlobUrlStore::GenerateNewBlobUrl() noexcept
  {
    // 1. Let result be the empty string.
    // 2. Append the string "blob:" to result.
    utf8_string result = u8"blob:";

    // 3. Let settings be the current settings object
    // 4. Let origin be settings's origin.
    // 5. Let serialized be the ASCII serialization of origin.
    // 6. If serialized is "null", set it to an implementation-defined value.
    // (There are no origins, so it's "null", which stays, as in Chrome for opaque origins.)
    // 7. Append serialized to result.
    // 8. Append U+002F SOLIDUS (/) to result.
    result += u8"null/";

    // 9. Generate a UUID [RFC4122] as a string and append it to result.
    result += GenerateBlobUrlUuid();

    // 10. Return result.
    return result;
  }
}
