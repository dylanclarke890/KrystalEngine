#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/Dom/Events/Event.hpp"

namespace krys::web
{
  /// @see https://html.spec.whatwg.org/multipage/nav-history-apis.html#pagetransitioneventinit
  struct PageTransitionEventInit : EventInit
  {
    bool Persisted {false};
  };

  /// @brief `pageshow` and `pagehide`: a document is shown or hidden as its frame navigates.
  /// @see https://html.spec.whatwg.org/multipage/nav-history-apis.html#the-pagetransitionevent-interface
  class PageTransitionEvent final : public Event
  {
  private:
    bool _persisted {false};

  public:
    /// @brief The dictionary its constructor takes.
    using dictionary_type = PageTransitionEventInit;

    /// @see https://html.spec.whatwg.org/#dom-pagetransitionevent-pagetransitionevent
    PageTransitionEvent(DOMStringAtom type, const PageTransitionEventInit &eventInitDict = {}) noexcept;

    /// @brief A trusted page transition event, which bubbles and is cancelable.
    KRYS_NODISCARD static Ref<PageTransitionEvent> Create(const DOMStringAtom &type, bool persisted) noexcept;

#pragma region PageTransitionEvent - https://html.spec.whatwg.org/multipage/nav-history-apis.html#pagetransitionevent

    /// @brief Whether the document comes from, or goes into, the back/forward cache.
    /// @see https://html.spec.whatwg.org/multipage/nav-history-apis.html#dom-pagetransitionevent-persisted
    KRYS_NODISCARD bool Persisted() const noexcept
    {
      return _persisted;
    }

#pragma endregion

    KRYS_NODISCARD bool IsPageTransitionEvent() const noexcept final
    {
      return true;
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::PageTransitionEvent)
  KRYS_NODISCARD static bool IsType(const krys::web::Event &event) noexcept
  {
    return event.IsPageTransitionEvent();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
