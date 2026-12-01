#include "Krystal.Booey/SystemClipboard.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.PAL/Clipboard.hpp"

namespace krys::boo
{
  namespace
  {
    KRYS_NODISCARD List<pal::ClipboardRepresentation>
      ToPALRepresentations(Span<const web::SystemClipboardRepresentation> representations) noexcept
    {
      List<pal::ClipboardRepresentation> palRepresentations;
      for (auto &representation : representations)
      {
        auto span = representation.Data->GetSpan();
        palRepresentations.push_back({representation.Name, List<uint8>(span.begin(), span.end())});
      }
      return palRepresentations;
    }
  }

  web::ClipboardConvention SystemClipboard::Convention() const noexcept
  {
    switch (pal::GetClipboardConvention())
    {
      case pal::ClipboardConvention::Windows: return web::ClipboardConvention::Windows;
      case pal::ClipboardConvention::MacOS:   return web::ClipboardConvention::MacOS;
      case pal::ClipboardConvention::Linux:   return web::ClipboardConvention::Linux;
    }
    krys_debug_assert(false);
    return web::ClipboardConvention::Windows;
  }

  utf8_string SystemClipboard::FilesRepresentationName() const noexcept
  {
    return utf8_string(pal::ClipboardFormatName(pal::StandardClipboardFormat::Files));
  }

  web::ClipboardChangeCount SystemClipboard::ChangeCount() noexcept
  {
    return pal::GetClipboardChangeCount();
  }

  List<web::SystemClipboardItemInfo> SystemClipboard::Items() noexcept
  {
    List<web::SystemClipboardItemInfo> items;
    for (auto &item : pal::GetClipboardItems())
    {
      items.push_back({krys::move(item.RepresentationNames)});
    }
    return items;
  }

  RefPtr<SharedBuffer>
    SystemClipboard::ReadRepresentation(uint32 itemIndex, utf8_stringview name,
                                        Maybe<web::ClipboardChangeCount> changeCount) noexcept
  {
    auto data = pal::ReadClipboardRepresentation(name, itemIndex, changeCount);
    if (!data)
    {
      return nullptr;
    }
    return SharedBuffer::Create(krys::move(*data));
  }

  void SystemClipboard::Write(const web::SystemClipboardData &data) noexcept
  {
    List<pal::ClipboardItem> items;
    for (auto &item : data)
    {
      items.push_back({ToPALRepresentations(item.Representations)});
    }
    (void)pal::WriteClipboard(items);
  }

  void SystemClipboard::Clear() noexcept
  {
    (void)pal::ClearClipboard();
  }

  void SystemClipboard::RemoveRepresentations(Span<const utf8_string> names) noexcept
  {
    (void)pal::RemoveClipboardRepresentations(names);
  }

  void SystemClipboard::SetRepresentations(
    Span<const web::SystemClipboardRepresentation> representations) noexcept
  {
    (void)pal::SetClipboardRepresentations(ToPALRepresentations(representations));
  }
}
