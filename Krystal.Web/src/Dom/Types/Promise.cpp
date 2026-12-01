#include "Krystal.Web/Dom/Types/Promise.hpp"
#include "Krystal.Web/Dom/Events/EventNames.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Html/EventLoop/EventLoop.hpp"
#include "Krystal.Web/Html/Events/PromiseRejectionEvent.hpp"

namespace krys::web
{
  namespace detail
  {
    void QueuePromiseJob(MoveOnlyFunc<void()> job) noexcept
    {
      // A promise's reactions are jobs, which run as microtasks.
      html::EventLoop::Current().QueueMicrotask(krys::move(job));
    }

    WeakPtr<Document> WeakDocument(Document &document) noexcept
    {
      return CreateWeakPtr(&document);
    }
  }

  PromiseBase::PromiseBase(WeakPtr<Document> document) noexcept : _document(krys::move(document))
  {
  }

  PromiseBase::~PromiseBase() noexcept = default;

  Document *PromiseBase::RelevantDocument() const noexcept
  {
    return _document.get();
  }

  // https://tc39.es/ecma262/#sec-rejectpromise
  void PromiseBase::DidReject() noexcept
  {
    // 7. If promise.[[PromiseIsHandled]] is false, perform HostPromiseRejectionTracker(promise, "reject").
    if (!_isHandled)
    {
      html::EventLoop::Current().TrackRejectedPromise(ShareRef(*this));
    }
  }

  // https://tc39.es/ecma262/#sec-performpromisethen
  void PromiseBase::WillAddReaction() noexcept
  {
    // 11. Else (promise.[[PromiseState]] is rejected):
    // 11c. If promise.[[PromiseIsHandled]] is false, perform HostPromiseRejectionTracker(promise, "handle").
    if (RejectionReason() && !_isHandled)
    {
      // https://html.spec.whatwg.org/multipage/webappapis.html#the-hostpromiserejectiontracker-implementation
      // 7. If operation is "handle":
      // 7a. If global's about-to-be-notified rejected promises list contains promise, then remove promise
      // from
      //     that list and return.
      // (It's left out when the list is notified, as it's handled by then.)
      // 7b. If global's outstanding rejected promises weak set does not contain promise, then return.
      // 7c. Remove promise from global's outstanding rejected promises weak set.
      // 7d. Queue a global task on the DOM manipulation task source given global to fire an event named
      //     rejectionhandled at global, using PromiseRejectionEvent, with the promise attribute initialized
      //     to promise, and the reason attribute initialized to promise.[[PromiseResult]].
      auto *document = _document.get();
      if (std::exchange(_isOutstandingRejection, false) && document)
      {
        html::EventLoop::Current().QueueTask(html::TaskSource::DOMManipulation, *document,
                                             [promise = Ref<PromiseBase>(ShareRef(*this))]
                                             {
                                               Ref document = ShareRef(*promise->RelevantDocument());
                                               document->DispatchWindowEvent(*PromiseRejectionEvent::Create(
                                                 event_names::RejectionHandled, *promise, false));
                                             });
      }
    }

    // 12. Set promise.[[PromiseIsHandled]] to true.
    _isHandled = true;
  }
}
