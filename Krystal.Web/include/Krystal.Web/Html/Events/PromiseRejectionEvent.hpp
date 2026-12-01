#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Dom/Events/Event.hpp"
#include "Krystal.Web/Dom/Types/Exception.hpp"
#include "Krystal.Web/Dom/Types/Promise.hpp"

namespace krys::web
{
  /// @see https://html.spec.whatwg.org/multipage/webappapis.html#promiserejectioneventinit
  struct PromiseRejectionEventInit : EventInit
  {
    /// @note A plain pointer: the event takes its own reference. It's required.
    PromiseBase *Promise {nullptr};
    Maybe<Exception> Reason;
  };

  /// @brief Fired at a window when a promise of its realm is rejected and nothing has handled it by the task
  /// after the next microtask checkpoint (`unhandledrejection`, cancelable), and when one it was told of is
  /// handled later (`rejectionhandled`).
  /// @see https://html.spec.whatwg.org/multipage/webappapis.html#unhandled-promise-rejections
  class PromiseRejectionEvent final : public Event
  {
  private:
    Ref<PromiseBase> _promise;
    Maybe<Exception> _reason;

  public:
    /// @brief The dictionary its constructor takes.
    using dictionary_type = PromiseRejectionEventInit;

    /// @see https://html.spec.whatwg.org/multipage/webappapis.html#dom-promiserejectionevent-promiserejectionevent
    PromiseRejectionEvent(DOMStringAtom type, const PromiseRejectionEventInit &eventInitDict) noexcept;

    /// @brief A trusted event of type @p type about @p promise, with its exception as the reason.
    KRYS_NODISCARD static Ref<PromiseRejectionEvent> Create(const DOMStringAtom &type, PromiseBase &promise,
                                                            bool isCancelable) noexcept;

#pragma region PromiseRejectionEvent - https://html.spec.whatwg.org/multipage/webappapis.html#promiserejectionevent

    /// @brief The promise it's about: one a listener can handle, or mark as handled.
    /// @see https://html.spec.whatwg.org/multipage/webappapis.html#dom-promiserejectionevent-promise
    KRYS_NODISCARD PromiseBase &Promise() const noexcept
    {
      return *_promise;
    }

    /// @brief Why the promise was rejected.
    /// @see https://html.spec.whatwg.org/multipage/webappapis.html#dom-promiserejectionevent-reason
    KRYS_NODISCARD const Maybe<Exception> &Reason() const noexcept
    {
      return _reason;
    }

#pragma endregion

    KRYS_NODISCARD bool IsPromiseRejectionEvent() const noexcept final
    {
      return true;
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::PromiseRejectionEvent)
  KRYS_NODISCARD static bool IsType(const krys::web::Event &event) noexcept
  {
    return event.IsPromiseRejectionEvent();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
