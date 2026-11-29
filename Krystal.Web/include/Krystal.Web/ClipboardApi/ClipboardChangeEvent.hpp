#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Dom/Events/Event.hpp"
#include "Krystal.Web/Dom/Types/DOMString.hpp"

namespace krys::web
{
  /// @see https://w3c.github.io/clipboard-apis/#dictdef-clipboardchangeeventinit
  struct ClipboardChangeEventInit : EventInit
  {
    /// @see https://w3c.github.io/clipboard-apis/#dom-clipboardchangeeventinit-types
    List<DOMString> Types;
    /// @brief The system clipboard's change count (DIFFERENCES.md).
    /// @see https://w3c.github.io/clipboard-apis/#dom-clipboardchangeeventinit-changeid
    uint64 ChangeId {0};
  };

  /// @brief Fired at the window as the system clipboard changes, with the mandatory data types it holds.
  /// @see https://w3c.github.io/clipboard-apis/#clipboardchangeevent
  class ClipboardChangeEvent final : public Event
  {
  private:
    List<DOMString> _types;
    uint64 _changeId {0};

  public:
    using dictionary_type = ClipboardChangeEventInit;

    /// @see https://w3c.github.io/clipboard-apis/#clipboardchangeevent-clipboardchangeevent-type-eventinitdict
    ClipboardChangeEvent(DOMStringAtom type, const ClipboardChangeEventInit &eventInitDict = {}) noexcept;

    ~ClipboardChangeEvent() noexcept override;

    /// @see https://w3c.github.io/clipboard-apis/#dom-clipboardchangeevent-types
    KRYS_NODISCARD const List<DOMString> &Types() const noexcept
    {
      return _types;
    }

    /// @see https://w3c.github.io/clipboard-apis/#dom-clipboardchangeevent-changeid
    KRYS_NODISCARD uint64 ChangeId() const noexcept
    {
      return _changeId;
    }

  protected:
    KRYS_NODISCARD bool IsClipboardChangeEvent() const noexcept final
    {
      return true;
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::ClipboardChangeEvent)
  KRYS_NODISCARD static bool IsType(const krys::web::Event &event) noexcept
  {
    return event.IsClipboardChangeEvent();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
