#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/SharedBuffer.hpp"

namespace krys::web
{
  /// @see https://w3c.github.io/clipboard-apis/#system-clipboard-representation
  struct SystemClipboardRepresentation
  {
    /// @see https://w3c.github.io/clipboard-apis/#system-clipboard-representation-name
    utf8_string Name;
    /// @see https://w3c.github.io/clipboard-apis/#system-clipboard-representation-data
    Ref<SharedBuffer> Data;
  };

  /// @see https://w3c.github.io/clipboard-apis/#system-clipboard-item
  struct SystemClipboardItem
  {
    List<SystemClipboardRepresentation> Representations;
  };

  /// @see https://w3c.github.io/clipboard-apis/#system-clipboard-data
  using SystemClipboardData = List<SystemClipboardItem>;

  /// @brief A system clipboard item's representations' names, so their data can be read when it's needed.
  struct SystemClipboardItemInfo
  {
    List<utf8_string> RepresentationNames;
  };

  /// @brief Only whether two are equal means anything.
  /// @see https://w3c.github.io/clipboard-apis/#clipboard-change-count
  using ClipboardChangeCount = uint64;

  /// @brief Whose conventions the system clipboard's representation names follow, which decides the branch
  /// the Clipboard API's OS-specific algorithms take.
  enum class ClipboardConvention : uint8
  {
    Windows,
    MacOS,
    /// @brief Linux, ChromeOS and Android, whose names are MIME types.
    Linux,
  };

  consteval ClipboardConvention MaxEnumValue(ClipboardConvention) noexcept
  {
    return ClipboardConvention::Linux;
  }

  /// @brief The system clipboard, as the host provides it.
  /// @note Representations' data is in these forms, which the host converts to and from the OS's: text is
  /// UTF-8 with LF line breaks, HTML is the UTF-8 markup of the fragment that was copied, and files are their
  /// paths in UTF-8 separated by LFs.
  /// @see https://w3c.github.io/clipboard-apis/#system-clipboard
  class SystemClipboard
  {
  public:
    virtual ~SystemClipboard() noexcept = default;

    KRYS_NODISCARD virtual ClipboardConvention Convention() const noexcept = 0;

    /// @brief The name of the representation that holds files, which the specification doesn't name.
    KRYS_NODISCARD virtual utf8_string FilesRepresentationName() const noexcept = 0;

    /// @see https://w3c.github.io/clipboard-apis/#clipboard-change-count
    KRYS_NODISCARD virtual ClipboardChangeCount ChangeCount() noexcept = 0;

    /// @brief The representations' names of each item on the clipboard, first item first.
    KRYS_NODISCARD virtual List<SystemClipboardItemInfo> Items() noexcept = 0;

    /// @brief The data of the item @p itemIndex's representation @p name.
    /// @param changeCount The change count the caller saw: if the clipboard has changed since, nothing's
    /// read.
    /// @return The data, or null if the item has no such representation or the clipboard has changed.
    KRYS_NODISCARD virtual RefPtr<SharedBuffer>
      ReadRepresentation(uint32 itemIndex, utf8_stringview name,
                         Maybe<ClipboardChangeCount> changeCount = null) noexcept = 0;

    /// @brief Replaces what's on the clipboard with @p data. A platform that holds one item writes the first.
    virtual void Write(const SystemClipboardData &data) noexcept = 0;

    virtual void Clear() noexcept = 0;

    /// @brief Removes the representations named @p names, keeping the rest.
    virtual void RemoveRepresentations(Span<const utf8_string> names) noexcept = 0;

    /// @brief Adds @p representations to the first item, replacing those of the same names and keeping the
    /// rest.
    virtual void SetRepresentations(Span<const SystemClipboardRepresentation> representations) noexcept = 0;
  };
}
