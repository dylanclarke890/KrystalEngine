#include "Krystal.PAL/Platform.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.PAL/Clipboard.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>

#define NOMINMAX
#include <windows.h>

#include "Krystal.PAL/Win32/DropTarget.hpp"

#include <ole2.h>
#include <shellapi.h>
#include <shellscalingapi.h>
#include <shlobj.h>
#include <shlwapi.h>

#pragma comment(lib, "Ole32.lib")
#pragma comment(lib, "Shcore.lib")
#pragma comment(lib, "Shell32.lib")
#pragma comment(lib, "Shlwapi.lib")
#pragma comment(lib, "Winmm.lib")

namespace krys::pal
{
  namespace
  {
    /// @brief Whether OLE was initialised on the thread, for the windows' drop targets.
    bool OleInitialised = false;
  }

  void Initialise() noexcept
  {
    SetTimerPrecision();
    OleInitialised = SUCCEEDED(::OleInitialize(nullptr));
  }

  void Shutdown() noexcept
  {
    if (OleInitialised)
    {
      ::OleUninitialize();
      OleInitialised = false;
    }

    // Reset timer precision to default
    TIMECAPS timeCaps {};

    auto result = ::timeGetDevCaps(&timeCaps, sizeof(timeCaps));
    krys_assert(result != TIMERR_NOCANDO);

    if (timeCaps.wPeriodMin > 0)
    {
      ::timeEndPeriod(timeCaps.wPeriodMin);
    }
  }

  int GetDPIForWindow(NativeHandle windowHandle) noexcept
  {
    if (!windowHandle.IsValid())
    {
      windowHandle = GetActiveWindow();
    }

    auto window = windowHandle.As<HWND>();
    return static_cast<int>(::GetDpiForWindow(window));
  }

  NativeHandle GetActiveWindow() noexcept
  {
    return NativeHandle(::GetActiveWindow());
  }

  uint SetTimerPrecision(Maybe<uint> min) noexcept
  {
    TIMECAPS timeCaps {};

    {
      auto result = ::timeGetDevCaps(&timeCaps, sizeof(timeCaps));
      krys_assert(result != TIMERR_NOCANDO);
    }

    auto minUint = min.has_value() ? min.value() : 0;
    const uint &period = ::std::max(timeCaps.wPeriodMin, minUint);
    {
      auto result = ::timeBeginPeriod(period);
      krys_assert(result != TIMERR_NOCANDO);
    }

    return period;
  }

  void Sleep(milliseconds duration) noexcept
  {
    ::Sleep(static_cast<unsigned long>(duration.count()));
  }

  PointingDevices GetPointingDevices() noexcept
  {
    PointingDevices devices;
    devices.Mouse = ::GetSystemMetrics(SM_MOUSEPRESENT) != 0;
    const int digitizer = ::GetSystemMetrics(SM_DIGITIZER);
    const bool ready = (digitizer & NID_READY) != 0;
    devices.Touch = ready && (digitizer & (NID_INTEGRATED_TOUCH | NID_EXTERNAL_TOUCH)) != 0;
    devices.Pen = ready && (digitizer & (NID_INTEGRATED_PEN | NID_EXTERNAL_PEN)) != 0;
    devices.MaxTouchPoints = devices.Touch ? static_cast<uint32>(::GetSystemMetrics(SM_MAXIMUMTOUCHES)) : 0;
    return devices;
  }

  WheelScrollSettings GetWheelScrollSettings() noexcept
  {
    WheelScrollSettings settings;

    UINT lines = 0;
    if (::SystemParametersInfoW(SPI_GETWHEELSCROLLLINES, 0, &lines, 0))
    {
      if (lines == WHEEL_PAGESCROLL)
      {
        settings.Lines = null;
      }
      else
      {
        settings.Lines = static_cast<uint32>(lines);
      }
    }

    UINT chars = 0;
    if (::SystemParametersInfoW(SPI_GETWHEELSCROLLCHARS, 0, &chars, 0))
    {
      settings.Chars = static_cast<uint32>(chars);
    }
    return settings;
  }

  namespace
  {
    // The clipboard's text uses Windows line breaks.
    KRYS_NODISCARD utf8_string ToWindowsLineBreaks(utf8_stringview text) noexcept
    {
      utf8_string windowsText;
      windowsText.reserve(text.size());
      for (auto c : text)
      {
        if (c == u8'\n')
        {
          windowsText.push_back(u8'\r');
        }
        windowsText.push_back(c);
      }
      return windowsText;
    }

    // Windows line breaks become LFs, and lone CRs too.
    KRYS_NODISCARD utf8_string FromWindowsLineBreaks(utf8_stringview windowsText) noexcept
    {
      utf8_string text;
      text.reserve(windowsText.size());
      for (size_t i = 0; i < windowsText.size(); ++i)
      {
        if (windowsText[i] == u8'\r')
        {
          text.push_back(u8'\n');
          if (i + 1 < windowsText.size() && windowsText[i + 1] == u8'\n')
          {
            ++i;
          }
          continue;
        }
        text.push_back(windowsText[i]);
      }
      return text;
    }

    KRYS_NODISCARD std::wstring ToWide(utf8_stringview text) noexcept
    {
      const auto *bytes = reinterpret_cast<const char *>(text.data());
      const int length = static_cast<int>(text.size());
      const int wideLength = length ? ::MultiByteToWideChar(CP_UTF8, 0, bytes, length, nullptr, 0) : 0;
      std::wstring wide(static_cast<size_t>(wideLength), L'\0');
      if (wideLength)
      {
        ::MultiByteToWideChar(CP_UTF8, 0, bytes, length, wide.data(), wideLength);
      }
      return wide;
    }

    KRYS_NODISCARD utf8_string FromWide(const wchar_t *wide, int wideLength) noexcept
    {
      const int length =
        wideLength ? ::WideCharToMultiByte(CP_UTF8, 0, wide, wideLength, nullptr, 0, nullptr, nullptr) : 0;
      utf8_string text(static_cast<size_t>(length), u8'\0');
      if (length)
      {
        ::WideCharToMultiByte(CP_UTF8, 0, wide, wideLength, reinterpret_cast<char *>(text.data()), length,
                              nullptr, nullptr);
      }
      return text;
    }

    KRYS_NODISCARD HGLOBAL CreateGlobal(const void *data, size_t size) noexcept
    {
      HGLOBAL memory = ::GlobalAlloc(GMEM_MOVEABLE, size ? size : 1);
      if (!memory)
      {
        return nullptr;
      }
      if (auto *destination = ::GlobalLock(memory))
      {
        if (size)
        {
          std::memcpy(destination, data, size);
        }
        ::GlobalUnlock(memory);
      }
      return memory;
    }

    KRYS_NODISCARD HGLOBAL CreateGlobalText(utf8_stringview text) noexcept
    {
      auto wide = ToWide(ToWindowsLineBreaks(text));
      return CreateGlobal(wide.c_str(), (wide.size() + 1) * sizeof(wchar_t));
    }

    KRYS_NODISCARD UINT HTMLClipboardFormat() noexcept
    {
      static const UINT format = ::RegisterClipboardFormatW(L"HTML Format");
      return format;
    }

    // The HTML format: a header of byte offsets, then the markup between fragment markers in a document.
    // See https://learn.microsoft.com/windows/win32/dataxchg/html-clipboard-format.
    KRYS_NODISCARD std::string MarkupToCFHTML(utf8_stringview markup) noexcept
    {
      constexpr std::string_view startMarkup = "<HTML>\n<BODY>\n<!--StartFragment-->\n";
      constexpr std::string_view endMarkup = "\n<!--EndFragment-->\n</BODY>\n</HTML>";
      constexpr size_t headerLength = std::string_view("Version:0.9\n"
                                                       "StartHTML:0000000000\n"
                                                       "EndHTML:0000000000\n"
                                                       "StartFragment:0000000000\n"
                                                       "EndFragment:0000000000\n")
                                        .size();

      const size_t startHTMLOffset = headerLength;
      const size_t startFragmentOffset = startHTMLOffset + startMarkup.size();
      const size_t endFragmentOffset = startFragmentOffset + markup.size();
      const size_t endHTMLOffset = endFragmentOffset + endMarkup.size();

      char header[headerLength + 1];
      std::snprintf(
        header, sizeof(header),
        "Version:0.9\nStartHTML:%010zu\nEndHTML:%010zu\nStartFragment:%010zu\nEndFragment:%010zu\n",
        startHTMLOffset, endHTMLOffset, startFragmentOffset, endFragmentOffset);

      std::string result(header, headerLength);
      result.append(startMarkup);
      result.append(reinterpret_cast<const char *>(markup.data()), markup.size());
      result.append(endMarkup);
      return result;
    }

    KRYS_NODISCARD size_t FindIgnoringASCIICase(std::string_view string, std::string_view lowercaseTarget,
                                                size_t start = 0) noexcept
    {
      if (start > string.size())
      {
        return std::string_view::npos;
      }
      auto it = std::search(string.begin() + static_cast<ptrdiff_t>(start), string.end(),
                            lowercaseTarget.begin(), lowercaseTarget.end(), [](char a, char b)
                            { return (a >= 'A' && a <= 'Z' ? static_cast<char>(a - 'A' + 'a') : a) == b; });
      return it == string.end() ? std::string_view::npos : static_cast<size_t>(it - string.begin());
    }

    KRYS_NODISCARD utf8_string ExtractMarkupFromCFHTML(std::string_view cfhtml) noexcept
    {
      auto markupStart = FindIgnoringASCIICase(cfhtml, "<html");
      auto tagStart = FindIgnoringASCIICase(cfhtml, "startfragment",
                                            markupStart == std::string_view::npos ? 0 : markupStart);
      if (tagStart == std::string_view::npos)
      {
        return {};
      }
      auto fragmentStart = cfhtml.find('>', tagStart);
      if (fragmentStart == std::string_view::npos)
      {
        return {};
      }
      ++fragmentStart;
      auto tagEnd = FindIgnoringASCIICase(cfhtml, "endfragment", fragmentStart);
      auto fragmentEnd =
        tagEnd == std::string_view::npos ? std::string_view::npos : cfhtml.rfind('<', tagEnd);
      if (fragmentEnd == std::string_view::npos || fragmentEnd < fragmentStart)
      {
        return {};
      }

      auto fragment = cfhtml.substr(fragmentStart, fragmentEnd - fragmentStart);
      auto isSpace = [](char c)
      {
        return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
      };
      while (!fragment.empty() && isSpace(fragment.front()))
      {
        fragment.remove_prefix(1);
      }
      while (!fragment.empty() && isSpace(fragment.back()))
      {
        fragment.remove_suffix(1);
      }
      return utf8_string(reinterpret_cast<const char8_t *>(fragment.data()), fragment.size());
    }

    /// @brief Opens the clipboard for the owner window, the active window if null.
    KRYS_NODISCARD bool OpenClipboardForWriting(NativeHandle windowHandle) noexcept
    {
      if (!windowHandle.IsValid())
      {
        windowHandle = GetActiveWindow();
      }
      // Without an owner window, emptying the clipboard leaves it unowned, and setting its data fails.
      return windowHandle.IsValid() && ::OpenClipboard(windowHandle.As<HWND>());
    }

    /// @brief Gives @p memory to the open clipboard as @p format, freeing it if the clipboard doesn't take
    /// it.
    bool SetData(UINT format, HGLOBAL memory) noexcept
    {
      if (!format || !memory)
      {
        if (memory)
        {
          ::GlobalFree(memory);
        }
        return false;
      }
      if (!::SetClipboardData(format, memory))
      {
        // The clipboard owns the memory only once it takes it.
        ::GlobalFree(memory);
        return false;
      }
      return true;
    }

    /// @brief The bytes of the open clipboard's @p format, if it holds that format in memory.
    KRYS_NODISCARD Maybe<std::string> GetOpenClipboardBytes(UINT format) noexcept
    {
      HANDLE memory = ::GetClipboardData(format);
      if (!memory)
      {
        return {};
      }
      const auto *bytes = static_cast<const char *>(::GlobalLock(memory));
      if (!bytes)
      {
        return {};
      }
      std::string result(bytes, ::GlobalSize(memory));
      ::GlobalUnlock(memory);
      return result;
    }

    /// @brief The paths of the files @p drop names.
    KRYS_NODISCARD List<utf8_string> FilesFromDrop(HDROP drop) noexcept
    {
      List<utf8_string> paths;
      const UINT count = ::DragQueryFileW(drop, 0xFF'FF'FF'FF, nullptr, 0);
      for (UINT i = 0; i < count; ++i)
      {
        const UINT length = ::DragQueryFileW(drop, i, nullptr, 0);
        std::wstring path(length + 1, L'\0');
        ::DragQueryFileW(drop, i, path.data(), length + 1);
        paths.push_back(FromWide(path.c_str(), static_cast<int>(length)));
      }
      return paths;
    }

    /// @brief The predefined formats the clipboard lists, by the names .NET gives them. Windows names only
    /// the formats registered by name.
    struct PredefinedClipboardFormat
    {
      UINT Format;
      utf8_stringview Name;
    };

    constexpr PredefinedClipboardFormat PredefinedClipboardFormats[] {
      {CF_UNICODETEXT, u8"UnicodeText"},
      {CF_HDROP, u8"FileDrop"},
      {CF_DIB, u8"DeviceIndependentBitmap"},
    };

    constexpr utf8_stringview HTMLClipboardFormatName = u8"HTML Format";

    /// @brief The format named @p name, registering it if it's new.
    KRYS_NODISCARD UINT ClipboardFormatFromName(utf8_stringview name) noexcept
    {
      for (const auto &predefined : PredefinedClipboardFormats)
      {
        if (predefined.Name == name)
        {
          return predefined.Format;
        }
      }
      return ::RegisterClipboardFormatW(ToWide(name).c_str());
    }

    /// @brief The name of @p format, or none if the clipboard doesn't list it.
    KRYS_NODISCARD Maybe<utf8_string> ClipboardFormatNameOf(UINT format) noexcept
    {
      for (const auto &predefined : PredefinedClipboardFormats)
      {
        if (predefined.Format == format)
        {
          return utf8_string(predefined.Name);
        }
      }
      // Formats registered by name are numbered from 0xC000.
      if (format < 0xC000)
      {
        return {};
      }
      wchar_t name[256];
      const int length = ::GetClipboardFormatNameW(format, name, static_cast<int>(std::size(name)));
      if (length <= 0)
      {
        return {};
      }
      return FromWide(name, length);
    }

    /// @brief The formats the open clipboard lists, with their names.
    KRYS_NODISCARD List<Pair<UINT, utf8_string>> OpenClipboardFormats() noexcept
    {
      List<Pair<UINT, utf8_string>> formats;
      for (UINT format = ::EnumClipboardFormats(0); format; format = ::EnumClipboardFormats(format))
      {
        if (auto name = ClipboardFormatNameOf(format))
        {
          formats.emplace_back(format, krys::move(*name));
        }
      }
      return formats;
    }

    KRYS_NODISCARD List<uint8> ToBytes(utf8_stringview text) noexcept
    {
      const auto *bytes = reinterpret_cast<const uint8 *>(text.data());
      return List<uint8>(bytes, bytes + text.size());
    }

    KRYS_NODISCARD utf8_stringview ToText(const List<uint8> &bytes) noexcept
    {
      return utf8_stringview(reinterpret_cast<const char8_t *>(bytes.data()), bytes.size());
    }

    /// @brief The open clipboard's @p format, in the form it's exchanged in.
    KRYS_NODISCARD Maybe<List<uint8>> ReadOpenClipboardFormat(UINT format) noexcept
    {
      if (format == CF_HDROP)
      {
        auto drop = static_cast<HDROP>(::GetClipboardData(CF_HDROP));
        if (!drop)
        {
          return {};
        }
        utf8_string paths;
        for (auto &path : FilesFromDrop(drop))
        {
          if (!paths.empty())
          {
            paths.push_back(u8'\n');
          }
          paths += path;
        }
        return ToBytes(paths);
      }

      auto bytes = GetOpenClipboardBytes(format);
      if (!bytes)
      {
        return {};
      }
      if (format == CF_UNICODETEXT)
      {
        const auto *wide = reinterpret_cast<const wchar_t *>(bytes->data());
        const int wideLength = static_cast<int>(::wcsnlen(wide, bytes->size() / sizeof(wchar_t)));
        return ToBytes(FromWindowsLineBreaks(FromWide(wide, wideLength)));
      }
      if (format == HTMLClipboardFormat())
      {
        std::string_view cfhtml(bytes->data(), ::strnlen(bytes->data(), bytes->size()));
        return ToBytes(ExtractMarkupFromCFHTML(cfhtml));
      }
      return List<uint8>(bytes->begin(), bytes->end());
    }

    /// @brief A DROPFILES structure naming the files at the LF-separated @p paths.
    KRYS_NODISCARD HGLOBAL CreateGlobalDrop(utf8_stringview paths) noexcept
    {
      // The paths follow the structure, each terminated, and the list ends with an empty one.
      std::wstring list;
      while (!paths.empty())
      {
        auto lineBreak = paths.find(u8'\n');
        auto path = paths.substr(0, lineBreak);
        if (!path.empty())
        {
          list += ToWide(path);
          list.push_back(L'\0');
        }
        paths = lineBreak == utf8_stringview::npos ? utf8_stringview() : paths.substr(lineBreak + 1);
      }
      list.push_back(L'\0');

      const size_t size = sizeof(DROPFILES) + list.size() * sizeof(wchar_t);
      HGLOBAL memory = ::GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, size);
      if (!memory)
      {
        return nullptr;
      }
      if (auto *drop = static_cast<DROPFILES *>(::GlobalLock(memory)))
      {
        drop->pFiles = sizeof(DROPFILES);
        drop->fWide = TRUE;
        std::memcpy(reinterpret_cast<char *>(drop) + sizeof(DROPFILES), list.data(),
                    list.size() * sizeof(wchar_t));
        ::GlobalUnlock(memory);
      }
      return memory;
    }

    /// @brief Memory holding @p data in the OS's form of @p format.
    KRYS_NODISCARD HGLOBAL CreateGlobalForFormat(UINT format, const List<uint8> &data) noexcept;

    /// @brief Rewrites the clipboard without the formats named @p removed or those @p added replace, then
    /// with
    /// @p added. Windows can't remove one format, so the clipboard is emptied and given back the ones that
    /// stay.
    bool RewriteClipboard(Span<const utf8_string> removed, Span<const ClipboardRepresentation> added,
                          NativeHandle windowHandle) noexcept
    {
      if (!OpenClipboardForWriting(windowHandle))
      {
        return false;
      }

      auto replaced = [&](const utf8_string &name)
      {
        return std::ranges::find(removed, name) != removed.end()
               || std::ranges::find(added, name, &ClipboardRepresentation::Name) != added.end();
      };
      List<Pair<UINT, std::string>> kept;
      for (auto &[format, name] : OpenClipboardFormats())
      {
        if (replaced(name))
        {
          continue;
        }
        if (auto bytes = GetOpenClipboardBytes(format))
        {
          kept.emplace_back(format, krys::move(*bytes));
        }
      }

      ::EmptyClipboard();
      bool set = true;
      for (auto &[format, bytes] : kept)
      {
        set &= SetData(format, CreateGlobal(bytes.data(), bytes.size()));
      }
      for (const auto &representation : added)
      {
        const UINT format = ClipboardFormatFromName(representation.Name);
        set &= SetData(format, CreateGlobalForFormat(format, representation.Data));
      }
      ::CloseClipboard();
      return set;
    }

    /// @brief Memory holding @p data in the OS's form of @p format.
    KRYS_NODISCARD HGLOBAL CreateGlobalForFormat(UINT format, const List<uint8> &data) noexcept
    {
      if (format == CF_UNICODETEXT)
      {
        return CreateGlobalText(ToText(data));
      }
      if (format == CF_HDROP)
      {
        return CreateGlobalDrop(ToText(data));
      }
      if (format == HTMLClipboardFormat())
      {
        auto cfhtml = MarkupToCFHTML(ToText(data));
        return CreateGlobal(cfhtml.c_str(), cfhtml.size() + 1);
      }
      return CreateGlobal(data.data(), data.size());
    }
  }

  ClipboardConvention GetClipboardConvention() noexcept
  {
    return ClipboardConvention::Windows;
  }

  utf8_stringview ClipboardFormatName(StandardClipboardFormat format) noexcept
  {
    switch (format)
    {
      case StandardClipboardFormat::Text:  return u8"UnicodeText";
      case StandardClipboardFormat::HTML:  return HTMLClipboardFormatName;
      case StandardClipboardFormat::PNG:   return u8"PNG";
      case StandardClipboardFormat::Files: return u8"FileDrop";
    }
    krys_debug_assert(false);
    return {};
  }

  uint64 GetClipboardChangeCount() noexcept
  {
    return ::GetClipboardSequenceNumber();
  }

  List<ClipboardItemInfo> GetClipboardItems() noexcept
  {
    if (!::OpenClipboard(nullptr))
    {
      return {};
    }
    ClipboardItemInfo item;
    for (auto &[format, name] : OpenClipboardFormats())
    {
      item.RepresentationNames.push_back(krys::move(name));
    }
    ::CloseClipboard();

    // Windows holds one item at most.
    if (item.RepresentationNames.empty())
    {
      return {};
    }
    List<ClipboardItemInfo> items;
    items.push_back(krys::move(item));
    return items;
  }

  bool HasClipboardRepresentation(utf8_stringview name) noexcept
  {
    return ::IsClipboardFormatAvailable(ClipboardFormatFromName(name));
  }

  Maybe<List<uint8>> ReadClipboardRepresentation(utf8_stringview name, uint32 itemIndex,
                                                 Maybe<uint64> changeCount) noexcept
  {
    const UINT format = ClipboardFormatFromName(name);
    if (itemIndex != 0 || !format || !::IsClipboardFormatAvailable(format) || !::OpenClipboard(nullptr))
    {
      return {};
    }

    // Nothing can change the clipboard while it's open.
    Maybe<List<uint8>> data;
    if (!changeCount || *changeCount == ::GetClipboardSequenceNumber())
    {
      data = ReadOpenClipboardFormat(format);
    }
    ::CloseClipboard();
    return data;
  }

  bool WriteClipboard(Span<const ClipboardItem> items, NativeHandle windowHandle) noexcept
  {
    if (!OpenClipboardForWriting(windowHandle))
    {
      return false;
    }
    ::EmptyClipboard();

    // Windows holds one item at most.
    bool set = true;
    if (!items.empty())
    {
      for (const auto &representation : items[0].Representations)
      {
        const UINT format = ClipboardFormatFromName(representation.Name);
        set &= SetData(format, CreateGlobalForFormat(format, representation.Data));
      }
    }
    ::CloseClipboard();
    return set;
  }

  bool ClearClipboard(NativeHandle windowHandle) noexcept
  {
    if (!OpenClipboardForWriting(windowHandle))
    {
      return false;
    }
    bool emptied = ::EmptyClipboard();
    ::CloseClipboard();
    return emptied;
  }

  bool RemoveClipboardRepresentations(Span<const utf8_string> names, NativeHandle windowHandle) noexcept
  {
    return RewriteClipboard(names, {}, windowHandle);
  }

  bool SetClipboardRepresentations(Span<const ClipboardRepresentation> representations,
                                   NativeHandle windowHandle) noexcept
  {
    return RewriteClipboard({}, representations, windowHandle);
  }

  bool SetClipboardText(utf8_stringview text, NativeHandle windowHandle) noexcept
  {
    ClipboardItem item;
    item.Representations.push_back(
      {utf8_string(ClipboardFormatName(StandardClipboardFormat::Text)), ToBytes(text)});
    return WriteClipboard(Span<const ClipboardItem>(&item, 1), windowHandle);
  }

  Maybe<utf8_string> GetClipboardText() noexcept
  {
    auto data = ReadClipboardRepresentation(ClipboardFormatName(StandardClipboardFormat::Text));
    if (!data)
    {
      return {};
    }
    return utf8_string(ToText(*data));
  }

  List<utf8_string> GetClipboardFiles() noexcept
  {
    List<utf8_string> paths;
    auto data = ReadClipboardRepresentation(ClipboardFormatName(StandardClipboardFormat::Files));
    if (!data)
    {
      return paths;
    }
    auto text = ToText(*data);
    while (!text.empty())
    {
      auto lineBreak = text.find(u8'\n');
      paths.emplace_back(text.substr(0, lineBreak));
      text = lineBreak == utf8_stringview::npos ? utf8_stringview() : text.substr(lineBreak + 1);
    }
    return paths;
  }

  namespace
  {
    /// @brief The bytes of @p data's @p format, if it has that format.
    KRYS_NODISCARD Maybe<std::string> GetDragData(IDataObject &data, UINT format) noexcept
    {
      FORMATETC request {static_cast<CLIPFORMAT>(format), nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
      STGMEDIUM medium {};
      if (!format || FAILED(data.GetData(&request, &medium)))
      {
        return {};
      }

      Maybe<std::string> result;
      if (const auto *bytes = static_cast<const char *>(::GlobalLock(medium.hGlobal)))
      {
        result = std::string(bytes, ::GlobalSize(medium.hGlobal));
        ::GlobalUnlock(medium.hGlobal);
      }
      ::ReleaseStgMedium(&medium);
      return result;
    }

    /// @brief The UTF-16 text in @p bytes, up to its terminator.
    KRYS_NODISCARD utf8_string WideText(const std::string &bytes) noexcept
    {
      const auto *wide = reinterpret_cast<const wchar_t *>(bytes.data());
      return FromWide(wide, static_cast<int>(::wcsnlen(wide, bytes.size() / sizeof(wchar_t))));
    }

    /// @brief The text in the system's code page in @p bytes, up to its terminator.
    KRYS_NODISCARD utf8_string AnsiText(const std::string &bytes) noexcept
    {
      const int length = static_cast<int>(::strnlen(bytes.data(), bytes.size()));
      const int wideLength = length ? ::MultiByteToWideChar(CP_ACP, 0, bytes.data(), length, nullptr, 0) : 0;
      std::wstring wide(static_cast<size_t>(wideLength), L'\0');
      if (wideLength)
      {
        ::MultiByteToWideChar(CP_ACP, 0, bytes.data(), length, wide.data(), wideLength);
      }
      return FromWide(wide.c_str(), wideLength);
    }

    /// @brief Firefox's markup format.
    KRYS_NODISCARD UINT TextHTMLFormat() noexcept
    {
      static const UINT format = ::RegisterClipboardFormatW(L"text/html");
      return format;
    }

    KRYS_NODISCARD UINT UrlWFormat() noexcept
    {
      static const UINT format = ::RegisterClipboardFormatW(L"UniformResourceLocatorW");
      return format;
    }

    KRYS_NODISCARD UINT UrlFormat() noexcept
    {
      static const UINT format = ::RegisterClipboardFormatW(L"UniformResourceLocator");
      return format;
    }

    /// @brief Sets @p content's URL to the internet shortcut (a `.url` file) at @p path's, and its title to
    /// the shortcut's name.
    /// @return Whether @p path is an internet shortcut with a URL.
    bool ReadInternetShortcut(utf8_stringview path, DragContent &content) noexcept
    {
      auto widePath = ToWide(path);
      if (::_wcsicmp(::PathFindExtensionW(widePath.c_str()), L".url") != 0)
      {
        return false;
      }

      // The longest URL Windows takes (`INTERNET_MAX_URL_LENGTH`).
      constexpr DWORD maxUrlLength = 2'048 + 32 + 4;
      std::wstring url(maxUrlLength, L'\0');
      const DWORD length = ::GetPrivateProfileStringW(L"InternetShortcut", L"url", nullptr, url.data(),
                                                      maxUrlLength, widePath.c_str());
      if (!length)
      {
        return false;
      }

      content.Url = FromWide(url.c_str(), static_cast<int>(length));
      std::wstring name(::PathFindFileNameW(widePath.c_str()));
      ::PathRemoveExtensionW(name.data());
      content.UrlTitle = FromWide(name.c_str(), static_cast<int>(::wcslen(name.c_str())));
      return true;
    }

    /// @brief Sets @p content's URL and title from @p url, a URL and its title on the next line, if it has
    /// one; else the URL is its own title.
    void SetUrlAndTitle(utf8_string &&url, DragContent &content) noexcept
    {
      auto split = url.find(u8'\n');
      if (split == utf8_string::npos)
      {
        content.UrlTitle = url;
        content.Url = krys::move(url);
        return;
      }
      content.UrlTitle = url.substr(split + 1);
      url.resize(split);
      content.Url = krys::move(url);
    }
  }

  namespace win32
  {
    DragContent ReadDragContent(IDataObject &data) noexcept
    {
      DragContent content;
      if (auto bytes = GetDragData(data, CF_UNICODETEXT))
      {
        content.Text = FromWindowsLineBreaks(WideText(*bytes));
      }
      else if (auto ansiBytes = GetDragData(data, CF_TEXT))
      {
        content.Text = FromWindowsLineBreaks(AnsiText(*ansiBytes));
      }

      // Firefox's markup, else the HTML format's fragment.
      if (auto bytes = GetDragData(data, TextHTMLFormat()))
      {
        content.HTML = WideText(*bytes);
      }
      else if (auto cfhtmlBytes = GetDragData(data, HTMLClipboardFormat()))
      {
        auto markup = ExtractMarkupFromCFHTML(
          std::string_view(cfhtmlBytes->data(), ::strnlen(cfhtmlBytes->data(), cfhtmlBytes->size())));
        if (!markup.empty())
        {
          content.HTML = krys::move(markup);
        }
      }

      FORMATETC filesRequest {CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
      STGMEDIUM files {};
      if (SUCCEEDED(data.GetData(&filesRequest, &files)))
      {
        content.Files = FilesFromDrop(static_cast<HDROP>(files.hGlobal));
        ::ReleaseStgMedium(&files);
      }

      // An internet shortcut dragged is its URL; else the URL formats' URL, with its title.
      if (!content.Files.empty() && ReadInternetShortcut(content.Files.front(), content))
      {
        return content;
      }
      if (auto bytes = GetDragData(data, UrlWFormat()))
      {
        SetUrlAndTitle(WideText(*bytes), content);
      }
      else if (auto ansiBytes = GetDragData(data, UrlFormat()))
      {
        SetUrlAndTitle(AnsiText(*ansiBytes), content);
      }
      return content;
    }
  }
}
