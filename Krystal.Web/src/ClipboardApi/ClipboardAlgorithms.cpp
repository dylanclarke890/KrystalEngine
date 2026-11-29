#include "Krystal.Web/ClipboardApi/ClipboardAlgorithms.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Web/ClipboardApi/ClipboardEvent.hpp"
#include "Krystal.Web/ClipboardApi/SystemClipboard.hpp"
#include "Krystal.Web/Dom/Events/EventDispatcher.hpp"
#include "Krystal.Web/Dom/Events/EventNames.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Editing/Editor.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Html/DragAndDrop/DataTransfer.hpp"
#include "Krystal.Web/Platform/Pasteboard/Pasteboard.hpp"
#include "Krystal.Web/Platform/Pasteboard/StaticPasteboard.hpp"
#include "Krystal.Web/Platform/PlatformStrategies.hpp"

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

    /// @brief The essence of @p mimeType: its type and subtype in ASCII lowercase, without its parameters.
    KRYS_NODISCARD utf8_string ClipboardMimeTypeEssence(utf8_stringview mimeType) noexcept
    {
      auto essence = mimeType.substr(0, mimeType.find(u8';'));
      while (!essence.empty() && (essence.front() == u8' ' || essence.front() == u8'\t'))
      {
        essence.remove_prefix(1);
      }
      while (!essence.empty() && (essence.back() == u8' ' || essence.back() == u8'\t'))
      {
        essence.remove_suffix(1);
      }
      return text::ToASCIILower(essence);
    }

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
    // 2a. Assign CF_UNICODETEXT (Windows), NSPasteboardTypeString (macOS) or "text/plain" (Linux, ChromeOS
    // and
    //     Android) to wellKnownFormat.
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
}
