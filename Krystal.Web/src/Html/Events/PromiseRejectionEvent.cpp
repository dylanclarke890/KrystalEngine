#include "Krystal.Web/Html/Events/PromiseRejectionEvent.hpp"

namespace krys::web
{
  PromiseRejectionEvent::PromiseRejectionEvent(DOMStringAtom type,
                                               const PromiseRejectionEventInit &eventInitDict) noexcept
      : Event(krys::move(type), eventInitDict), _promise(ShareRef(*eventInitDict.Promise)),
        _reason(eventInitDict.Reason)
  {
  }

  Ref<PromiseRejectionEvent> PromiseRejectionEvent::Create(const DOMStringAtom &type, PromiseBase &promise,
                                                           bool isCancelable) noexcept
  {
    // ... with the cancelable attribute initialized to isCancelable, the promise attribute initialized to
    // promise, and the reason attribute initialized to promise.[[PromiseResult]].
    PromiseRejectionEventInit init;
    init.Cancelable = isCancelable;
    init.Promise = &promise;
    if (const auto *reason = promise.RejectionReason())
    {
      init.Reason = *reason;
    }
    auto event = CreateRef<PromiseRejectionEvent>(type, init);
    event->_isTrusted = true;
    return event;
  }
}
