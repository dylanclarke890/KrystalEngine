#include "Krystal.Web/ClipboardApi/ClipboardAlgorithms.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Core/Strings/Unicode.hpp"
#include "Krystal.Net/MimeType.hpp"
#include "Krystal.Web/ClipboardApi/ClipboardChangeEvent.hpp"
#include "Krystal.Web/ClipboardApi/ClipboardEvent.hpp"
#include "Krystal.Web/ClipboardApi/ClipboardItem.hpp"
#include "Krystal.Web/ClipboardApi/SystemClipboard.hpp"
#include "Krystal.Web/Dom/Events/EventDispatcher.hpp"
#include "Krystal.Web/Dom/Events/EventNames.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Editing/Editor.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/FileApi/Blob.hpp"
#include "Krystal.Web/Html/Interaction/DragAndDrop/DataTransfer.hpp"
#include "Krystal.Web/Html/Window.hpp"
#include "Krystal.Web/Page/Clients/EditorClient.hpp"
#include "Krystal.Web/Platform/Pasteboard/Pasteboard.hpp"
#include "Krystal.Web/Platform/Pasteboard/StaticPasteboard.hpp"
#include "Krystal.Web/Platform/PlatformStrategies.hpp"
#include <algorithm>
#include <string>

namespace krys::web
{
  namespace
  {
    /// @brief A MIME type the Clipboard API names a representation for on each platform.
    struct WellKnownClipboardFormat
    {
      utf8_stringview MimeType;
      utf8_stringview Windows;
      utf8_stringview MacOS;
      utf8_stringview Linux;

      KRYS_NODISCARD constexpr utf8_stringview Name(ClipboardConvention convention) const noexcept
      {
        switch (convention)
        {
          case ClipboardConvention::Windows: return Windows;
          case ClipboardConvention::MacOS:   return MacOS;
          case ClipboardConvention::Linux:   return Linux;
        }
        return {};
      }
    };

    // On Windows, the host names CF_UNICODETEXT "UnicodeText" and CF_HTML "HTML Format", as Windows' own
    // format names do when they're read back; CFSTR_MIME_SVG_XML is "image/svg+xml". On macOS, these are the
    // values of NSPasteboardTypeString, NSPasteboardTypeHTML, NSPasteboardTypePNG and UTTypeSVG.
    constexpr WellKnownClipboardFormat WellKnownClipboardFormats[] {
      {u8"text/plain", u8"UnicodeText", u8"public.utf8-plain-text", u8"text/plain"},
      {u8"text/html", u8"HTML Format", u8"public.html", u8"text/html"},
      {u8"image/png", u8"PNG", u8"public.png", u8"image/png"},
      {u8"image/svg+xml", u8"image/svg+xml", u8"public.svg-image", u8"image/svg+xml"},
    };

    /// @brief The essence of @p mimeType, or empty if it isn't a MIME type.
    KRYS_NODISCARD utf8_string ClipboardMimeTypeEssence(utf8_stringview mimeType) noexcept
    {
      auto parsed = net::MimeType::Parse(mimeType);
      return parsed ? parsed->Essence() : utf8_string();
    }

    constexpr utf8_stringview ClipboardWebCustomFormatPrefix = u8"web ";

    KRYS_NODISCARD Ref<SharedBuffer> ClipboardBufferFromText(utf8_stringview text) noexcept
    {
      const auto *bytes = reinterpret_cast<const uint8 *>(text.data());
      return SharedBuffer::Create(Span<const uint8>(bytes, text.size()));
    }

    KRYS_NODISCARD utf8_string ClipboardTextFromBuffer(const SharedBuffer &buffer) noexcept
    {
      auto span = buffer.GetSpan();
      return utf8_string(reinterpret_cast<const char8_t *>(span.data()), span.size());
    }

    /// @brief Appends @p value to @p json as a JSON string.
    void AppendClipboardJsonString(utf8_string &json, utf8_stringview value) noexcept
    {
      constexpr char8 hexDigits[] = u8"0123456789abcdef";
      json.push_back(u8'"');
      for (auto c : value)
      {
        if (c == u8'"' || c == u8'\\')
        {
          json.push_back(u8'\\');
          json.push_back(c);
        }
        else if (static_cast<uint8>(c) < 0x20)
        {
          json += u8"\\u00";
          json.push_back(hexDigits[static_cast<uint8>(c) >> 4]);
          json.push_back(hexDigits[static_cast<uint8>(c) & 0xF]);
        }
        else
        {
          json.push_back(c);
        }
      }
      json.push_back(u8'"');
    }

    /// @brief The JSON object of strings @p json serialises, or none if it isn't one.
    class ClipboardJsonObjectReader
    {
    private:
      utf8_stringview _json;
      size_t _position {0};

    public:
      explicit ClipboardJsonObjectReader(utf8_stringview json) noexcept : _json(json)
      {
      }

      KRYS_NODISCARD Maybe<List<Pair<utf8_string, utf8_string>>> Read() noexcept
      {
        List<Pair<utf8_string, utf8_string>> members;
        SkipWhitespace();
        if (!Consume(u8'{'))
        {
          return null;
        }
        SkipWhitespace();
        if (Consume(u8'}'))
        {
          return members;
        }
        while (true)
        {
          SkipWhitespace();
          auto name = ReadString();
          SkipWhitespace();
          if (!name || !Consume(u8':'))
          {
            return null;
          }
          SkipWhitespace();
          auto value = ReadString();
          if (!value)
          {
            return null;
          }
          members.emplace_back(krys::move(*name), krys::move(*value));
          SkipWhitespace();
          if (Consume(u8'}'))
          {
            break;
          }
          if (!Consume(u8','))
          {
            return null;
          }
        }
        SkipWhitespace();
        if (_position != _json.size())
        {
          return null;
        }
        return members;
      }

    private:
      void SkipWhitespace() noexcept
      {
        while (_position < _json.size()
               && (_json[_position] == u8' ' || _json[_position] == u8'\t' || _json[_position] == u8'\n'
                   || _json[_position] == u8'\r'))
        {
          ++_position;
        }
      }

      KRYS_NODISCARD bool Consume(char8 c) noexcept
      {
        if (_position < _json.size() && _json[_position] == c)
        {
          ++_position;
          return true;
        }
        return false;
      }

      KRYS_NODISCARD Maybe<uint32> ReadHex4() noexcept
      {
        if (_position + 4 > _json.size())
        {
          return null;
        }
        uint32 value = 0;
        for (size_t i = 0; i < 4; ++i)
        {
          char8 c = _json[_position++];
          value <<= 4;
          if (c >= u8'0' && c <= u8'9')
          {
            value |= static_cast<uint32>(c - u8'0');
          }
          else if (c >= u8'a' && c <= u8'f')
          {
            value |= static_cast<uint32>(c - u8'a' + 10);
          }
          else if (c >= u8'A' && c <= u8'F')
          {
            value |= static_cast<uint32>(c - u8'A' + 10);
          }
          else
          {
            return null;
          }
        }
        return value;
      }

      KRYS_NODISCARD Maybe<utf8_string> ReadString() noexcept
      {
        if (!Consume(u8'"'))
        {
          return null;
        }
        utf8_string value;
        while (_position < _json.size())
        {
          char8 c = _json[_position++];
          if (c == u8'"')
          {
            return value;
          }
          if (c != u8'\\')
          {
            value.push_back(c);
            continue;
          }
          if (_position >= _json.size())
          {
            return null;
          }
          char8 escaped = _json[_position++];
          switch (escaped)
          {
            case u8'"':
            case u8'\\':
            case u8'/':  value.push_back(escaped); break;
            case u8'b':  value.push_back(u8'\b'); break;
            case u8'f':  value.push_back(u8'\f'); break;
            case u8'n':  value.push_back(u8'\n'); break;
            case u8'r':  value.push_back(u8'\r'); break;
            case u8't':  value.push_back(u8'\t'); break;
            case u8'u':
            {
              auto codeUnit = ReadHex4();
              if (!codeUnit)
              {
                return null;
              }
              char32 codePoint = *codeUnit;
              if (codePoint >= 0xD800 && codePoint <= 0xDBFF && _position + 6 <= _json.size()
                  && _json[_position] == u8'\\' && _json[_position + 1] == u8'u')
              {
                _position += 2;
                auto low = ReadHex4();
                if (!low || *low < 0xDC00 || *low > 0xDFFF)
                {
                  return null;
                }
                codePoint = 0x10000 + ((codePoint - 0xD800) << 10) + (*low - 0xDC00);
              }
              char8 buffer[text::MaxUTF8SequenceLength];
              auto length = text::EncodeUTF8(codePoint, Span<char8, text::MaxUTF8SequenceLength>(buffer));
              if (!length)
              {
                length = text::EncodeUTF8(text::UnicodeReplacementChar,
                                          Span<char8, text::MaxUTF8SequenceLength>(buffer));
              }
              value.append(buffer, length);
              break;
            }
            default: return null;
          }
        }
        return null;
      }
    };

    KRYS_NODISCARD const char8 *ClipboardEventName(ClipboardEventKind kind) noexcept
    {
      switch (kind)
      {
        case ClipboardEventKind::Copy:             return event_names::Copy;
        case ClipboardEventKind::Cut:              return event_names::Cut;
        case ClipboardEventKind::Paste:
        case ClipboardEventKind::PasteAsPlainText: return event_names::Paste;
      }
      krys_debug_assert(false);
      return event_names::Copy;
    }

    /// @brief Step 7 of firing a clipboard event: the clipboard event data for @p kind, which a `copy` or
    /// `cut` event's listeners can write, and a `paste` event's can read what's on the system clipboard from.
    KRYS_NODISCARD Ref<DataTransfer> CreateClipboardEventData(Document &document,
                                                              ClipboardEventKind kind) noexcept
    {
      using StoreMode = DataTransfer::StoreMode;
      switch (kind)
      {
        // 7b. If e is "copy" or "cut", then
        // 7b.i. Set the associated DataTransfer object's internal drag data store mode flag to read/write
        case ClipboardEventKind::Copy:
        case ClipboardEventKind::Cut:
          return DataTransfer::CreateForCopyAndPaste(document, StoreMode::ReadWrite,
                                                     CreateUnique<StaticPasteboard>());
        // 7a. If e is "paste", then
        // 7a.i. Set the clipboard-event-data's internal drag data store mode flag to read-only.
        // 7a.ii. If trusted is true, or the implementation is configured to give script-generated events read
        //        access to the OS clipboard
        // 7a.ii.A. For each clipboard-part on the OS clipboard, carry out these steps: ...
        // 7a.iii. Update clipboard-event-data's files property to match entries in clipboard-event-data's
        //         items.
        // 7a.iv. Update clipboard-event-data's types property to match entries in clipboard-event-data's
        //        items.
        // The data reads its items, files and types from the system clipboard when they're asked for.
        case ClipboardEventKind::Paste:
          return DataTransfer::CreateForCopyAndPaste(document, StoreMode::Readonly,
                                                     Pasteboard::CreateForCopyAndPaste());
        // Pasting as plain text gives only the clipboard's plain text.
        case ClipboardEventKind::PasteAsPlainText:
        {
          auto plainTextType = u8"text/plain";
          auto plainText = Pasteboard::CreateForCopyAndPaste()->ReadString(plainTextType);
          auto pasteboard = CreateUnique<StaticPasteboard>();
          pasteboard->WriteString(plainTextType, plainText);
          return DataTransfer::CreateForCopyAndPaste(document, StoreMode::Readonly, krys::move(pasteboard));
        }
      }
      krys_debug_assert(false);
      return DataTransfer::CreateForCopyAndPaste(document, StoreMode::Invalid,
                                                 CreateUnique<StaticPasteboard>());
    }
  }

  bool ClipboardAlgorithms::FireClipboardEvent(Document &document, ClipboardEventKind kind) noexcept
  {
    // 1. Let clear-was-called be false
    // 2. Let types-to-clear be an empty list
    // The clipboard event data keeps them, as its listeners' calls change them (steps 11a-b), and
    // clipboard-entry (step 11c).
    // 3. Let clipboard-event-data be a new DataTransfer object with an empty items list.
    // 4. Let clipboard-entry be the sequence number of the current clipboard content, or null if the OS
    //    clipboard does not support sequence numbers
    // Null when there's no system clipboard.
    Maybe<ClipboardChangeCount> clipboardEntry;
    if (auto *systemClipboard = PlatformStrategies::Singleton().GetSystemClipboard())
    {
      clipboardEntry = systemClipboard->ChangeCount();
    }
    // 5. Let trusted be true if the event is generated by the user agent, false otherwise
    // Krystal.Web generates every clipboard event, so trusted is true.

    // 6. Let target be set as follows:
    // 6a. If the context is editable, then
    // 6a.i. Set target to be the element that contains the start of the visible selection or cursor in
    //       document order, or the body element if there is no visible selection or cursor.
    // 6b. Else, if the context is not editable, then
    // 6b.i. Set target to the focused node, or the body element if no node has focus.
    // As in Chrome, the target is where the selection starts in either context (DIFFERENCES.md).
    auto target = document.GetEditor().FindEventTargetFrom(document.Selection().Selection());
    if (!target)
    {
      return true;
    }

    // 7. Process the event as follows:
    auto clipboardData = CreateClipboardEventData(document, kind);
    clipboardData->SetClipboardEntry(clipboardEntry);

    // 8. Set e's clipboardData to clipboard-event-data.
    // 9. Set e's isTrusted to trusted.
    // 10. Set e's composed to true.
    auto event = ClipboardEvent::Create(DOMStringAtom(ClipboardEventName(kind)), ShareRef(*clipboardData));

    // 11. Dispatch the event e which bubbles and is cancelable, and which uses the ClipboardEvent interface,
    //     at target.
    (void)dom::EventDispatcher::DispatchToTarget(*event, target.get());

    // The copy and cut actions' step 4a: a cancelled event writes what its listeners set to the clipboard.
    bool cancelled = event->DefaultPrevented();
    if (cancelled && (kind == ClipboardEventKind::Copy || kind == ClipboardEventKind::Cut))
    {
      WriteContentToClipboard(*clipboardData);
    }

    // Once the event is over, its data can't be read or written.
    clipboardData->MakeInvalidForSecurity();
    return !cancelled;
  }

  namespace
  {
    /// @brief Whether @p document may read from the clipboard: whether the host's editor client lets it
    /// paste.
    KRYS_NODISCARD bool ClipboardChangeMayRead(Document &document) noexcept
    {
      auto *client = document.GetEditor().Client();
      return client && client->CanPaste(document.Frame(), false);
    }

    /// @brief The changeId of a `clipboardchange` event: the system clipboard's change count.
    /// @see https://w3c.github.io/clipboard-apis/#generate-a-changeid
    KRYS_NODISCARD uint64 GenerateClipboardChangeId(SystemClipboard &systemClipboard) noexcept
    {
      // 1. Let globalChangeId be a user agent-specific unique identifier representing the current state of
      //    the system clipboard. This identifier changes each time the system clipboard is modified, and
      //    is reset when the user agent restarts.
      // 2. Let storageKey be the result of running obtain a storage key for non-storage purposes given
      //    document's relevant settings object.
      // 3. Let storageKeyBytes be some user agent-specific binary representation of storageKey.
      // 4. Let hashedValue be the result of applying a cryptographic hash function (such as SHA-256) to the
      //    concatenation of globalChangeId (as bytes) and storageKeyBytes.
      // 5. Return a 128-bit integer derived from hashedValue (for example, by taking the first 128 bits of
      //    the hash output).
      // (Skipped 2-5: the change count is returned as it is, as there are no other sites' documents to keep
      // it from; DIFFERENCES.md.)
      return systemClipboard.ChangeCount();
    }

    /// @brief Fires `clipboardchange` at @p document's window, with the mandatory data types on the system
    /// clipboard.
    void FireClipboardChangeEventAtGlobal(Document &document) noexcept
    {
      RefPtr<Window> global = ShareRefPtr(document.Window());
      if (!global)
      {
        return;
      }

      // Let types be a list of mandatory data types available on the system clipboard.
      // Let changeId be the result of running generate a changeId given document.
      ClipboardChangeEventInit eventInit;
      if (auto *systemClipboard = PlatformStrategies::Singleton().GetSystemClipboard())
      {
        for (auto &item : systemClipboard->Items())
        {
          for (auto &name : item.RepresentationNames)
          {
            auto mimeType =
              ClipboardAlgorithms::WellKnownMimeTypeFromOsSpecificFormat(systemClipboard->Convention(), name);
            if (mimeType && ClipboardAlgorithms::IsMandatoryDataType(*mimeType)
                && std::ranges::find(eventInit.Types, *mimeType) == eventInit.Types.end())
            {
              eventInit.Types.push_back(krys::move(*mimeType));
            }
          }
        }

        eventInit.ChangeId = GenerateClipboardChangeId(*systemClipboard);
      }

      // Let eventInit be a new ClipboardChangeEventInit dictionary with its types member set to types and its
      // changeId member set to changeId.
      // Fire an event named clipboardchange at global, using ClipboardChangeEvent, with eventInit.
      (void)dom::EventDispatcher::FireEvent<ClipboardChangeEvent>(DOMStringAtom(event_names::ClipboardChange),
                                                                  *global, eventInit);
    }
  }

  void ClipboardAlgorithms::FireClipboardChangeEvent(Document &document) noexcept
  {
    // 1. If document does not have sticky activation and document does not have permission to read from the
    //    clipboard, then return.
    auto *window = document.Window();
    if (!(window && window->HasStickyActivation()) && !ClipboardChangeMayRead(document))
    {
      return;
    }

    // 2. Let global be document's relevant global object.
    // 3. If document has system focus:
    if (document.IsFocusedAndActive())
    {
      // 3a. Let types be a list of mandatory data types available on the system clipboard.
      // 3b. Let changeId be the result of running generate a changeId given document.
      // 3c. Let eventInit be a new ClipboardChangeEventInit dictionary with its types member set to types and
      //     its changeId member set to changeId.
      // 3d. Fire an event named clipboardchange at global, using ClipboardChangeEvent, with eventInit.
      FireClipboardChangeEventAtGlobal(document);
    }
    // 4. If document does not have system focus:
    else
    {
      // 4a. Set document's clipboardchange pending flag to true.
      document.SetClipboardChangePending(true);
    }
  }

  void ClipboardAlgorithms::DocumentGainedSystemFocus(Document &document) noexcept
  {
    // 1. If document's clipboardchange pending flag is true:
    if (document.IsClipboardChangePending())
    {
      // 1a. Set document's clipboardchange pending flag to false.
      document.SetClipboardChangePending(false);

      // 1b. Let types be a list of mandatory data types available on the system clipboard.
      // 1c. Let changeId be the result of running generate a changeId given document.
      // 1d. Let eventInit be a new ClipboardChangeEventInit dictionary with its types member set to types and
      //     its changeId member set to changeId.
      // 1e. Let global be document's relevant global object.
      // 1f. Fire an event named clipboardchange at global, using ClipboardChangeEvent, with eventInit.
      FireClipboardChangeEventAtGlobal(document);
    }
  }

  void ClipboardAlgorithms::WriteContentToClipboard(DataTransfer &clipboardData) noexcept
  {
    auto systemPasteboard = Pasteboard::CreateForCopyAndPaste();

    // 1. If the items list is not empty, then
    // 1a. Clear the clipboard
    // 1b. For each part in the list,
    // 1b.i. If data type is text/plain, then
    // 1b.i.A. Ensure encoding is correct per OS and locale conventions
    // 1b.i.B. Normalize line endings according to platform conventions
    // 1b.i.C. Place text on clipboard with the appropriate OS clipboard format description
    // 1b.ii. Else, if data is of a type listed in the mandatory data types list, then
    // 1b.ii.A. Place part on clipboard with the appropriate OS clipboard format description
    // 1b.iii. Else
    // 1b.iii.A. This is left to the implementation...
    // The pasteboard writes them as one item, replacing what was there; the host converts the text. Types
    // that aren't well-known go in the custom data.
    if (clipboardData.GetPasteboard().HasData())
    {
      clipboardData.CommitToPasteboard(*systemPasteboard);
      return;
    }

    // 2. Else, the items list is empty. Follow these steps to determine whether to clear the clipboard:
    // 2a. If the list of items is empty and the clear-was-called flag is true, then
    if (!clipboardData.ClearWasCalled())
    {
      return;
    }

    // 2a.i. If the types-to-clear list is empty, then
    auto &typesToClear = clipboardData.TypesToClear();
    if (typesToClear.empty())
    {
      // 2a.i.A. Clear the clipboard
      systemPasteboard->Clear();
      return;
    }

    // 2a.ii. Else
    // 2a.ii.A. Remove types in the types-to-clear list from the clipboard in an operating system and
    //          implementation-specific way
    systemPasteboard->RemoveTypes(typesToClear);
  }

  utf8_stringview ClipboardAlgorithms::OsSpecificWellKnownFormat(ClipboardConvention convention,
                                                                 utf8_stringview mimeType) noexcept
  {
    // 1. Let wellKnownFormat be an empty string.
    // 2. If mimeType's essence is "text/plain", then
    // 2a. Assign CF_UNICODETEXT (Windows), NSPasteboardTypeString (macOS) or "text/plain" (Linux, ChromeOS,
    //     and Android) to wellKnownFormat.
    // 3. Else, if mimeType's essence is "text/html", then
    // 3a. Assign CF_HTML, NSPasteboardTypeHTML or "text/html" to wellKnownFormat.
    // 4. Else, if mimeType's essence is "image/png", then
    // 4a. Assign "PNG", NSPasteboardTypePNG or "image/png" to wellKnownFormat.
    // 5. Else, if mimeType's essence is "image/svg+xml", then
    // 5a. Assign CFSTR_MIME_SVG_XML, UTTypeSVG or "image/svg+xml" to wellKnownFormat.
    auto essence = ClipboardMimeTypeEssence(mimeType);
    for (const auto &format : WellKnownClipboardFormats)
    {
      if (format.MimeType == essence)
      {
        // 6. Return wellKnownFormat.
        return format.Name(convention);
      }
    }
    // 6. Return wellKnownFormat.
    return {};
  }

  Maybe<utf8_string>
    ClipboardAlgorithms::WellKnownMimeTypeFromOsSpecificFormat(ClipboardConvention convention,
                                                               utf8_stringview osFormatName) noexcept
  {
    // On Windows, follow the convention described below:
    // 1. If osFormatName "UnicodeText", then set mimeTypeString to "text/plain".
    // 2. Else, if osFormatName "HTML Format", then set mimeTypeString to "text/html".
    // 3. Else, if osFormatName "PNG", then set mimeTypeString to "image/png".
    // 4. Else, if osFormatName CFSTR_MIME_SVG_XML, then set mimeTypeString to "image/svg+xml".
    // On macOS, and on Linux, ChromeOS and Android, the formats os specific well-known format names map back
    // in the same way.
    for (const auto &format : WellKnownClipboardFormats)
    {
      if (format.Name(convention) == osFormatName)
      {
        // Then mimeTypeString is parsed as a MIME type, which it is.
        return utf8_string(format.MimeType);
      }
    }
    return null;
  }

  bool ClipboardAlgorithms::IsMandatoryDataType(utf8_stringview type) noexcept
  {
    auto essence = ClipboardMimeTypeEssence(type);
    return essence == u8"text/plain" || essence == u8"text/html" || essence == u8"image/png";
  }

  bool ClipboardAlgorithms::IsOptionalDataType(utf8_stringview type) noexcept
  {
    if (type.starts_with(ClipboardWebCustomFormatPrefix))
    {
      return net::MimeType::Parse(type.substr(ClipboardWebCustomFormatPrefix.size())).has_value();
    }
    auto essence = ClipboardMimeTypeEssence(type);
    return essence == u8"text/uri-list" || essence == u8"image/svg+xml";
  }

  bool ClipboardAlgorithms::IsOptionalUnsanitizedDataType(utf8_stringview type) noexcept
  {
    return ClipboardMimeTypeEssence(type) == u8"text/html";
  }

  utf8_stringview ClipboardAlgorithms::OsSpecificCustomMapName(ClipboardConvention convention) noexcept
  {
    switch (convention)
    {
      // On Windows, follow the convention described below:
      // 1. Assign "Web Custom Format Map" to webCustomFormatMap.
      // 2. Return webCustomFormatMap.
      case ClipboardConvention::Windows: return u8"Web Custom Format Map";
      // On MacOS, follow the convention described below:
      // 1. Assign "org.w3.web-custom-format.map" to webCustomFormatMap.
      // 2. Return webCustomFormatMap.
      case ClipboardConvention::MacOS:   return u8"org.w3.web-custom-format.map";
      // On Linux, ChromeOS, and Android, follow the convention described below:
      // 1. Assign "application/web;type="custom/formatmap"" to webCustomFormatMap.
      // 2. Return webCustomFormatMap.
      case ClipboardConvention::Linux:   return u8"application/web;type=\"custom/formatmap\"";
    }
    return {};
  }

  utf8_stringview ClipboardAlgorithms::OsSpecificCustomName(ClipboardConvention convention) noexcept
  {
    switch (convention)
    {
      // On Windows, follow the convention described below:
      // 1. Assign "Web Custom Format" to webCustomFormat.
      // 2. Return webCustomFormat.
      case ClipboardConvention::Windows: return u8"Web Custom Format";
      // On MacOS, follow the convention described below:
      // 1. Assign "org.w3.web-custom-format.type-" to webCustomFormat.
      // 2. Return webCustomFormat.
      case ClipboardConvention::MacOS:   return u8"org.w3.web-custom-format.type-";
      // On Linux, ChromeOS, and Android, follow the convention described below:
      // 1. Assign "application/web;type="custom/format" to webCustomFormat.
      // 2. Return webCustomFormat.
      case ClipboardConvention::Linux:   return u8"application/web;type=\"custom/format";
    }
    return {};
  }

  List<Pair<utf8_string, utf8_string>>
    ClipboardAlgorithms::ParseWebCustomFormatMap(utf8_stringview json) noexcept
  {
    return ClipboardJsonObjectReader(json).Read().value_or(List<Pair<utf8_string, utf8_string>>());
  }

  void ClipboardAlgorithms::ReadWebCustomFormat(SystemClipboard &systemClipboard,
                                                List<ClipboardItemRepresentation> &representations) noexcept
  {
    // 1. Let webCustomFormatMap be the os specific custom map name.
    auto webCustomFormatMap = OsSpecificCustomMapName(systemClipboard.Convention());

    // 2. Read webCustomFormatMap from the system clipboard.
    auto mapData = systemClipboard.ReadRepresentation(0, webCustomFormatMap);

    // 3. If webCustomFormatMap is empty, then return item.
    if (!mapData || mapData->IsEmpty())
    {
      return;
    }

    // 4. Let webCustomFormatMapString be the JSON string deserialized from webCustomFormatMap.
    auto webCustomFormatMapString = ParseWebCustomFormatMap(ClipboardTextFromBuffer(*mapData));

    // 5. For each (key, value) in webCustomFormatMapString:
    for (auto &[key, value] : webCustomFormatMapString)
    {
      // 5a. Let mimeType be the result of parsing a MIME type given key.
      auto mimeType = net::MimeType::Parse(key);

      // 5b. If mimeType is failure, then continue the loop.
      if (!mimeType)
      {
        continue;
      }

      // 5c. Let representation be a new representation.
      // 5d. Set representation's MIME type to mimeType.
      // 5e. Set representation's isCustom flag to true.
      // 5f. Set representation's data to a new promise.
      // 5g. Append representation to item's list of representations.
      // (Its data is read from the system clipboard by getType().)
      representations.push_back({krys::move(*mimeType), true, nullptr});
    }
  }

  SystemClipboardItem ClipboardAlgorithms::WriteBlobsAndOptionToClipboard(ClipboardConvention convention,
                                                                          Span<const Ref<Blob>> items,
                                                                          ClipboardPresentationStyle) noexcept
  {
    SystemClipboardItem systemClipboardItem;

    // 1. Let webCustomFormats be a sequence<Blob>.
    List<Ref<Blob>> webCustomFormats;

    // 2. For each item in items:
    for (auto &item : items)
    {
      auto bytes = item->ReadBytes();
      if (bytes.HasException())
      {
        continue;
      }

      // 2a. Let formatString be the result of running os specific well-known format given item's type.
      auto formatString = OsSpecificWellKnownFormat(convention, item->Type());

      // 2b. If formatString is empty then follow the below steps:
      if (formatString.empty())
      {
        // 2b.i. Let webCustomFormatString be the item's type.
        // 2b.ii. Let webCustomFormat be an empty type.
        utf8_stringview webCustomFormatString = item->Type();

        // 2b.iii. If webCustomFormatString starts with "web " prefix, then remove the "web " prefix and
        //         store the remaining string in webMimeTypeString.
        // 2b.iv. Let webMimeType be the result of parsing a MIME type given webMimeTypeString.
        // 2b.v. If webMimeType is failure, then abort all steps.
        // A type that's neither well-known nor a web custom format (such as text/uri-list, which has no
        // well-known format) is left out, rather than nothing being written (DIFFERENCES.md).
        if (!webCustomFormatString.starts_with(ClipboardWebCustomFormatPrefix))
        {
          continue;
        }
        auto webMimeType =
          net::MimeType::Parse(webCustomFormatString.substr(ClipboardWebCustomFormatPrefix.size()));
        if (!webMimeType)
        {
          continue;
        }

        // 2b.vi. Let webCustomFormat's type's essence equal to webMimeType.
        // 2b.vii. Set item's type to webCustomFormat.
        // 2b.viii. Append webCustomFormat to webCustomFormats.
        webCustomFormats.push_back(Blob::Create(bytes.ReleaseValue(), webMimeType->Serialize()));
        continue;
      }

      // 2c. Let payload be the result of UTF-8 decoding item's underlying byte sequence.
      // 2d. Insert payload and presentationStyle into the system clipboard using formatString as the native
      //     clipboard format.
      // The host takes text as UTF-8 and other data as it is. The system clipboard doesn't keep the
      // presentation style.
      systemClipboardItem.Representations.push_back(
        {utf8_string(formatString), SharedBuffer::Create(bytes.ReleaseValue())});
    }

    // 3. Write web custom formats given webCustomFormats.
    WriteWebCustomFormats(convention, webCustomFormats, systemClipboardItem);
    return systemClipboardItem;
  }

  void ClipboardAlgorithms::WriteWebCustomFormats(ClipboardConvention convention, Span<const Ref<Blob>> items,
                                                  SystemClipboardItem &systemClipboardItem) noexcept
  {
    if (items.empty())
    {
      return;
    }

    // 1. Let idx be a number initialized to 0.
    size_t idx = 0;

    // 2. Let webCustomFormatMap be the os specific custom map name.
    auto webCustomFormatMap = OsSpecificCustomMapName(convention);

    // 3. Let webCustomFormatMapString be an empty JSON string.
    utf8_string webCustomFormatMapString = u8"{";

    // 4. For each item in items:
    for (auto &item : items)
    {
      auto bytes = item->ReadBytes();
      if (bytes.HasException())
      {
        continue;
      }

      // 4a. Let webCustomFormat be the os specific custom name.
      // 4b. Let webCustomFormatIdx be the result of appending idx to webCustomFormat.
      utf8_string webCustomFormatIdx(OsSpecificCustomName(convention));
      auto index = std::to_string(idx);
      webCustomFormatIdx.append(reinterpret_cast<const char8 *>(index.data()), index.size());

      // 4c. Insert item's type as key and webCustomFormatIdx as value into the webCustomFormatMapString using
      //     a JSON serializer.
      if (webCustomFormatMapString.size() > 1)
      {
        webCustomFormatMapString.push_back(u8',');
      }
      AppendClipboardJsonString(webCustomFormatMapString, item->Type());
      webCustomFormatMapString.push_back(u8':');
      AppendClipboardJsonString(webCustomFormatMapString, webCustomFormatIdx);

      // 4d. Insert the item into the system clipboard using webCustomFormatIdx as the format.
      systemClipboardItem.Representations.push_back(
        {krys::move(webCustomFormatIdx), SharedBuffer::Create(bytes.ReleaseValue())});

      // 4e. Increment idx.
      ++idx;

      // 4f. If idx is greater than 100, then break from this loop.
      if (idx > 100)
      {
        break;
      }
    }
    webCustomFormatMapString.push_back(u8'}');

    // 5. Insert the webCustomFormatMapString into the system clipboard using webCustomFormatMap as the
    // format.
    systemClipboardItem.Representations.push_back(
      {utf8_string(webCustomFormatMap), ClipboardBufferFromText(webCustomFormatMapString)});
  }
}
