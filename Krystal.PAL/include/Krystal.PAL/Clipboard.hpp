#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Utils/NativeHandle.hpp"

namespace krys::pal
{
  // The system clipboard holds a list of items: each is one thing that was copied, in one or more formats
  // (representations) named as the OS names them. Platforms other than macOS hold one item at most.
  //
  // Representations' data is exchanged in these forms, converted to and from the OS's own:
  // - Text (`ClipboardFormatName(StandardClipboardFormat::Text)`): UTF-8 with LF line breaks.
  // - HTML: the UTF-8 markup of the fragment that was copied, without the OS's wrapping.
  // - Files: the files' paths in UTF-8, separated by LFs.
  // - Any other format: its bytes as they are.

  /// @brief One format of a clipboard item: its name, as the OS names it, and its data.
  struct ClipboardRepresentation
  {
    utf8_string Name;
    List<uint8> Data;
  };

  /// @brief One thing on the clipboard, in each of the formats it's in.
  struct ClipboardItem
  {
    List<ClipboardRepresentation> Representations;
  };

  /// @brief The formats of one thing on the clipboard, without their data.
  struct ClipboardItemInfo
  {
    List<utf8_string> RepresentationNames;
  };

  /// @brief Whose conventions the clipboard's format names follow.
  enum class ClipboardConvention : uint8
  {
    Windows,
    MacOS,
    /// @brief MIME types, as on Linux, ChromeOS and Android.
    Linux,
  };

  consteval ClipboardConvention MaxEnumValue(ClipboardConvention) noexcept
  {
    return ClipboardConvention::Linux;
  }

  /// @brief The formats most applications put on the clipboard, which each OS names differently.
  enum class StandardClipboardFormat : uint8
  {
    Text,
    HTML,
    PNG,
    Files,
  };

  consteval StandardClipboardFormat MaxEnumValue(StandardClipboardFormat) noexcept
  {
    return StandardClipboardFormat::Files;
  }

  KRYS_NODISCARD ClipboardConvention GetClipboardConvention() noexcept;

  /// @brief This OS's name for @p format.
  KRYS_NODISCARD utf8_stringview ClipboardFormatName(StandardClipboardFormat format) noexcept;

  /// @brief A count that changes whenever the clipboard's contents do. Only whether it has changed means
  /// anything.
  KRYS_NODISCARD uint64 GetClipboardChangeCount() noexcept;

  /// @brief The formats each item on the clipboard is in, first item first.
  /// @note On Windows, the formats Windows makes from others (ANSI text from Unicode text, say) and those
  /// that aren't plain memory (bitmap and metafile handles) aren't listed.
  KRYS_NODISCARD List<ClipboardItemInfo> GetClipboardItems() noexcept;

  /// @brief Whether the clipboard's first item is in the format named @p name.
  KRYS_NODISCARD bool HasClipboardRepresentation(utf8_stringview name) noexcept;

  /// @brief Reads the data of the clipboard's item @p itemIndex in the format named @p name.
  /// @param changeCount The change count the caller saw: if the clipboard has changed since, nothing's read.
  /// @return The data, or none if the item isn't in that format, the clipboard has changed or it can't be
  /// opened.
  KRYS_NODISCARD Maybe<List<uint8>> ReadClipboardRepresentation(utf8_stringview name, uint32 itemIndex = 0,
                                                                Maybe<uint64> changeCount = null) noexcept;

  /// @brief Replaces what's on the clipboard with @p items. Platforms that hold one item write the first.
  /// @param windowHandle The window that owns the clipboard's contents; the active window if null.
  /// @return Whether the clipboard took all of it.
  bool WriteClipboard(Span<const ClipboardItem> items, NativeHandle windowHandle = {nullptr}) noexcept;

  /// @brief Empties the clipboard.
  /// @param windowHandle The window that owns the clipboard afterwards; the active window if null.
  /// @return Whether the clipboard was emptied.
  bool ClearClipboard(NativeHandle windowHandle = {nullptr}) noexcept;

  /// @brief Removes the formats named @p names from the clipboard, keeping the rest.
  /// @param windowHandle The window that owns the clipboard afterwards; the active window if null.
  /// @return Whether the clipboard kept the rest.
  /// @note On Windows, the formats that aren't listed by `GetClipboardItems` go too.
  bool RemoveClipboardRepresentations(Span<const utf8_string> names,
                                      NativeHandle windowHandle = {nullptr}) noexcept;

  /// @brief Adds @p representations to the clipboard's first item, replacing those of the same names and
  /// keeping the rest.
  /// @param windowHandle The window that owns the clipboard afterwards; the active window if null.
  /// @return Whether the clipboard took all of it.
  /// @note On Windows, the formats that aren't listed by `GetClipboardItems` go.
  bool SetClipboardRepresentations(Span<const ClipboardRepresentation> representations,
                                   NativeHandle windowHandle = {nullptr}) noexcept;

  /// @brief Puts @p text (UTF-8, with LF line breaks) on the clipboard, replacing what's there.
  /// @param windowHandle The window that owns the clipboard's contents; the active window if null.
  /// @return Whether the clipboard took the text.
  bool SetClipboardText(utf8_stringview text, NativeHandle windowHandle = {nullptr}) noexcept;

  /// @brief Gets the clipboard's text, as UTF-8 with LF line breaks.
  /// @return The text, or none if the clipboard holds no text or can't be opened.
  KRYS_NODISCARD Maybe<utf8_string> GetClipboardText() noexcept;

  /// @brief Gets the paths of the files on the clipboard (copied in a file manager, say).
  KRYS_NODISCARD List<utf8_string> GetClipboardFiles() noexcept;
}
