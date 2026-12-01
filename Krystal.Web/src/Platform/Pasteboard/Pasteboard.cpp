/*
 * Copyright (C) 2017 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Platform/Pasteboard/Pasteboard.hpp"
#include "Krystal.Core/Containers/ListHashSet.hpp"
#include "Krystal.Image/ImageDecoder.hpp"
#include "Krystal.Web/ClipboardApi/ClipboardAlgorithms.hpp"
#include "Krystal.Web/ClipboardApi/SystemClipboard.hpp"
#include "Krystal.Web/Platform/Pasteboard/DragData.hpp"
#include "Krystal.Web/Platform/PlatformStrategies.hpp"
#include <algorithm>
#include <array>

namespace krys::web
{
  namespace
  {
    enum ClipboardDataType
    {
      ClipboardDataTypeText,
      ClipboardDataTypeMarkup,
      ClipboardDataTypeURIList,
      ClipboardDataTypeUrl,
      ClipboardDataTypeImage,
      ClipboardDataTypeUnknown,
    };

    KRYS_NODISCARD SystemClipboard *GetSystemClipboard() noexcept
    {
      return PlatformStrategies::Singleton().GetSystemClipboard();
    }

    KRYS_NODISCARD ClipboardDataType SelectionDataTypeFromHTMLClipboardType(utf8_stringview type) noexcept
    {
      // From the Mac port: Ignore any trailing charset - JS strings are
      // Unicode, which encapsulates the charset issue.
      if (type == u8"text/plain")
      {
        return ClipboardDataTypeText;
      }
      if (type == u8"text/html")
      {
        return ClipboardDataTypeMarkup;
      }
      if (type == u8"Files" || type == u8"text/uri-list")
      {
        return ClipboardDataTypeURIList;
      }

      // Not a known type, so just default to using the text portion.
      return ClipboardDataTypeUnknown;
    }

    constexpr std::array<utf8_stringview, 6> ImageTypes {
      u8"image/png",   u8"image/jpeg", u8"image/gif", u8"image/bmp", u8"image/vnd.microsoft.icon",
      u8"image/x-icon"};

    KRYS_NODISCARD utf8_stringview ImageTypeToFakeFilename(utf8_stringview type) noexcept
    {
      if (type == u8"image/png")
      {
        return u8"image.png";
      }
      if (type == u8"image/jpeg")
      {
        return u8"image.jpeg";
      }
      if (type == u8"image/gif")
      {
        return u8"image.gif";
      }
      if (type == u8"image/bmp")
      {
        return u8"image.bmp";
      }
      if (type == u8"image/vnd.microsoft.icon" || type == u8"image/x-icon")
      {
        return u8"image.ico";
      }

      krys_debug_assert(false);
      return {};
    }

    /// @brief The name of the system clipboard's representation of MIME @p type: the specification's for the
    /// well-known types, and the type itself for the rest (pages' custom data, and images Krystal.Web reads).
    KRYS_NODISCARD utf8_string SystemClipboardRepresentationName(const SystemClipboard &clipboard,
                                                                 utf8_stringview type) noexcept
    {
      auto name = ClipboardAlgorithms::OsSpecificWellKnownFormat(clipboard.Convention(), type);
      return utf8_string(name.empty() ? type : name);
    }

    KRYS_NODISCARD Ref<SharedBuffer> SharedBufferFromText(utf8_stringview text) noexcept
    {
      const auto *bytes = reinterpret_cast<const uint8 *>(text.data());
      return SharedBuffer::Create(Span<const uint8>(bytes, text.size()));
    }

    KRYS_NODISCARD utf8_string TextFromSharedBuffer(const SharedBuffer &buffer) noexcept
    {
      auto span = buffer.GetSpan();
      return utf8_string(reinterpret_cast<const char8_t *>(span.data()), span.size());
    }

    /// @brief The names of the representations of the system clipboard's first item, which is the one that's
    /// pasted.
    KRYS_NODISCARD List<utf8_string> FirstItemRepresentationNames(SystemClipboard &clipboard) noexcept
    {
      auto items = clipboard.Items();
      return items.empty() ? List<utf8_string>() : krys::move(items.front().RepresentationNames);
    }

    KRYS_NODISCARD RefPtr<SharedBuffer> ReadSystemClipboard(SystemClipboard &clipboard,
                                                            utf8_stringview type) noexcept
    {
      return clipboard.ReadRepresentation(0, SystemClipboardRepresentationName(clipboard, type));
    }

    /// @brief The MIME types the system clipboard's first item is in: the well-known ones, `text/uri-list`
    /// for files, and pages' custom data.
    KRYS_NODISCARD List<utf8_string> SystemClipboardTypes(SystemClipboard &clipboard) noexcept
    {
      List<utf8_string> types;
      auto filesName = clipboard.FilesRepresentationName();
      for (auto &name : FirstItemRepresentationNames(clipboard))
      {
        if (auto mimeType =
              ClipboardAlgorithms::WellKnownMimeTypeFromOsSpecificFormat(clipboard.Convention(), name))
        {
          types.push_back(krys::move(*mimeType));
        }
        else if (name == filesName)
        {
          types.emplace_back(u8"text/uri-list");
        }
        else if (name == PasteboardCustomData::WebType())
        {
          types.push_back(krys::move(name));
        }
      }
      return types;
    }

    KRYS_NODISCARD bool Contains(const List<utf8_string> &types, utf8_stringview type) noexcept
    {
      return std::ranges::find(types, type) != types.end();
    }

    /// @brief The paths of the files on the system clipboard.
    KRYS_NODISCARD List<utf8_string> SystemClipboardFilePaths(SystemClipboard &clipboard) noexcept
    {
      List<utf8_string> paths;
      auto buffer = clipboard.ReadRepresentation(0, clipboard.FilesRepresentationName());
      if (!buffer)
      {
        return paths;
      }
      auto text = TextFromSharedBuffer(*buffer);
      utf8_stringview remaining = text;
      while (!remaining.empty())
      {
        auto lineBreak = remaining.find(u8'\n');
        if (auto path = remaining.substr(0, lineBreak); !path.empty())
        {
          paths.emplace_back(path);
        }
        remaining = lineBreak == utf8_stringview::npos ? utf8_stringview() : remaining.substr(lineBreak + 1);
      }
      return paths;
    }

    /// @brief The system clipboard's @p type as a string: its text, its markup, or its files' URLs.
    KRYS_NODISCARD utf8_string ReadSystemClipboardString(SystemClipboard &clipboard,
                                                         utf8_stringview type) noexcept
    {
      if (type == u8"text/uri-list")
      {
        utf8_string uriList;
        for (auto &path : SystemClipboardFilePaths(clipboard))
        {
          if (!uriList.empty())
          {
            uriList += u8"\r\n";
          }
          uriList += net::Url::FileUrlWithFileSystemPath(path).String();
        }
        return uriList;
      }
      if (!type.starts_with(u8"text/plain") && type != u8"text/html")
      {
        return {};
      }
      auto buffer = ReadSystemClipboard(clipboard, type);
      return buffer ? TextFromSharedBuffer(*buffer) : utf8_string();
    }

    /// @brief Replaces what's on the system clipboard with @p data, as one item.
    void WriteSystemClipboard(SystemClipboard &clipboard, const SelectionData &data) noexcept
    {
      SystemClipboardItem item;
      auto add = [&](utf8_stringview type, Ref<SharedBuffer> buffer)
      {
        item.Representations.push_back(
          {SystemClipboardRepresentationName(clipboard, type), krys::move(buffer)});
      };

      // A URI list with no text is written as the text, for applications that paste only text.
      if (data.HasText())
      {
        add(u8"text/plain", SharedBufferFromText(data.Text()));
      }
      else if (data.HasURIList())
      {
        add(u8"text/plain", SharedBufferFromText(data.URIList()));
      }
      if (data.HasMarkup())
      {
        add(u8"text/html", SharedBufferFromText(data.Markup()));
      }
      for (auto &[type, buffer] : data.Buffers())
      {
        add(type, buffer);
      }
      if (auto &customData = data.CustomData())
      {
        add(PasteboardCustomData::WebType(), ShareRef(*customData));
      }

      SystemClipboardData clipboardData;
      clipboardData.push_back(krys::move(item));
      clipboard.Write(clipboardData);
    }
  }

  UniquePtr<Pasteboard> Pasteboard::CreateForCopyAndPaste() noexcept
  {
    return CreateUnique<Pasteboard>();
  }

  UniquePtr<Pasteboard> Pasteboard::CreateForDragAndDrop() noexcept
  {
    return CreateUnique<Pasteboard>(SelectionData());
  }

  UniquePtr<Pasteboard> Pasteboard::Create(const DragData &dragData) noexcept
  {
    krys_debug_assert(dragData.PlatformData());
    return CreateUnique<Pasteboard>(*dragData.PlatformData());
  }

  Pasteboard::Pasteboard(SelectionData &&selectionData) noexcept : _selectionData(krys::move(selectionData))
  {
  }

  Pasteboard::Pasteboard(const SelectionData &selectionData) noexcept : _selectionData(selectionData)
  {
  }

  bool Pasteboard::IsSafeTypeForDOMToReadAndWrite(utf8_stringview type) noexcept
  {
    return type == u8"text/plain" || type == u8"text/html" || type == u8"text/uri-list";
  }

  bool Pasteboard::CanExposeUrlToDOMWhenPasteboardContainsFiles(utf8_stringview urlString) noexcept
  {
    net::Url url({}, urlString);
    return url.ProtocolIsInHttpFamily() || url.ProtocolIsBlob() || url.ProtocolIsData();
  }

  List<utf8_string> Pasteboard::ReadAllStrings(utf8_stringview type) noexcept
  {
    auto result = ReadString(type);
    if (result.empty())
    {
      return {};
    }

    return {krys::move(result)};
  }

  void Pasteboard::WriteString(utf8_stringview type, utf8_stringview data) noexcept
  {
    krys_debug_assert(_selectionData);
    switch (SelectionDataTypeFromHTMLClipboardType(type))
    {
      case ClipboardDataTypeURIList:
      case ClipboardDataTypeUrl:     _selectionData->SetURIList(data); break;
      case ClipboardDataTypeMarkup:  _selectionData->SetMarkup(data); break;
      case ClipboardDataTypeText:    _selectionData->SetText(data); break;
      case ClipboardDataTypeUnknown:
      case ClipboardDataTypeImage:   break;
    }
  }

  void Pasteboard::WritePlainText(utf8_stringview text, SmartReplaceOption smartReplaceOption) noexcept
  {
    if (_selectionData)
    {
      _selectionData->ClearAll();
      _selectionData->SetText(text);
      _selectionData->SetCanSmartReplace(smartReplaceOption == CanSmartReplace);
    }
    else
    {
      SelectionData data;
      data.SetText(text);
      data.SetCanSmartReplace(smartReplaceOption == CanSmartReplace);
      if (auto *clipboard = GetSystemClipboard())
      {
        WriteSystemClipboard(*clipboard, data);
      }
    }
  }

  void Pasteboard::SetDragImage(DragImage, const PointI &) noexcept
  {
  }

  void Pasteboard::Write(const PasteboardUrl &pasteboardUrl) noexcept
  {
    krys_debug_assert(!pasteboardUrl.Url.IsEmpty());
    if (_selectionData)
    {
      _selectionData->ClearAll();
      _selectionData->SetUrl(pasteboardUrl.Url, pasteboardUrl.Title);
    }
    else
    {
      SelectionData data;
      data.SetUrl(pasteboardUrl.Url, pasteboardUrl.Title);
      if (auto *clipboard = GetSystemClipboard())
      {
        WriteSystemClipboard(*clipboard, data);
      }
    }
  }

  void Pasteboard::Write(const PasteboardImage &pasteboardImage) noexcept
  {
    if (_selectionData)
    {
      _selectionData->ClearAll();
      if (!pasteboardImage.Url.Url.IsEmpty())
      {
        _selectionData->SetUrl(pasteboardImage.Url.Url, pasteboardImage.Url.Title);
        _selectionData->SetMarkup(pasteboardImage.Url.Markup);
      }
    }
    else
    {
      SelectionData data;
      if (!pasteboardImage.Url.Url.IsEmpty())
      {
        data.SetUrl(pasteboardImage.Url.Url, pasteboardImage.Url.Title);
        data.SetMarkup(pasteboardImage.Url.Markup);
      }
      if (auto *clipboard = GetSystemClipboard())
      {
        WriteSystemClipboard(*clipboard, data);
      }
    }
  }

  void Pasteboard::Write(const PasteboardWebContent &pasteboardContent) noexcept
  {
    PasteboardCustomData customData;
    customData.SetOrigin(pasteboardContent.ContentOrigin);
    if (_selectionData)
    {
      _selectionData->ClearAll();
      _selectionData->SetText(pasteboardContent.Text);
      _selectionData->SetMarkup(pasteboardContent.Markup);
      _selectionData->SetCanSmartReplace(pasteboardContent.CanSmartCopyOrDelete);
      _selectionData->SetCustomData(customData.CreateSharedBuffer());
    }
    else
    {
      SelectionData data;
      data.SetText(pasteboardContent.Text);
      data.SetMarkup(pasteboardContent.Markup);
      data.SetCanSmartReplace(pasteboardContent.CanSmartCopyOrDelete);
      data.SetCustomData(customData.CreateSharedBuffer());
      if (auto *clipboard = GetSystemClipboard())
      {
        WriteSystemClipboard(*clipboard, data);
      }
    }
  }

  void Pasteboard::Clear() noexcept
  {
    if (!_selectionData)
    {
      if (auto *clipboard = GetSystemClipboard())
      {
        clipboard->Clear();
      }
      return;
    }

    // We do not clear filenames. According to the spec: "The clearData() method
    // does not affect whether any files were included in the drag, so the types
    // attribute's list might still not be empty after calling clearData() (it would
    // still contain the "Files" string if any files were included in the drag)."
    _selectionData->ClearAllExceptFilenames();
  }

  void Pasteboard::Clear(utf8_stringview type) noexcept
  {
    krys_debug_assert(_selectionData);
    switch (SelectionDataTypeFromHTMLClipboardType(type))
    {
      case ClipboardDataTypeURIList:
      case ClipboardDataTypeUrl:     _selectionData->ClearURIList(); break;
      case ClipboardDataTypeMarkup:  _selectionData->ClearMarkup(); break;
      case ClipboardDataTypeText:    _selectionData->ClearText(); break;
      case ClipboardDataTypeImage:   break;
      case ClipboardDataTypeUnknown: _selectionData->ClearAll(); break;
    }
  }

  void Pasteboard::Read(PasteboardPlainText &text, PlainTextUrlReadingPolicy) noexcept
  {
    if (auto *clipboard = GetSystemClipboard())
    {
      text.Text = ReadSystemClipboardString(*clipboard, u8"text/plain");
    }
  }

  // FIXME: Images on the system clipboard, with readImage.
  void Pasteboard::Read(PasteboardWebContentReader &reader, WebContentReadingPolicy policy) noexcept
  {
    reader.SetContentOrigin(ReadOrigin());

    if (_selectionData)
    {
      if (_selectionData->HasMarkup() && reader.ReadHTML(_selectionData->Markup()))
      {
        return;
      }

      if (policy == WebContentReadingPolicy::OnlyRichTextTypes)
      {
        return;
      }

      if (_selectionData->HasFilenames() && reader.ReadFilePaths(_selectionData->Filenames()))
      {
        return;
      }

      if (_selectionData->HasText() && reader.ReadPlainText(_selectionData->Text()))
      {
        return;
      }

      return;
    }

    auto *clipboard = GetSystemClipboard();
    if (!clipboard)
    {
      return;
    }

    auto types = SystemClipboardTypes(*clipboard);
    if (Contains(types, u8"text/html"))
    {
      auto text = ReadSystemClipboardString(*clipboard, u8"text/html");
      if (!text.empty() && reader.ReadHTML(text))
      {
        return;
      }
    }

    if (policy == WebContentReadingPolicy::OnlyRichTextTypes)
    {
      return;
    }

    if (Contains(types, u8"text/uri-list"))
    {
      if (reader.ReadFilePaths(SystemClipboardFilePaths(*clipboard)))
      {
        return;
      }
    }

    if (Contains(types, u8"text/plain"))
    {
      auto text = ReadSystemClipboardString(*clipboard, u8"text/plain");
      if (!text.empty() && reader.ReadPlainText(text))
      {
        return;
      }
    }
  }

  void Pasteboard::Read(PasteboardFileReader &reader) noexcept
  {
    if (_selectionData)
    {
      for (const auto &filePath : _selectionData->Filenames())
      {
        reader.ReadFilename(filePath);
      }
      return;
    }

    auto *clipboard = GetSystemClipboard();
    if (!clipboard)
    {
      return;
    }

    auto filePaths = SystemClipboardFilePaths(*clipboard);
    if (!filePaths.empty())
    {
      for (const auto &filePath : filePaths)
      {
        reader.ReadFilename(filePath);
      }
      return;
    }

    for (auto imageType : ImageTypes)
    {
      if (!reader.ShouldReadBuffer(imageType))
      {
        continue;
      }
      if (auto buffer = ReadBuffer(imageType))
      {
        reader.ReadBuffer(ImageTypeToFakeFilename(imageType), imageType, buffer);
        return;
      }
    }
  }

  bool Pasteboard::HasData() noexcept
  {
    if (_selectionData)
    {
      return _selectionData->HasText() || _selectionData->HasMarkup() || _selectionData->HasURIList()
             || _selectionData->HasCustomData();
    }
    auto *clipboard = GetSystemClipboard();
    return clipboard && !SystemClipboardTypes(*clipboard).empty();
  }

  List<utf8_string> Pasteboard::TypesSafeForBindings(utf8_stringview origin) noexcept
  {
    if (_selectionData)
    {
      ListHashSet<utf8_string> types;
      if (auto &buffer = _selectionData->CustomData())
      {
        auto customData = PasteboardCustomData::FromSharedBuffer(*buffer);
        if (customData.Origin() == origin)
        {
          for (auto &type : customData.OrderedTypes())
          {
            types.insert(type);
          }
        }
      }

      if (_selectionData->HasText())
      {
        types.insert(u8"text/plain");
      }
      if (_selectionData->HasMarkup())
      {
        types.insert(u8"text/html");
      }
      if (_selectionData->HasURIList())
      {
        types.insert(u8"text/uri-list");
      }

      return List<utf8_string>(types.begin(), types.end());
    }

    auto *clipboard = GetSystemClipboard();
    if (!clipboard)
    {
      return {};
    }

    // The custom data's types if a page of the origin wrote it, and the types that are safe for any page.
    ListHashSet<utf8_string> types;
    if (auto buffer = ReadSystemClipboard(*clipboard, PasteboardCustomData::WebType()))
    {
      auto customData = PasteboardCustomData::FromSharedBuffer(*buffer);
      if (customData.Origin() == origin)
      {
        for (auto &type : customData.OrderedTypes())
        {
          types.insert(type);
        }
      }
    }
    for (auto &type : SystemClipboardTypes(*clipboard))
    {
      if (IsSafeTypeForDOMToReadAndWrite(type))
      {
        types.insert(type);
      }
    }
    return List<utf8_string>(types.begin(), types.end());
  }

  utf8_string Pasteboard::ReadOrigin() noexcept
  {
    if (_selectionData)
    {
      if (auto &buffer = _selectionData->CustomData())
      {
        return PasteboardCustomData::FromSharedBuffer(*buffer).Origin();
      }

      return {};
    }

    // FIXME: cache custom data?
    if (auto buffer = ReadBuffer(PasteboardCustomData::WebType()))
    {
      return PasteboardCustomData::FromSharedBuffer(*buffer).Origin();
    }

    return {};
  }

  utf8_string Pasteboard::ReadString(utf8_stringview type) noexcept
  {
    if (!_selectionData)
    {
      auto *clipboard = GetSystemClipboard();
      return clipboard ? ReadSystemClipboardString(*clipboard, type) : utf8_string();
    }

    switch (SelectionDataTypeFromHTMLClipboardType(type))
    {
      case ClipboardDataTypeURIList: return _selectionData->URIList();
      case ClipboardDataTypeUrl:     return _selectionData->GetUrl().String();
      case ClipboardDataTypeMarkup:  return _selectionData->Markup();
      case ClipboardDataTypeText:    return _selectionData->Text();
      case ClipboardDataTypeUnknown:
      case ClipboardDataTypeImage:   break;
    }

    return {};
  }

  Maybe<utf8_string> Pasteboard::ReadStringInCustomData(utf8_stringview type) noexcept
  {
    if (_selectionData)
    {
      if (auto &buffer = _selectionData->CustomData())
      {
        return PasteboardCustomData::FromSharedBuffer(*buffer).ReadStringInCustomData(type);
      }

      return null;
    }

    // FIXME: cache custom data?
    if (auto buffer = ReadBuffer(PasteboardCustomData::WebType()))
    {
      return PasteboardCustomData::FromSharedBuffer(*buffer).ReadStringInCustomData(type);
    }

    return null;
  }

  Pasteboard::FileContentState Pasteboard::GetFileContentState() noexcept
  {
    if (_selectionData)
    {
      return _selectionData->Filenames().empty() ? FileContentState::NoFileOrImageData
                                                 : FileContentState::MayContainFilePaths;
    }

    auto *clipboard = GetSystemClipboard();
    if (!clipboard)
    {
      return FileContentState::NoFileOrImageData;
    }

    auto types = SystemClipboardTypes(*clipboard);
    if (Contains(types, u8"text/uri-list") && !SystemClipboardFilePaths(*clipboard).empty())
    {
      return FileContentState::MayContainFilePaths;
    }

    bool hasImage = std::ranges::any_of(types, [](const utf8_string &type)
                                        { return img::ImageDecoder::SupportsMimeType(type); });
    return hasImage ? FileContentState::MayContainFilePaths : FileContentState::NoFileOrImageData;
  }

  // FIXME: The smart paste type on the system clipboard, with writing it.
  bool Pasteboard::CanSmartReplaceContents() noexcept
  {
    if (_selectionData)
    {
      return _selectionData->CanSmartReplace();
    }
    return false;
  }

  void Pasteboard::WriteMarkup(utf8_stringview) noexcept
  {
  }

  void Pasteboard::WriteCustomData(const List<PasteboardCustomData> &data) noexcept
  {
    if (_selectionData)
    {
      if (!data.empty())
      {
        const auto &customData = data[0];
        customData.ForEachPlatformString([this](auto &type, auto &string) { WriteString(type, string); });
        if (customData.HasSameOriginCustomData() || !customData.Origin().empty())
        {
          _selectionData->SetCustomData(customData.CreateSharedBuffer());
        }
      }
      return;
    }

    // The first item's platform strings and buffers, and its serialised custom data: the system clipboard
    // holds one page's data at a time.
    auto *clipboard = GetSystemClipboard();
    if (!clipboard || data.empty())
    {
      return;
    }

    SelectionData selectionData;
    const auto &customData = data[0];
    customData.ForEachPlatformStringOrBuffer(
      [&selectionData](auto &type, auto &stringOrBuffer)
      {
        if (auto *buffer = std::get_if<Ref<SharedBuffer>>(&stringOrBuffer))
        {
          selectionData.AddBuffer(type, *buffer);
        }
        else if (auto *string = std::get_if<Maybe<utf8_string>>(&stringOrBuffer); string && *string)
        {
          switch (SelectionDataTypeFromHTMLClipboardType(type))
          {
            case ClipboardDataTypeText:    selectionData.SetText(**string); break;
            case ClipboardDataTypeMarkup:  selectionData.SetMarkup(**string); break;
            case ClipboardDataTypeURIList: selectionData.SetURIList(**string); break;
            case ClipboardDataTypeUrl:
            case ClipboardDataTypeImage:
            case ClipboardDataTypeUnknown: break;
          }
        }
      });
    if (customData.HasSameOriginCustomData() || !customData.Origin().empty())
    {
      selectionData.SetCustomData(customData.CreateSharedBuffer());
    }
    WriteSystemClipboard(*clipboard, selectionData);
  }

  void Pasteboard::RemoveTypes(Span<const utf8_string> types) noexcept
  {
    krys_debug_assert(!_selectionData);
    auto *clipboard = GetSystemClipboard();
    if (!clipboard)
    {
      return;
    }

    // Each type is a representation of its own, and a page's types are also in its custom data, which is
    // written again without them.
    Maybe<PasteboardCustomData> customData;
    if (auto buffer = ReadSystemClipboard(*clipboard, PasteboardCustomData::WebType()))
    {
      customData = PasteboardCustomData::FromSharedBuffer(*buffer);
    }
    bool customDataChanged = false;
    List<utf8_string> names;
    for (auto &type : types)
    {
      if (type == u8"text/uri-list")
      {
        names.push_back(clipboard->FilesRepresentationName());
      }
      else
      {
        names.push_back(SystemClipboardRepresentationName(*clipboard, type));
      }
      if (customData && Contains(customData->OrderedTypes(), type))
      {
        customData->Clear(type);
        customDataChanged = true;
      }
    }

    clipboard->RemoveRepresentations(names);
    if (customDataChanged)
    {
      SystemClipboardRepresentation representation {utf8_string(PasteboardCustomData::WebType()),
                                                    customData->CreateSharedBuffer()};
      clipboard->SetRepresentations(Span<const SystemClipboardRepresentation>(&representation, 1));
    }
  }

  RefPtr<SharedBuffer> Pasteboard::ReadBuffer(utf8_stringview type) noexcept
  {
    if (_selectionData)
    {
      return ShareRefPtr(_selectionData->Buffer(type));
    }
    auto *clipboard = GetSystemClipboard();
    if (!clipboard || type.starts_with(u8"text/"))
    {
      return nullptr;
    }
    return ReadSystemClipboard(*clipboard, type);
  }
}
