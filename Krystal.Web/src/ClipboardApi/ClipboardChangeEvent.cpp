#include "Krystal.Web/ClipboardApi/ClipboardChangeEvent.hpp"
#include "Krystal.Core/Move.hpp"

namespace krys::web
{
  ClipboardChangeEvent::ClipboardChangeEvent(DOMStringAtom type,
                                             const ClipboardChangeEventInit &eventInitDict) noexcept
      // 1. Set this.types to a clone of eventInitDict["types"].
      // 2. Set this.changeId to eventInitDict["changeId"].
      : Event(krys::move(type), eventInitDict), _types(eventInitDict.Types), _changeId(eventInitDict.ChangeId)
  {
  }

  ClipboardChangeEvent::~ClipboardChangeEvent() noexcept = default;
}
