#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Net/MimeType.hpp"
#include "Krystal.Web/ClipboardApi/SystemClipboard.hpp"
#include "Krystal.Web/Dom/Types/DOMString.hpp"
#include "Krystal.Web/Dom/Types/ExceptionOr.hpp"
#include "Krystal.Web/Dom/Types/Promise.hpp"

namespace krys::web
{
  class Blob;
  class Clipboard;
  class Document;

  /// @see https://w3c.github.io/clipboard-apis/#enumdef-presentationstyle
  enum class ClipboardPresentationStyle : uint8
  {
    Unspecified,
    Inline,
    Attachment,
  };

  consteval ClipboardPresentationStyle MaxEnumValue(ClipboardPresentationStyle) noexcept
  {
    return ClipboardPresentationStyle::Attachment;
  }

  /// @see https://w3c.github.io/clipboard-apis/#dictdef-clipboarditemoptions
  struct ClipboardItemOptions
  {
    ClipboardPresentationStyle PresentationStyle {ClipboardPresentationStyle::Unspecified};
  };

  /// @brief What a representation's data is fulfilled with.
  using ClipboardItemValue = Variant<DOMString, Ref<Blob>>;

  /// @see https://w3c.github.io/clipboard-apis/#typedefdef-clipboarditemdata
  using ClipboardItemData = Ref<Promise<ClipboardItemValue>>;

  /// @see https://w3c.github.io/clipboard-apis/#representation
  struct ClipboardItemRepresentation
  {
    /// @see https://w3c.github.io/clipboard-apis/#representation-mime-type
    net::MimeType MimeType;
    /// @brief Whether it's a web custom format, whose type has `web ` before it.
    /// @see https://w3c.github.io/clipboard-apis/#representation-iscustom
    /// @see https://w3c.github.io/clipboard-apis/#web-custom-format
    bool IsCustom {false};
    /// @brief Null for a representation read from the system clipboard, whose data `GetType()` reads from it.
    /// @see https://w3c.github.io/clipboard-apis/#representation-data
    RefPtr<Promise<ClipboardItemValue>> Data;
  };

  /// @brief One item to write to the system clipboard, or one read from it, in each of its types.
  /// @see https://w3c.github.io/clipboard-apis/#clipboarditem
  class ClipboardItem final : public RefCounted<ClipboardItem>
  {
    friend class Clipboard;

  public:
    /// @brief Where on the system clipboard an item read from it is: its index, and its representations'
    /// names.
    struct OriginatingSystemClipboardItem
    {
      uint32 Index {0};
      List<utf8_string> RepresentationNames;
    };

  private:
    /// @brief Its relevant realm's document.
    WeakPtr<Document> _document;
    /// @brief The clipboard item's list of representations and presentation style.
    /// @see https://w3c.github.io/clipboard-apis/#clipboarditem-clipboard-item
    /// @see https://w3c.github.io/clipboard-apis/#clipboard-item
    /// @see https://w3c.github.io/clipboard-apis/#list-of-representations
    List<ClipboardItemRepresentation> _representations;
    /// @see https://w3c.github.io/clipboard-apis/#presentation-style
    ClipboardPresentationStyle _presentationStyle {ClipboardPresentationStyle::Unspecified};
    /// @see https://w3c.github.io/clipboard-apis/#clipboarditem-types-array
    List<DOMString> _types;
    /// @see https://w3c.github.io/clipboard-apis/#clipboarditem-clipboard-change-count-at-read
    Maybe<ClipboardChangeCount> _clipboardChangeCountAtRead;
    /// @see https://w3c.github.io/clipboard-apis/#clipboarditem-originating-system-clipboard-item
    Maybe<OriginatingSystemClipboardItem> _originatingSystemClipboardItem;
    /// @see https://w3c.github.io/clipboard-apis/#clipboarditem-unsanitized-mime-types
    List<DOMString> _unsanitizedMimeTypes;
    /// @see https://w3c.github.io/clipboard-apis/#clipboarditem-representations-with-resolvers
    List<Pair<DOMString, Ref<Promise<Ref<Blob>>>>> _representationsWithResolvers;

    explicit ClipboardItem(Document &document) noexcept;

  public:
    ~ClipboardItem() noexcept;

#pragma region ClipboardItem - https://w3c.github.io/clipboard-apis/#clipboard-item-interface

    /// @param items Each type, `web ` before a web custom format's, and its data.
    /// @return A `TypeError` if @p items is empty, a type isn't a MIME type, or two are the same.
    /// @see https://w3c.github.io/clipboard-apis/#dom-clipboarditem-clipboarditem
    KRYS_NODISCARD static ExceptionOr<Ref<ClipboardItem>>
      Create(Document &document, List<Pair<DOMString, ClipboardItemData>> items,
             const ClipboardItemOptions &options = {}) noexcept;

    /// @see https://w3c.github.io/clipboard-apis/#dom-clipboarditem-presentationstyle
    KRYS_NODISCARD ClipboardPresentationStyle PresentationStyle() const noexcept
    {
      return _presentationStyle;
    }

    /// @see https://w3c.github.io/clipboard-apis/#dom-clipboarditem-types
    KRYS_NODISCARD const List<DOMString> &Types() const noexcept
    {
      return _types;
    }

    /// @brief A promise of the blob of @p type: rejected with a `NotFoundError` if the item has no such type,
    /// or an `InvalidStateError` if it was read from the system clipboard, which has changed since.
    /// @return A `TypeError` if @p type isn't a MIME type (after a `web ` prefix), or an `InvalidStateError`
    /// if the item's document is gone.
    /// @see https://w3c.github.io/clipboard-apis/#dom-clipboarditem-gettype
    KRYS_NODISCARD ExceptionOr<Ref<Promise<Ref<Blob>>>> GetType(DOMStringView type) noexcept;

    /// @brief Whether @p type is a mandatory or optional data type, which can be written to the clipboard.
    /// @see https://w3c.github.io/clipboard-apis/#dom-clipboarditem-supports
    KRYS_NODISCARD static bool Supports(DOMStringView type) noexcept;

#pragma endregion

    KRYS_NODISCARD const List<ClipboardItemRepresentation> &Representations() const noexcept
    {
      return _representations;
    }

  private:
    /// @see https://w3c.github.io/clipboard-apis/#create-a-clipboarditem-object
    KRYS_NODISCARD static Ref<ClipboardItem>
      CreateFromClipboardItem(Document &document,
                              List<ClipboardItemRepresentation> &&representations) noexcept;

    /// @brief Steps 8a.ii.D of `getType()`: reads @p mimeType's representation from the originating system
    /// clipboard item, and settles @p promise with its blob in a task.
    void ReadFromSystemClipboard(Document &document, const net::MimeType &mimeType, bool isCustom,
                                 const Ref<Promise<Ref<Blob>>> &promise) noexcept;
  };
}
