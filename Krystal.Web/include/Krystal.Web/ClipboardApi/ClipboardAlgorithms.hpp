#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"

namespace krys::web
{
  class DataTransfer;
  class Document;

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

    /// @brief Writes what a cancelled `copy` or `cut` event's listeners set in @p clipboardData to the system
    /// clipboard, if they set anything.
    /// @see https://w3c.github.io/clipboard-apis/#write-content-to-the-clipboard
    static void WriteContentToClipboard(DataTransfer &clipboardData) noexcept;
  };
}
