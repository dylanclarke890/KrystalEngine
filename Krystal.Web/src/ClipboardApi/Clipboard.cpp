#include "Krystal.Web/ClipboardApi/Clipboard.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Web/ClipboardApi/ClipboardAlgorithms.hpp"
#include "Krystal.Web/ClipboardApi/ClipboardItem.hpp"
#include "Krystal.Web/ClipboardApi/SystemClipboard.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Editing/Editor.hpp"
#include "Krystal.Web/FileApi/Blob.hpp"
#include "Krystal.Web/Html/EventLoop/EventLoop.hpp"
#include "Krystal.Web/Html/Window.hpp"
#include "Krystal.Web/Page/Clients/EditorClient.hpp"
#include "Krystal.Web/Platform/PlatformStrategies.hpp"
#include <algorithm>

namespace krys::web
{
  namespace
  {
    KRYS_NODISCARD SystemClipboard *ClipboardSystemClipboard() noexcept
    {
      return PlatformStrategies::Singleton().GetSystemClipboard();
    }

    KRYS_NODISCARD bool ClipboardSupportsMultipleItems(const SystemClipboard &systemClipboard) noexcept
    {
      // Only Apple's platforms hold more than one item.
      return systemClipboard.Convention() == ClipboardConvention::MacOS;
    }

    /// @brief Rejects @p promise with @p code in a task of @p document on @p source.
    template <typename T>
    void QueueClipboardRejection(Document &document, html::TaskSource source, Ref<Promise<T>> promise,
                                 ExceptionCode code) noexcept
    {
      html::EventLoop::Current().QueueTask(source, document, [promise = krys::move(promise), code]
                                           { promise->Reject(Exception {code}); });
    }

    /// @brief A representation's type, as its item's key gave it: `web ` before a web custom format's.
    KRYS_NODISCARD utf8_string
      ClipboardRepresentationType(const ClipboardItemRepresentation &representation) noexcept
    {
      auto type = representation.MimeType.Serialize();
      if (representation.IsCustom)
      {
        type.insert(0, u8"web ");
      }
      return type;
    }

    /// @brief Step 3c of `write()`, waiting for the representations' data.
    struct ClipboardWrite : RefCounted<ClipboardWrite>
    {
      Ref<Promise<void>> P;
      ClipboardItems DataList;
      /// @brief Each item's blobs, by representation, as their data is fulfilled.
      List<List<RefPtr<Blob>>> ItemLists;
      size_t Pending {0};
      bool Aborted {false};

      ClipboardWrite(Ref<Promise<void>> p, ClipboardItems dataList) noexcept
          : P(krys::move(p)), DataList(krys::move(dataList))
      {
      }

      void Start() noexcept;

      void Finish() noexcept;
    };

    void ClipboardWrite::Start() noexcept
    {
      // 3c.iv. For each clipboardItem in dataList:
      for (size_t itemIndex = 0; itemIndex < DataList.size(); ++itemIndex)
      {
        auto &representations = DataList[itemIndex]->Representations();
        ItemLists.emplace_back(representations.size());

        // 3c.iv.A. For each representation in clipboardItem's clipboard item's list of representations:
        for (size_t index = 0; index < representations.size(); ++index)
        {
          // 3c.iv.A.1. Let representationDataPromise be the representation's data.
          auto &representation = representations[index];
          if (!representation.Data)
          {
            continue;
          }
          ++Pending;

          // 3c.iv.A.2. React to representationDataPromise:
          // The blob takes the representation's type, which its item's key gave it.
          Ref<ClipboardWrite> write = ShareRef(*this);
          representation.Data->Then(
            [write, itemIndex, index,
             type = ClipboardRepresentationType(representation)](const ClipboardItemValue &value)
            {
              // 3c.iv.A.2a. If representationDataPromise was fulfilled with value v, then:
              // 3c.iv.A.2a.i. If v is a DOMString, then follow the below steps:
              if (auto *string = std::get_if<DOMString>(&value))
              {
                // 3c.iv.A.2a.i.A. Let dataAsBytes be the result of UTF-8 encoding v.
                // 3c.iv.A.2a.i.B. Let blobData be a Blob created using dataAsBytes with its type set to
                //                 representation's MIME type.
                // 3c.iv.A.2a.i.C. Add blobData to itemList.
                const auto *bytes = reinterpret_cast<const uint8 *>(string->data());
                write->ItemLists[itemIndex][index] =
                  Blob::Create(List<uint8>(bytes, bytes + string->size()), type);
              }
              // 3c.iv.A.2a.ii. If v is a Blob, then add v to itemList.
              else if (auto bytes = std::get<Ref<Blob>>(value)->ReadBytes(); !bytes.HasException())
              {
                write->ItemLists[itemIndex][index] = Blob::Create(bytes.ReleaseValue(), type);
              }
              else
              {
                write->Aborted = true;
              }
              if (--write->Pending == 0)
              {
                write->Finish();
              }
            },
            [write](const Exception &)
            {
              // 3c.iv.A.2b. If representationDataPromise was rejected, then:
              // 3c.iv.A.2b.i. Reject p with "NotAllowedError" DOMException in realm.
              // 3c.iv.A.2b.ii. Abort these steps.
              write->Aborted = true;
              if (--write->Pending == 0)
              {
                write->Finish();
              }
            });
        }
      }

      // The reactions run as microtasks, so the rest waits until every representation's data is fulfilled.
      if (Pending == 0)
      {
        Finish();
      }
    }

    void ClipboardWrite::Finish() noexcept
    {
      if (Aborted)
      {
        P->Reject(Exception {ExceptionCode::NotAllowedError});
        return;
      }

      auto *systemClipboard = ClipboardSystemClipboard();
      SystemClipboardData systemClipboardData;
      for (size_t itemIndex = 0; itemIndex < DataList.size(); ++itemIndex)
      {
        // 3c.i. Let itemList and cleanItemList be an empty sequence<Blob>.
        // (One for each item.)
        List<Ref<Blob>> cleanItemList;

        // 3c.iv.B. For each blob in itemList:
        for (auto &blob : ItemLists[itemIndex])
        {
          if (!blob)
          {
            continue;
          }

          // 3c.iv.B.1. Let type be the blob's type.
          // 3c.iv.B.2. If type is not in the mandatory data types or optional data types list, then reject p
          //            with "NotAllowedError" DOMException in realm and abort these steps.
          auto type = blob->Type();
          if (!ClipboardAlgorithms::IsMandatoryDataType(type)
              && !ClipboardAlgorithms::IsOptionalDataType(type))
          {
            P->Reject(Exception {ExceptionCode::NotAllowedError});
            return;
          }

          // 3c.iv.B.3. Let cleanItem be an optionally sanitized copy of blob.
          // 3c.iv.B.4. If sanitization was attempted and was not successfully completed, then follow the
          //            below steps:
          // 3c.iv.B.4a. Reject p with "NotAllowedError" DOMException in realm.
          // 3c.iv.B.4b. Abort these steps.
          // 3c.iv.B.5. Append cleanItem to cleanItemList.
          // (Not sanitized: what's read is.)
          cleanItemList.push_back(ShareRef(*blob));
        }

        // 3c.iv.C. Let option be clipboardItem's clipboard item's presentation style.
        // 3c.iv.D. Write blobs and option to the clipboard with cleanItemList and option.
        // The items are written together, replacing what was on the clipboard.
        if (systemClipboard)
        {
          systemClipboardData.push_back(ClipboardAlgorithms::WriteBlobsAndOptionToClipboard(
            systemClipboard->Convention(), cleanItemList, DataList[itemIndex]->PresentationStyle()));
        }
      }
      if (systemClipboard)
      {
        systemClipboard->Write(systemClipboardData);
      }

      // 3c.v. Resolve p.
      P->Resolve();
    }
  }

  Clipboard::Clipboard(Document &document) noexcept : _document(CreateWeakPtr(&document))
  {
  }

  Clipboard::~Clipboard() noexcept = default;

  Ref<Clipboard> Clipboard::Create(Document &document) noexcept
  {
    return AdoptRef(*new Clipboard(document));
  }

  ExceptionOr<Ref<Promise<ClipboardItems>>>
    Clipboard::Read(const ClipboardUnsanitizedFormats &formats) noexcept
  {
    // 1. Let realm be this's relevant realm.
    RefPtr<Document> document = ShareRefPtr(_document.get());
    if (!document)
    {
      return Exception {ExceptionCode::InvalidStateError};
    }

    // 2. Let p be a new promise in realm.
    auto p = Promise<ClipboardItems>::Create(*document);

    // 3. If formats is not empty, then:
    List<DOMString> unsanitized;
    if (formats.Unsanitized)
    {
      // 3a. For each format in formats["unsanitized"]:
      for (auto &format : *formats.Unsanitized)
      {
        // 3a.i. If format is not in optional unsanitized data types, then reject p with format
        //       "NotAllowedError" DOMException in realm.
        if (!ClipboardAlgorithms::IsOptionalUnsanitizedDataType(format))
        {
          p->Reject(Exception {ExceptionCode::NotAllowedError});
          return p;
        }
      }
      unsanitized = *formats.Unsanitized;
    }

    // 4. Run the following steps in parallel:
    // (They run straight away, as the host's system clipboard is read on the main thread; their results are
    // queued as the specification says.)
    // 4a. Let r be the result of running check clipboard read permission.
    // 4b. If r is false, then:
    if (!CheckClipboardReadPermission(*document))
    {
      // 4b.i. Queue a global task on the permission task source, given realm's global object, to reject p
      // with
      //       "NotAllowedError" DOMException in realm.
      // 4b.ii. Abort these steps.
      QueueClipboardRejection(*document, html::TaskSource::Permission, p, ExceptionCode::NotAllowedError);
      return p;
    }

    // 4c. Let data be the system clipboard data.
    // (Its representations' names: their data is read by getType().)
    auto *systemClipboard = ClipboardSystemClipboard();
    auto data = systemClipboard ? systemClipboard->Items() : List<SystemClipboardItemInfo>();

    // 4d. Let snapshotChangeCount be the current clipboard change count.
    ClipboardChangeCount snapshotChangeCount = systemClipboard ? systemClipboard->ChangeCount() : 0;

    // 4e. Let items be a sequence of ordered maps, each entry having keys "item" (a clipboard item) and
    //     "originating" (a system clipboard item or null).
    struct ReadItem
    {
      List<ClipboardItemRepresentation> Item;
      Maybe<ClipboardItem::OriginatingSystemClipboardItem> Originating;
    };

    List<ReadItem> items;

    // 4f. For each systemClipboardItem in data:
    for (uint32 index = 0; index < data.size(); ++index)
    {
      // 4f.i. Let item be a new clipboard item.
      List<ClipboardItemRepresentation> item;

      // 4f.ii. For each systemClipboardRepresentation in systemClipboardItem:
      for (auto &name : data[index].RepresentationNames)
      {
        // 4f.ii.A. Let mimeType be the result of running the well-known mime type from os specific format
        //          algorithm given systemClipboardRepresentation's name.
        auto mimeType =
          ClipboardAlgorithms::WellKnownMimeTypeFromOsSpecificFormat(systemClipboard->Convention(), name);

        // 4f.ii.B. If mimeType is null, continue this loop.
        auto parsed = mimeType ? net::MimeType::Parse(*mimeType) : null;
        if (!parsed)
        {
          continue;
        }

        // 4f.ii.C. Let representation be a new representation.
        // 4f.ii.D. Set representation's MIME type to mimeType.
        // 4f.ii.E. Set representation's data to a new promise in realm.
        // 4f.ii.F. Append representation to item's list of representations.
        // (Its data is read by getType().)
        item.push_back({krys::move(*parsed), false, nullptr});
      }

      // 4f.iii. If item's list of representations size is greater than 0, append the ordered map «[ "item" →
      //         item, "originating" → systemClipboardItem ]» to items.
      if (!item.empty())
      {
        items.push_back({krys::move(item), ClipboardItem::OriginatingSystemClipboardItem {
                                             index, krys::move(data[index].RepresentationNames)}});
      }
    }

    // 4g. If items has a size > 0, then:
    if (!items.empty())
    {
      // 4g.i. Let firstItem be items[0]["item"]
      // 4g.ii. Run the read web custom format algorithm given firstItem.
      ClipboardAlgorithms::ReadWebCustomFormat(*systemClipboard, items[0].Item);
    }
    // 4h. Else:
    else if (systemClipboard && !data.empty())
    {
      // 4h.i. Let customItem be a new clipboard item.
      // 4h.ii. Run the read web custom format algorithm given customItem.
      List<ClipboardItemRepresentation> customItem;
      ClipboardAlgorithms::ReadWebCustomFormat(*systemClipboard, customItem);

      // 4h.iii. If customItem's list of representations size is greater than 0, append the ordered map «[
      //         "item" → customItem, "originating" → null ]» to items.
      // Its originating item is the first, which the web custom formats are read from, so getType() can read
      // them.
      if (!customItem.empty())
      {
        items.push_back({krys::move(customItem), ClipboardItem::OriginatingSystemClipboardItem {
                                                   0, krys::move(data[0].RepresentationNames)}});
      }
    }

    // 4i. Queue a global task on the clipboard task source, given realm's global object, to perform the below
    //     steps:
    html::EventLoop::Current().QueueTask(
      html::TaskSource::Clipboard, *document,
      [document = CreateWeakPtr(document.get()), p, items = krys::move(items), snapshotChangeCount,
       unsanitized = krys::move(unsanitized), formatsGiven = formats.Unsanitized.has_value()]() mutable
      {
        if (!document)
        {
          return;
        }

        // 4i.i. Let clipboardItems be a sequence<ClipboardItem>.
        ClipboardItems clipboardItems;

        // 4i.ii. For each ordered map entry of items:
        for (auto &entry : items)
        {
          // 4i.ii.A. Let clipboardItem be the result of running the steps of create a ClipboardItem object
          //          given entry["item"] and realm.
          auto clipboardItem = ClipboardItem::CreateFromClipboardItem(*document, krys::move(entry.Item));

          // 4i.ii.B. Set clipboardItem's clipboard change count at read to snapshotChangeCount.
          clipboardItem->_clipboardChangeCountAtRead = snapshotChangeCount;

          // 4i.ii.C. Set clipboardItem's originating system clipboard item to entry["originating"].
          clipboardItem->_originatingSystemClipboardItem = krys::move(entry.Originating);

          // 4i.ii.D. If formats is not empty, set clipboardItem's unsanitized MIME types to
          //          formats["unsanitized"].
          if (formatsGiven)
          {
            clipboardItem->_unsanitizedMimeTypes = unsanitized;
          }

          // 4i.ii.E. Append clipboardItem to clipboardItems.
          clipboardItems.push_back(krys::move(clipboardItem));
        }

        // 4i.iii. Resolve p with clipboardItems.
        p->Resolve(krys::move(clipboardItems));
      });

    // 5. Return p.
    return p;
  }

  ExceptionOr<Ref<Promise<DOMString>>> Clipboard::ReadText() noexcept
  {
    // 1. Let realm be this's relevant realm.
    RefPtr<Document> document = ShareRefPtr(_document.get());
    if (!document)
    {
      return Exception {ExceptionCode::InvalidStateError};
    }

    // 2. Let p be a new promise in realm.
    auto p = Promise<DOMString>::Create(*document);

    // 3. Run the following steps in parallel:
    // (They run straight away, as the host's system clipboard is read on the main thread.)
    // 3a. Let r be the result of running check clipboard read permission.
    // 3b. If r is false, then:
    if (!CheckClipboardReadPermission(*document))
    {
      // 3b.i. Queue a global task on the permission task source, given realm's global object, to reject p
      // with
      //       "NotAllowedError" DOMException in realm.
      // 3b.ii. Abort these steps.
      QueueClipboardRejection(*document, html::TaskSource::Permission, p, ExceptionCode::NotAllowedError);
      return p;
    }

    // 3c. Let data be a copy of the system clipboard data.
    // (Of the representations step 3d reads, those whose MIME type is text/plain, in order.)
    List<RefPtr<SharedBuffer>> data;
    if (auto *systemClipboard = ClipboardSystemClipboard())
    {
      auto systemClipboardItems = systemClipboard->Items();
      for (uint32 index = 0; index < systemClipboardItems.size(); ++index)
      {
        for (auto &name : systemClipboardItems[index].RepresentationNames)
        {
          auto mimeType =
            ClipboardAlgorithms::WellKnownMimeTypeFromOsSpecificFormat(systemClipboard->Convention(), name);
          auto parsed = mimeType ? net::MimeType::Parse(*mimeType) : null;
          if (parsed && parsed->Essence() == u8"text/plain")
          {
            data.push_back(systemClipboard->ReadRepresentation(index, name));
          }
        }
      }
    }

    // 3d. Queue a global task on the clipboard task source, given realm's global object, to perform the below
    //     steps:
    html::EventLoop::Current().QueueTask(
      html::TaskSource::Clipboard, *document,
      [p, data = krys::move(data)]
      {
        // 3d.i. For each systemClipboardItem in data:
        // 3d.i.A. For each systemClipboardRepresentation in systemClipboardItem:
        // 3d.i.A.1. Let mimeType be the result of running the well-known mime type from os specific format
        //           algorithm given systemClipboardRepresentation's name.
        // 3d.i.A.2. If mimeType is null, continue this loop.
        // 3d.i.A.3. Let representation be a new representation.
        // 3d.i.A.4. If representation's MIME type essence is "text/plain", then:
        // 3d.i.A.4a. Set representation's MIME type to mimeType.
        // 3d.i.A.4b. Let representationDataPromise be the representation's data.
        // 3d.i.A.4c. React to representationDataPromise:
        // The representation's data is the system clipboard representation's, read in step 3c.
        for (auto &buffer : data)
        {
          // 3d.i.A.4c.i. If representationDataPromise was fulfilled with value v, then:
          // 3d.i.A.4c.i.A. If v is a DOMString, then follow the below steps:
          // 3d.i.A.4c.i.A.1. Resolve p with v.
          // 3d.i.A.4c.i.A.2. Return p.
          // (The system clipboard's data is bytes, never a DOMString.)
          // 3d.i.A.4c.i.B. If v is a Blob, then follow the below steps:
          if (buffer)
          {
            // 3d.i.A.4c.i.B.1. Let string be the result of UTF-8 decoding v's underlying byte sequence.
            // 3d.i.A.4c.i.B.2. Resolve p with string.
            // 3d.i.A.4c.i.B.3. Return p.
            auto span = buffer->GetSpan();
            p->Resolve(DOMString(reinterpret_cast<const char8_t *>(span.data()), span.size()));
            return;
          }
          // 3d.i.A.4c.ii. If representationDataPromise was rejected, then:
          // 3d.i.A.4c.ii.A. Reject p with "NotFoundError" DOMException in realm.
          // 3d.i.A.4c.ii.B. Return p.
          p->Reject(Exception {ExceptionCode::NotFoundError});
          return;
        }

        // 3d.ii. Reject p with "NotFoundError" DOMException in realm.
        // 3d.iii. Return p.
        p->Reject(Exception {ExceptionCode::NotFoundError});
      });
    return p;
  }

  ExceptionOr<Ref<Promise<void>>> Clipboard::Write(ClipboardItems data) noexcept
  {
    // 1. Let realm be this's relevant realm.
    RefPtr<Document> document = ShareRefPtr(_document.get());
    if (!document)
    {
      return Exception {ExceptionCode::InvalidStateError};
    }

    // 2. Let p be a new promise in realm.
    auto p = Promise<void>::Create(*document);

    // 3. Run the following steps in parallel:
    // (They run straight away; the writing is queued as the specification says.)
    // 3a. Let r be the result of running check clipboard write permission.
    // 3b. If r is false, then:
    if (!CheckClipboardWritePermission(*document))
    {
      // 3b.i. Queue a global task on the permission task source, given realm's global object, to reject p
      // with
      //       "NotAllowedError" DOMException in realm.
      // 3b.ii. Abort these steps.
      QueueClipboardRejection(*document, html::TaskSource::Permission, p, ExceptionCode::NotAllowedError);
      return p;
    }

    // 3c. Queue a global task on the clipboard task source, given realm's global object, to perform the below
    //     steps:
    html::EventLoop::Current().QueueTask(
      html::TaskSource::Clipboard, *document,
      [p, data = krys::move(data)]() mutable
      {
        // 3c.ii. Let dataList be a sequence<ClipboardItem>.
        // 3c.iii. If data's size is greater than 1, and the current operating system does not support
        // multiple
        //         native clipboard items on the system clipboard, then add data[0] to dataList, else, set
        //         dataList to data.
        auto *systemClipboard = ClipboardSystemClipboard();
        if (data.size() > 1 && (!systemClipboard || !ClipboardSupportsMultipleItems(*systemClipboard)))
        {
          data.erase(data.begin() + 1, data.end());
        }
        AdoptRef(*new ClipboardWrite(krys::move(p), krys::move(data)))->Start();
      });

    // 4. Return p.
    return p;
  }

  ExceptionOr<Ref<Promise<void>>> Clipboard::WriteText(DOMStringView data) noexcept
  {
    // 1. Let realm be this's relevant realm.
    RefPtr<Document> document = ShareRefPtr(_document.get());
    if (!document)
    {
      return Exception {ExceptionCode::InvalidStateError};
    }

    // 2. Let p be a new promise in realm.
    auto p = Promise<void>::Create(*document);

    // 3. Run the following steps in parallel:
    // (They run straight away; the writing is queued as the specification says.)
    // 3a. Let r be the result of running check clipboard write permission.
    // 3b. If r is false, then:
    if (!CheckClipboardWritePermission(*document))
    {
      // 3b.i. Queue a global task on the permission task source, given realm's global object, to reject p
      // with
      //       "NotAllowedError" DOMException in realm.
      // 3b.ii. Abort these steps.
      QueueClipboardRejection(*document, html::TaskSource::Permission, p, ExceptionCode::NotAllowedError);
      return p;
    }

    // 3c. Queue a global task on the clipboard task source, given realm's global object, to perform the below
    //     steps:
    html::EventLoop::Current().QueueTask(
      html::TaskSource::Clipboard, *document,
      [p, data = DOMString(data)]
      {
        // 3c.i. Let itemList be an empty sequence<Blob>.
        // 3c.ii. Let textBlob be a new Blob created with: type attribute set to "text/plain;charset=utf-8",
        // and
        //        its underlying byte sequence set to the UTF-8 encoding of data.
        // 3c.iii. Add textBlob to itemList.
        const auto *bytes = reinterpret_cast<const uint8 *>(data.data());
        List<Ref<Blob>> itemList;
        itemList.push_back(
          Blob::Create(List<uint8>(bytes, bytes + data.size()), u8"text/plain;charset=utf-8"));

        // 3c.iv. Let option be set to "unspecified".
        // 3c.v. Write blobs and option to the clipboard with itemList and option.
        if (auto *systemClipboard = ClipboardSystemClipboard())
        {
          SystemClipboardData systemClipboardData;
          systemClipboardData.push_back(ClipboardAlgorithms::WriteBlobsAndOptionToClipboard(
            systemClipboard->Convention(), itemList, ClipboardPresentationStyle::Unspecified));
          systemClipboard->Write(systemClipboardData);
        }

        // 3c.vi. Resolve p.
        p->Resolve();
      });

    // 4. Return p.
    return p;
  }

  bool Clipboard::CheckClipboardReadPermission(Document &document) noexcept
  {
    // The API must not be available unless the script is executing in the context of a document that has
    // focus (Privacy and the Asynchronous Clipboard API), so it isn't allowed without focus, as in Chrome.
    if (!document.HasFocus())
    {
      return false;
    }

    // 1. Let hasGesture be true if the relevant global object of this has transient activation, false
    //    otherwise.
    auto *window = document.Window();
    bool hasGesture = window && window->HasTransientActivation();

    // 2. If hasGesture then,
    if (hasGesture)
    {
      // 2a. Return true if the current script is running as a result of user interaction with a "Paste"
      // element
      //     created by the user agent or operating system.
      // The host's editor client decides, as it does for a page's paste command (DIFFERENCES.md).
      auto *client = document.GetEditor().Client();
      return client && client->CanPaste(document.Frame(), false);
    }

    // 3. Return false.
    return false;
  }

  bool Clipboard::CheckClipboardWritePermission(Document &document) noexcept
  {
    // The API must not be available unless the script is executing in the context of a document that has
    // focus (Privacy and the Asynchronous Clipboard API), so it isn't allowed without focus, as in Chrome.
    // @see https://w3c.github.io/clipboard-apis/#privacy-async
    if (!document.HasFocus())
    {
      return false;
    }

    // 1. Let writeWithoutGesture be the permission state of the { name: "clipboard-write",
    // allowWithoutGesture:
    //    true } permission.
    // 2. If writeWithoutGesture is granted, then return true.
    // (Skipped: there are no permissions, so it isn't granted; DIFFERENCES.md.)

    // 3. Let hasGesture be true if the relevant global object of this has transient activation, false
    //    otherwise.
    auto *window = document.Window();
    bool hasGesture = window && window->HasTransientActivation();

    // 4. If hasGesture then,
    if (hasGesture)
    {
      // 4a. Let systemCopy be true if the current script is running as a result of user interaction with a
      //     "cut" or "copy" element created by the user agent or operating system.
      // The host's editor client decides, as it does for a page's copy command (DIFFERENCES.md).
      auto *client = document.GetEditor().Client();
      bool systemCopy = client ? client->CanCopyCut(document.Frame(), true) : true;

      // 4b. If systemCopy is true, then return true.
      // 4c. Return the result of request permission to use the { name: "clipboard-write",
      // allowWithoutGesture:
      //     false } permission.
      // (There are no permissions to request, so the host's answer stands.)
      return systemCopy;
    }

    // 5. Return the result of request permission to use the { name: "clipboard-write", allowWithoutGesture:
    //    true } permission.
    // (There are no permissions to request.)
    return false;
  }
}
