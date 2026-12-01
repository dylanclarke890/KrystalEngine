#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Dom/Events/EventTarget.hpp"
#include "Krystal.Web/Dom/Types/DOMString.hpp"
#include "Krystal.Web/Dom/Types/ExceptionOr.hpp"
#include "Krystal.Web/Dom/Types/Promise.hpp"

namespace krys::web
{
  class ClipboardItem;
  class Document;

  /// @see https://w3c.github.io/clipboard-apis/#typedefdef-clipboarditems
  /// @see https://w3c.github.io/clipboard-apis/#clipboard-items
  using ClipboardItems = List<Ref<ClipboardItem>>;

  /// @see https://w3c.github.io/clipboard-apis/#dictdef-clipboardunsanitizedformats
  struct ClipboardUnsanitizedFormats
  {
    /// @brief The types to read unsanitized, if any were given.
    Maybe<List<DOMString>> Unsanitized;
  };

  /// @brief Reads and writes the system clipboard when asked, settling promises with what it holds.
  /// @note Its document must have focus. Reading needs a transient activation and the editor client's
  /// `CanPaste`; writing needs a transient activation and its `CanCopyCut`.
  /// @see https://w3c.github.io/clipboard-apis/#clipboard
  class Clipboard final : public EventTarget
  {
  private:
    /// @brief Its relevant realm's document.
    WeakPtr<Document> _document;

    explicit Clipboard(Document &document) noexcept;

  public:
    ~Clipboard() noexcept override;

    KRYS_NODISCARD static Ref<Clipboard> Create(Document &document) noexcept;

#pragma region Clipboard - https://w3c.github.io/clipboard-apis/#clipboard-interface

    /// @brief A promise of the items on the system clipboard, whose data their `GetType()` reads.
    /// @return An `InvalidStateError` if the document is gone.
    /// @see https://w3c.github.io/clipboard-apis/#dom-clipboard-read
    KRYS_NODISCARD ExceptionOr<Ref<Promise<ClipboardItems>>>
      Read(const ClipboardUnsanitizedFormats &formats = {}) noexcept;

    /// @brief A promise of the system clipboard's text.
    /// @return An `InvalidStateError` if the document is gone.
    /// @see https://w3c.github.io/clipboard-apis/#dom-clipboard-readtext
    KRYS_NODISCARD ExceptionOr<Ref<Promise<DOMString>>> ReadText() noexcept;

    /// @brief Replaces what's on the system clipboard with @p data, once its data is fulfilled.
    /// @return An `InvalidStateError` if the document is gone.
    /// @see https://w3c.github.io/clipboard-apis/#dom-clipboard-write
    KRYS_NODISCARD ExceptionOr<Ref<Promise<void>>> Write(ClipboardItems data) noexcept;

    /// @brief Replaces what's on the system clipboard with the text @p data.
    /// @return An `InvalidStateError` if the document is gone.
    /// @see https://w3c.github.io/clipboard-apis/#dom-clipboard-writetext
    KRYS_NODISCARD ExceptionOr<Ref<Promise<void>>> WriteText(DOMStringView data) noexcept;

#pragma endregion

  private:
    /// @see https://w3c.github.io/clipboard-apis/#check-clipboard-read-permission
    KRYS_NODISCARD static bool CheckClipboardReadPermission(Document &document) noexcept;

    /// @see https://w3c.github.io/clipboard-apis/#check-clipboard-write-permission
    KRYS_NODISCARD static bool CheckClipboardWritePermission(Document &document) noexcept;
  };
}
