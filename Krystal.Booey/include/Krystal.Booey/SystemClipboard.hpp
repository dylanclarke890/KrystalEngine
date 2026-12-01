#pragma once

#include "Krystal.Web/ClipboardApi/SystemClipboard.hpp"

namespace krys::boo
{
  /// @brief Krystal.Web's system clipboard: Krystal.PAL's, whose contents the active window owns.
  class SystemClipboard final : public web::SystemClipboard
  {
  public:
    KRYS_NODISCARD web::ClipboardConvention Convention() const noexcept override;

    KRYS_NODISCARD utf8_string FilesRepresentationName() const noexcept override;

    KRYS_NODISCARD web::ClipboardChangeCount ChangeCount() noexcept override;

    KRYS_NODISCARD List<web::SystemClipboardItemInfo> Items() noexcept override;

    KRYS_NODISCARD RefPtr<SharedBuffer>
      ReadRepresentation(uint32 itemIndex, utf8_stringview name,
                         Maybe<web::ClipboardChangeCount> changeCount = null) noexcept override;

    void Write(const web::SystemClipboardData &data) noexcept override;

    void Clear() noexcept override;

    void RemoveRepresentations(Span<const utf8_string> names) noexcept override;

    void SetRepresentations(Span<const web::SystemClipboardRepresentation> representations) noexcept override;
  };
}
