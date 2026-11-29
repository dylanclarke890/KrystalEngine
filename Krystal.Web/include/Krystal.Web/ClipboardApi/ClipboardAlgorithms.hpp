#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"

namespace krys::web
{
  class Blob;
  class DataTransfer;
  class Document;
  class SystemClipboard;
  enum class ClipboardConvention : uint8;
  enum class ClipboardPresentationStyle : uint8;
  struct ClipboardItemRepresentation;
  struct SystemClipboardItem;

  /// @brief The clipboard event a clipboard action fires.
  enum class ClipboardEventKind : uint8
  {
    /// @brief `copy`, whose listeners can write the clipboard data.
    Copy,
    /// @brief `cut`, whose listeners can write the clipboard data.
    Cut,
    /// @brief `paste`, whose listeners can read what's on the clipboard.
    Paste,
    /// @brief `paste` for pasting as plain text, whose listeners can read only the clipboard's plain text.
    PasteAsPlainText,
  };

  consteval ClipboardEventKind MaxEnumValue(ClipboardEventKind) noexcept
  {
    return ClipboardEventKind::PasteAsPlainText;
  }

  /// @brief The Clipboard API's algorithms.
  /// @see https://w3c.github.io/clipboard-apis/#clipboard-actions
  class ClipboardAlgorithms
  {
  public:
    /// @brief Fires the clipboard event @p kind in @p document, at the element where its selection starts, or
    /// its body. If a `copy` or `cut` is cancelled, what its listeners set in the clipboard data is written
    /// to the system clipboard. Afterwards the clipboard data can't be read or written.
    /// @return Whether the action's default steps run: the event wasn't cancelled, or there was nothing to
    /// fire it at.
    /// @see https://w3c.github.io/clipboard-apis/#fire-a-clipboard-event
    KRYS_NODISCARD static bool FireClipboardEvent(Document &document, ClipboardEventKind kind) noexcept;

    /// @brief Fires `clipboardchange` at @p document's window, if it has a sticky activation or may read the
    /// clipboard: now if it has system focus, or else once it gains it.
    /// @note Hosts call it whenever the system clipboard changes, whoever changed it.
    /// @see https://w3c.github.io/clipboard-apis/#fire-a-clipboardchange-event
    static void FireClipboardChangeEvent(Document &document) noexcept;

    /// @brief Fires the `clipboardchange` that @p document put off while it didn't have system focus.
    /// @see https://w3c.github.io/clipboard-apis/#h-document-focus-steps
    static void DocumentGainedSystemFocus(Document &document) noexcept;

    /// @brief Writes what a cancelled `copy` or `cut` event's listeners set in @p clipboardData to the system
    /// clipboard. If they set nothing but cleared it, the system clipboard is cleared of what they cleared.
    /// @see https://w3c.github.io/clipboard-apis/#write-content-to-the-clipboard
    static void WriteContentToClipboard(DataTransfer &clipboardData) noexcept;

    /// @brief The name the system clipboard gives the representation of @p mimeType, following
    /// @p convention.
    /// @return The name, or empty if the type isn't one the specification names.
    /// @see https://w3c.github.io/clipboard-apis/#os-specific-well-known-format
    KRYS_NODISCARD static utf8_stringview OsSpecificWellKnownFormat(ClipboardConvention convention,
                                                                    utf8_stringview mimeType) noexcept;

    /// @brief The MIME type of the system clipboard's representation named @p osFormatName, following
    /// @p convention.
    /// @return The MIME type, or none if the name isn't one the specification names.
    /// @see https://w3c.github.io/clipboard-apis/#to-well-known-mime-type-from-os-specific-format
    KRYS_NODISCARD static Maybe<utf8_string>
      WellKnownMimeTypeFromOsSpecificFormat(ClipboardConvention convention,
                                            utf8_stringview osFormatName) noexcept;

    /// @brief Whether @p type is a MIME type whose essence is `text/plain`, `text/html` or `image/png`.
    /// @see https://w3c.github.io/clipboard-apis/#mandatory-data-types-x
    KRYS_NODISCARD static bool IsMandatoryDataType(utf8_stringview type) noexcept;

    /// @brief Whether @p type is a MIME type whose essence is `text/uri-list` or `image/svg+xml`, or a MIME
    /// type after a `web ` prefix (a web custom format).
    /// @see https://w3c.github.io/clipboard-apis/#optional-data-types-x
    KRYS_NODISCARD static bool IsOptionalDataType(utf8_stringview type) noexcept;

    /// @brief Whether @p type is in the optional unsanitized data types: the types a page may ask to read
    /// unsanitized, `text/html`.
    /// @see https://w3c.github.io/clipboard-apis/#optional-unsanitized-data-types
    KRYS_NODISCARD static bool IsOptionalUnsanitizedDataType(utf8_stringview type) noexcept;

    /// @brief The name of the representation that maps web custom formats' MIME types to theirs.
    /// @see https://w3c.github.io/clipboard-apis/#to-os-specific-custom-map-name
    KRYS_NODISCARD static utf8_stringview OsSpecificCustomMapName(ClipboardConvention convention) noexcept;

    /// @brief The prefix of web custom formats' representations' names, which their indices follow.
    /// @see https://w3c.github.io/clipboard-apis/#to-os-specific-custom-name
    KRYS_NODISCARD static utf8_stringview OsSpecificCustomName(ClipboardConvention convention) noexcept;

    /// @brief Each MIME type and representation name in the JSON of a web custom format map, or empty if it
    /// isn't a JSON object of strings.
    KRYS_NODISCARD static List<Pair<utf8_string, utf8_string>>
      ParseWebCustomFormatMap(utf8_stringview json) noexcept;

    /// @brief Appends a representation to @p representations for each web custom format the system
    /// clipboard's first item lists, whose data `getType()` reads.
    /// @see https://w3c.github.io/clipboard-apis/#read-web-custom-format
    static void ReadWebCustomFormat(SystemClipboard &systemClipboard,
                                    List<ClipboardItemRepresentation> &representations) noexcept;

    /// @brief The system clipboard item that writing @p items and @p presentationStyle makes, each blob a
    /// representation: the well-known types under their names, and the rest as web custom formats.
    /// @see https://w3c.github.io/clipboard-apis/#write-blobs-and-option-to-the-clipboard
    KRYS_NODISCARD static SystemClipboardItem
      WriteBlobsAndOptionToClipboard(ClipboardConvention convention, Span<const Ref<Blob>> items,
                                     ClipboardPresentationStyle presentationStyle) noexcept;

    /// @brief Adds @p items to @p systemClipboardItem as web custom formats, with the map of their types.
    /// @see https://w3c.github.io/clipboard-apis/#write-web-custom-formats
    static void WriteWebCustomFormats(ClipboardConvention convention, Span<const Ref<Blob>> items,
                                      SystemClipboardItem &systemClipboardItem) noexcept;
  };
}
