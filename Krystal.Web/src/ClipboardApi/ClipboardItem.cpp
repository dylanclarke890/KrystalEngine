#include "Krystal.Web/ClipboardApi/ClipboardItem.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Web/ClipboardApi/ClipboardAlgorithms.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Editing/Markup/Markup.hpp"
#include "Krystal.Web/FileApi/Blob.hpp"
#include "Krystal.Web/Html/EventLoop/EventLoop.hpp"
#include "Krystal.Web/Platform/PlatformStrategies.hpp"
#include <algorithm>

namespace krys::web
{
  namespace
  {
    constexpr utf8_stringview ClipboardItemWebPrefix = u8"web ";

    KRYS_NODISCARD Ref<Blob> ClipboardItemBlobFromText(utf8_stringview text, utf8_stringview type) noexcept
    {
      const auto *bytes = reinterpret_cast<const uint8 *>(text.data());
      return Blob::Create(List<uint8>(bytes, bytes + text.size()), type);
    }

    KRYS_NODISCARD utf8_string ClipboardItemTextFromBuffer(const SharedBuffer &buffer) noexcept
    {
      auto span = buffer.GetSpan();
      return utf8_string(reinterpret_cast<const char8_t *>(span.data()), span.size());
    }

    /// @brief Rejects @p promise with @p code in a task of @p document on the clipboard task source.
    void QueueClipboardItemRejection(Document &document, Ref<Promise<Ref<Blob>>> promise,
                                     ExceptionCode code) noexcept
    {
      html::EventLoop::Current().QueueTask(html::TaskSource::Clipboard, document,
                                           [promise = krys::move(promise), code]
                                           { promise->Reject(Exception {code}); });
    }
  }

  ClipboardItem::ClipboardItem(Document &document) noexcept : _document(CreateWeakPtr(&document))
  {
  }

  ClipboardItem::~ClipboardItem() noexcept = default;

  ExceptionOr<Ref<ClipboardItem>> ClipboardItem::Create(Document &document,
                                                        List<Pair<DOMString, ClipboardItemData>> items,
                                                        const ClipboardItemOptions &options) noexcept
  {
    // 1. If items is empty, then throw a TypeError.
    if (items.empty())
    {
      return Exception {ExceptionCode::TypeError};
    }

    // 2. If options is empty, then set options["presentationStyle"] = "unspecified".
    // (Its default.)

    // 3. Set this's clipboard item to a new clipboard item.
    Ref<ClipboardItem> item = AdoptRef(*new ClipboardItem(document));

    // 4. Set this's clipboard item's presentation style to options["presentationStyle"].
    item->_presentationStyle = options.PresentationStyle;

    // 5. Let types be a list of DOMString.
    List<DOMString> types;

    // 6. For each (key, value) in items:
    for (auto &[key, value] : items)
    {
      // 6a. Let representation be a new representation.
      // 6b. Let isCustom be false.
      bool isCustom = false;

      // 6c. If key starts with "web " prefix, then
      utf8_stringview keyString = key;
      if (keyString.starts_with(ClipboardItemWebPrefix))
      {
        // 6c.i. Remove "web " prefix and assign the remaining string to key.
        // 6c.ii. Set isCustom true
        keyString.remove_prefix(ClipboardItemWebPrefix.size());
        isCustom = true;
      }

      // 6d. Set representation's isCustom flag to isCustom.
      // 6e. Let mimeType be the result of parsing a MIME type given key.
      auto mimeType = net::MimeType::Parse(keyString);

      // 6f. If mimeType is failure, then throw a TypeError.
      if (!mimeType)
      {
        return Exception {ExceptionCode::TypeError};
      }

      // 6g. If this's clipboard item's list of representations contains a representation whose MIME type is
      //     mimeType and whose [representation/isCustom] is isCustom, then throw a TypeError.
      if (std::ranges::any_of(
            item->_representations, [&](const ClipboardItemRepresentation &representation)
            { return representation.MimeType == *mimeType && representation.IsCustom == isCustom; }))
      {
        return Exception {ExceptionCode::TypeError};
      }

      // 6d. Let mimeTypeString be the result of serializing a MIME type with mimeType.
      // 6e. If isCustom is true, prefix mimeTypeString with "web ".
      // 6f. Add mimeTypeString to types.
      auto mimeTypeString = mimeType->Serialize();
      if (isCustom)
      {
        mimeTypeString.insert(0, ClipboardItemWebPrefix);
      }
      types.push_back(krys::move(mimeTypeString));

      // 6a. Set representation's MIME type to mimeType.
      // 6b. Set representation's data to value.
      // 6c. Append representation to this's clipboard item's list of representations.
      item->_representations.push_back({krys::move(*mimeType), isCustom, krys::move(value)});
    }

    // 7. Set this's types array to the result of running create a frozen array from types.
    item->_types = krys::move(types);
    return item;
  }

  Ref<ClipboardItem>
    ClipboardItem::CreateFromClipboardItem(Document &document,
                                           List<ClipboardItemRepresentation> &&representations) noexcept
  {
    // 1. Let clipboardItemObject be a new ClipboardItem with realm.
    Ref<ClipboardItem> item = AdoptRef(*new ClipboardItem(document));

    // 2. Set clipboardItemObject's clipboard item to clipboardItem.
    for (auto &representation : representations)
    {
      auto type = representation.MimeType.Serialize();
      if (representation.IsCustom)
      {
        type.insert(0, ClipboardItemWebPrefix);
      }
      item->_types.push_back(krys::move(type));
    }
    item->_representations = krys::move(representations);
    return item;
  }

  ExceptionOr<Ref<Promise<Ref<Blob>>>> ClipboardItem::GetType(DOMStringView type) noexcept
  {
    // 1. Let realm be this's relevant realm.
    RefPtr<Document> document = ShareRefPtr(_document.get());
    if (!document)
    {
      return Exception {ExceptionCode::InvalidStateError};
    }

    // 2. Let isCustom be false.
    bool isCustom = false;

    // 3. If type starts with "web " prefix, then:
    if (type.starts_with(ClipboardItemWebPrefix))
    {
      // 3a. Remove "web " prefix and assign the remaining string to type.
      // 3b. Set isCustom to true.
      type.remove_prefix(ClipboardItemWebPrefix.size());
      isCustom = true;
    }

    // 4. Let mimeType be the result of parsing a MIME type given type.
    auto mimeType = net::MimeType::Parse(type);

    // 5. If mimeType is failure, then throw a TypeError.
    if (!mimeType)
    {
      return Exception {ExceptionCode::TypeError};
    }

    // 6. Let itemTypeList be this's clipboard item's list of representations.
    // 7. Let p be a new promise in realm.
    auto p = Promise<Ref<Blob>>::Create(*document);

    // 8. For each representation in itemTypeList:
    for (auto &representation : _representations)
    {
      // 8a. If representation's MIME type is mimeType and representation's isCustom is isCustom, then:
      if (!(representation.MimeType == *mimeType) || representation.IsCustom != isCustom)
      {
        continue;
      }

      // 8a.i. If this's clipboard change count at read is not null, and the current clipboard change count is
      //       not equal to this's clipboard change count at read, then reject p with an "InvalidStateError"
      //       DOMException in realm, and return p.
      auto *systemClipboard = PlatformStrategies::Singleton().GetSystemClipboard();
      if (_clipboardChangeCountAtRead
          && (!systemClipboard || systemClipboard->ChangeCount() != *_clipboardChangeCountAtRead))
      {
        p->Reject(Exception {ExceptionCode::InvalidStateError});
        return p;
      }

      // 8a.ii. If this's clipboard change count at read is not null, then:
      if (_clipboardChangeCountAtRead)
      {
        // 8a.ii.A. Let key be mimeType's essence. If isCustom is true, prefix key with "web ".
        auto key = mimeType->Essence();
        if (isCustom)
        {
          key.insert(0, ClipboardItemWebPrefix);
        }

        // 8a.ii.B. If this's representations with resolvers[key] exists, then return this's representations
        //          with resolvers[key].
        if (auto it = std::ranges::find(_representationsWithResolvers, key,
                                        &Pair<DOMString, Ref<Promise<Ref<Blob>>>>::first);
            it != _representationsWithResolvers.end())
        {
          return it->second;
        }

        // 8a.ii.C. Set this's representations with resolvers[key] to p.
        _representationsWithResolvers.emplace_back(krys::move(key), p);

        // 8a.ii.D. Run the following steps in parallel:
        ReadFromSystemClipboard(*document, *mimeType, isCustom, p);

        // 8a.ii.A. Return p.
        return p;
      }

      // 8a.iii. Let representationDataPromise be the representation's data.
      if (!representation.Data)
      {
        p->Reject(Exception {ExceptionCode::NotFoundError});
        return p;
      }

      // 8a.iv. React to representationDataPromise:
      representation.Data->Then(
        [p, blobType = mimeType->Serialize()](const ClipboardItemValue &value)
        {
          // 8a.iv.A. If representationDataPromise was fulfilled with value v, then:
          // 8a.iv.A.1. If v is a DOMString, then follow the below steps:
          if (auto *string = std::get_if<DOMString>(&value))
          {
            // 8a.iv.A.1a. Let dataAsBytes be the result of UTF-8 encoding v.
            // 8a.iv.A.1b. Let blobData be a Blob created using dataAsBytes with its type set to mimeType,
            //             serialized.
            // 8a.iv.A.1c. Resolve p with blobData.
            p->Resolve(ClipboardItemBlobFromText(*string, blobType));
          }
          // 8a.iv.A.2. If v is a Blob, then follow the below steps:
          else
          {
            // 8a.iv.A.2a. Resolve p with v.
            p->Resolve(std::get<Ref<Blob>>(value));
          }
        },
        [p](const Exception &)
        {
          // 8a.iv.B. If representationDataPromise was rejected, then:
          // 8a.iv.B.1. Reject p with "NotFoundError" DOMException in realm.
          p->Reject(Exception {ExceptionCode::NotFoundError});
        });

      // 8a.v. Return p.
      return p;
    }

    // 9. Reject p with "NotFoundError" DOMException in realm.
    p->Reject(Exception {ExceptionCode::NotFoundError});

    // 10. Return p.
    return p;
  }

  void ClipboardItem::ReadFromSystemClipboard(Document &document, const net::MimeType &mimeType,
                                              bool isCustom, const Ref<Promise<Ref<Blob>>> &p) noexcept
  {
    // (These steps run straight away, as the host's system clipboard is read on the main thread; their
    // results are queued as the specification says.)
    auto *systemClipboard = PlatformStrategies::Singleton().GetSystemClipboard();

    // 8a.ii.D.1. Let clipboardItem be this's originating system clipboard item.
    // 8a.ii.D.2. If clipboardItem is null, then queue a global task on the clipboard task source, given
    // realm's
    //            global object, to reject p with an "InvalidStateError" DOMException in realm, then abort
    //            these steps.
    if (!_originatingSystemClipboardItem || !systemClipboard)
    {
      QueueClipboardItemRejection(document, p, ExceptionCode::InvalidStateError);
      return;
    }
    auto &clipboardItem = *_originatingSystemClipboardItem;
    auto hasRepresentation = [&](utf8_stringview name)
    {
      return std::ranges::find(clipboardItem.RepresentationNames, name)
             != clipboardItem.RepresentationNames.end();
    };

    utf8_string osFormatName;

    // 8a.ii.D.3. If isCustom is true, then:
    if (isCustom)
    {
      // 8a.ii.D.3a. Let mapName be the os specific custom map name.
      auto mapName = ClipboardAlgorithms::OsSpecificCustomMapName(systemClipboard->Convention());

      // 8a.ii.D.3b. Let mapRepresentation be the system clipboard representation in clipboardItem's list of
      //             system clipboard representations whose name is mapName. If there is no such system
      //             clipboard representation, then queue a global task on the clipboard task source, given
      //             realm's global object, to reject p with a "NotFoundError" DOMException in realm, then
      //             abort these steps.
      RefPtr<SharedBuffer> mapRepresentation;
      if (hasRepresentation(mapName))
      {
        mapRepresentation =
          systemClipboard->ReadRepresentation(clipboardItem.Index, mapName, _clipboardChangeCountAtRead);
      }
      if (!mapRepresentation)
      {
        QueueClipboardItemRejection(document, p, ExceptionCode::NotFoundError);
        return;
      }

      // 8a.ii.D.3c. Let webCustomFormatMapString be the JSON string deserialized from mapRepresentation's
      // data. 8a.ii.D.3d. Let osFormatName be the value in webCustomFormatMapString whose key matches
      // mimeType
      //             serialized.
      auto mapNames =
        ClipboardAlgorithms::ParseWebCustomFormatMap(ClipboardItemTextFromBuffer(*mapRepresentation));
      if (auto it = std::ranges::find(mapNames, mimeType.Serialize(), &Pair<utf8_string, utf8_string>::first);
          it != mapNames.end())
      {
        osFormatName = it->second;
      }

      // 8a.ii.D.3e. If osFormatName is not found, then queue a global task on the clipboard task source,
      // given
      //             realm's global object, to reject p with a "NotFoundError" DOMException in realm, then
      //             abort these steps.
      if (osFormatName.empty())
      {
        QueueClipboardItemRejection(document, p, ExceptionCode::NotFoundError);
        return;
      }
    }
    // 8a.ii.D.4. Else, let osFormatName be the result of running os specific well-known format given
    // mimeType.
    else
    {
      osFormatName = utf8_string(
        ClipboardAlgorithms::OsSpecificWellKnownFormat(systemClipboard->Convention(), mimeType.Serialize()));
    }

    // 8a.ii.D.5. Let clipboardRepresentation be the system clipboard representation in clipboardItem's list
    // of
    //            system clipboard representations whose name is osFormatName. If there is no such system
    //            clipboard representation, then queue a global task on the clipboard task source, given
    //            realm's global object, to reject p with a "NotFoundError" DOMException in realm, then abort
    //            these steps.
    // 8a.ii.D.6. Let rawData be clipboardRepresentation's data.
    RefPtr<SharedBuffer> rawData;
    if (!osFormatName.empty() && hasRepresentation(osFormatName))
    {
      rawData =
        systemClipboard->ReadRepresentation(clipboardItem.Index, osFormatName, _clipboardChangeCountAtRead);
    }
    if (!rawData)
    {
      QueueClipboardItemRejection(document, p, ExceptionCode::NotFoundError);
      return;
    }

    // 8a.ii.D.7. Let cleanData be a copy of rawData.
    // 8a.ii.D.8. If mimeType's essence is in this's unsanitized MIME types and mimeType's essence is in the
    //            optional unsanitized data types list, then do nothing.
    // 8a.ii.D.9. Else, if mimeType's essence is not "image/png", the user agent MAY sanitize cleanData.
    // HTML is sanitized as it is when pasted, unless it was asked for unsanitized; other types aren't.
    auto essence = mimeType.Essence();
    bool sanitize = essence == u8"text/html"
                    && !(std::ranges::find(_unsanitizedMimeTypes, essence) != _unsanitizedMimeTypes.end()
                         && ClipboardAlgorithms::IsOptionalUnsanitizedDataType(essence));

    // 8a.ii.D.10. Let blob be a Blob whose type is mimeType serialized and whose underlying byte sequence is
    //             cleanData.
    // 8a.ii.D.11. Queue a global task on the clipboard task source, given realm's global object, to resolve p
    //             with blob.
    html::EventLoop::Current().QueueTask(
      html::TaskSource::Clipboard, document,
      [document = CreateWeakPtr(&document), p, cleanData = ShareRef(*rawData), sanitize,
       blobType = mimeType.Serialize()]() mutable
      {
        if (sanitize)
        {
          auto markup = SanitizeMarkup(ClipboardItemTextFromBuffer(*cleanData), document.get());
          p->Resolve(ClipboardItemBlobFromText(markup.value_or(utf8_string()), blobType));
          return;
        }
        p->Resolve(Blob::Create(krys::move(cleanData), blobType));
      });
  }

  bool ClipboardItem::Supports(DOMStringView type) noexcept
  {
    // 1. If type is in mandatory data types or optional data types, then return true.
    // 2. If not, then return false.
    return ClipboardAlgorithms::IsMandatoryDataType(type) || ClipboardAlgorithms::IsOptionalDataType(type);
  }
}
