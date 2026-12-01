#include "Krystal.Web/Html/EventLoop/EventLoop.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/Time/ThreadTimers.hpp"
#include "Krystal.Core/Time/Timer.hpp"
#include "Krystal.Web/Dom/Events/EventNames.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Types/Promise.hpp"
#include "Krystal.Web/Html/Events/PromiseRejectionEvent.hpp"
#include <algorithm>

namespace krys::web::html
{
  EventLoop::EventLoop() noexcept = default;

  EventLoop::~EventLoop() noexcept = default;

  EventLoop &EventLoop::Current() noexcept
  {
    // Only the main thread has an event loop; a job mustn't reach it.
    static MainThreadNeverDestroyed<EventLoop> eventLoop;
    return eventLoop;
  }

  bool EventLoop::DrainInbox() noexcept
  {
    if (!_inbox.Drain())
    {
      return false;
    }
    PerformMicrotaskCheckpoint();
    return true;
  }

  void EventLoop::QueueTask(TaskSource source, Steps &&steps) noexcept
  {
    _taskQueue.push_back({source, krys::move(steps)});
  }

  void EventLoop::QueueTask(TaskSource source, web::Document &document, Steps &&steps,
                            StoppedDocumentTask whenStopped) noexcept
  {
    _taskQueue.push_back({source, krys::move(steps), CreateWeakPtr(&document), true, whenStopped});
  }

  WeakPtr<web::Document> EventLoop::WeakDocument(web::Document &document) noexcept
  {
    return CreateWeakPtr(&document);
  }

  void EventLoop::QueueDocumentTask(TaskSource source, WeakPtr<web::Document> &&document,
                                    Steps &&steps) noexcept
  {
    _taskQueue.push_back({source, krys::move(steps), krys::move(document), true});
  }

  namespace
  {
    enum class TaskState : uint8
    {
      Runnable,
      Suspended,
      Dropped,
    };

    template <typename TTask>
    KRYS_NODISCARD TaskState StateOf(const TTask &task) noexcept
    {
      if (!task.HasDocument)
      {
        return TaskState::Runnable;
      }
      auto *document = task.Document.get();
      if (!document || document->ActiveDOMObjectsAreStopped())
      {
        return task.WhenStopped == StoppedDocumentTask::Run ? TaskState::Runnable : TaskState::Dropped;
      }
      return document->ScheduledTasksAreSuspended() ? TaskState::Suspended : TaskState::Runnable;
    }
  }

  bool EventLoop::HasPendingTasks() const noexcept
  {
    return std::ranges::any_of(_taskQueue,
                               [](const Task &task) { return StateOf(task) == TaskState::Runnable; });
  }

  void EventLoop::QueueMicrotask(Steps &&steps) noexcept
  {
    _microtaskQueue.push(krys::move(steps));
  }

  void EventLoop::PerformMicrotaskCheckpoint() noexcept
  {
    // 1. If the event loop's performing a microtask checkpoint is true, then return.
    if (_performingMicrotaskCheckpoint)
    {
      return;
    }

    // 2. Set the event loop's performing a microtask checkpoint to true.
    _performingMicrotaskCheckpoint = true;

    // 3. While the event loop's microtask queue is not empty: dequeue the oldest microtask and run it.
    while (!_microtaskQueue.empty())
    {
      Steps microtask = krys::move(_microtaskQueue.front());
      _microtaskQueue.pop();
      microtask();
    }

    // 4. For each environment settings object settingsObject whose responsible event loop is this event loop,
    //    notify about rejected promises given settingsObject's global object.
    // (There's one list of them, as there are no globals.)
    NotifyAboutRejectedPromises();

    // NOTE: steps 5-6 (IndexedDB transactions, ClearKeptObjects) need scripting.

    // 7. Set the event loop's performing a microtask checkpoint to false.
    _performingMicrotaskCheckpoint = false;
  }

  void EventLoop::TrackRejectedPromise(Ref<web::PromiseBase> promise) noexcept
  {
    // https://html.spec.whatwg.org/multipage/webappapis.html#the-hostpromiserejectiontracker-implementation
    // 6. If operation is "reject":
    // 6a. Append promise to global's about-to-be-notified rejected promises list.
    _aboutToBeNotifiedRejectedPromises.push_back(krys::move(promise));
  }

  // https://html.spec.whatwg.org/multipage/webappapis.html#notify-about-rejected-promises
  void EventLoop::NotifyAboutRejectedPromises() noexcept
  {
    // 1. Let list be a clone of global's about-to-be-notified rejected promises list.
    // 3. Empty global's about-to-be-notified rejected promises list.
    auto list = std::exchange(_aboutToBeNotifiedRejectedPromises, {});
    // (A promise handled since leaves the list, as HostPromiseRejectionTracker's "handle" operation removes
    // it.)
    std::erase_if(list, [](const Ref<web::PromiseBase> &promise) { return promise->IsHandled(); });

    // 2. If list is empty, then return.
    // 4. Queue a global task on the DOM manipulation task source given global to run the following step:
    // (One for each document whose promises are in the list, as each stands in for a global; the promises of
    // documents that are gone are dropped, as their tasks would be.)
    while (!list.empty())
    {
      auto *document = list.front()->RelevantDocument();
      List<Ref<web::PromiseBase>> promisesOfDocument;
      List<Ref<web::PromiseBase>> rest;
      for (const auto &promise : list)
      {
        (promise->RelevantDocument() == document ? promisesOfDocument : rest).push_back(promise);
      }
      list = krys::move(rest);
      if (!document)
      {
        continue;
      }

      QueueTask(TaskSource::DOMManipulation, *document,
                [promises = krys::move(promisesOfDocument)]
                {
                  // 4a. For each promise p of list:
                  for (const auto &promise : promises)
                  {
                    // 4a.i. If p.[[PromiseIsHandled]] is true, then continue.
                    if (promise->IsHandled())
                    {
                      continue;
                    }

                    // 4a.ii. Let notCanceled be the result of firing an event named unhandledrejection at
                    //        global, using PromiseRejectionEvent, with the cancelable attribute initialized
                    //        to true, the promise attribute initialized to p, and the reason attribute
                    //        initialized to p.[[PromiseResult]].
                    Ref document = ShareRef(*promise->RelevantDocument());
                    document->DispatchWindowEvent(*web::PromiseRejectionEvent::Create(
                      web::event_names::UnhandledRejection, *promise, true));

                    // 4a.iii. If notCanceled is true, then the user agent may report p.[[PromiseResult]] to a
                    //         developer console.
                    // (There's no developer console.)

                    // 4a.iv. If p.[[PromiseIsHandled]] is false, then append p to global's outstanding
                    //        rejected promises weak set.
                    if (!promise->IsHandled())
                    {
                      promise->_isOutstandingRejection = true;
                    }
                  }
                });
    }
  }

  bool EventLoop::RunNextTask() noexcept
  {
    // Let taskQueue be one of the event loop's task queues, containing at least one runnable task; the oldest
    // runnable task is taken. Tasks of documents that went away are dropped.
    for (auto iterator = _taskQueue.begin(); iterator != _taskQueue.end();)
    {
      auto state = StateOf(*iterator);
      if (state == TaskState::Suspended)
      {
        ++iterator;
        continue;
      }
      if (state == TaskState::Dropped)
      {
        iterator = _taskQueue.erase(iterator);
        continue;
      }

      Task task = krys::move(*iterator);
      _taskQueue.erase(iterator);
      task.Steps();
      PerformMicrotaskCheckpoint();
      return true;
    }
    return false;
  }

  // https://html.spec.whatwg.org/multipage/timers-and-user-prompts.html#run-steps-after-a-timeout
  void EventLoop::ScheduleTask(MonotonicTime::duration timeout, TaskSource source, Steps &&steps) noexcept
  {
    // 1.-3. Let timerKey be a new unique internal value. [...] Set global's map of active timers[timerKey] to
    //       startTime plus milliseconds.
    // (There's no map of active timers, as nothing reads it.)
    // 4. Run the following steps in parallel:
    // 4a. If global is a Window object, wait until global's associated Document has been fully active for a
    //     further milliseconds milliseconds (not necessarily consecutively).
    // (This waits for the host's time to pass; a document's own timers are suspended with it.)
    // 4b. Wait until any invocations of this algorithm that had the same global and orderingIdentifier, that
    //     started before this one, and whose milliseconds is less than or equal to this one's, have
    //     completed.
    // (Timers due at the same time fire in the order they were started.)
    // 4d. Perform completionSteps.
    auto timer = CreateUnique<Timer>([this, source, steps = krys::move(steps)]() mutable
                                     { QueueTask(source, krys::move(steps)); });
    timer->StartOneShot(timeout);
    _scheduledTasks.push_back(krys::move(timer));
  }

  void EventLoop::RunUntilIdle() noexcept
  {
    PerformMicrotaskCheckpoint();

    while (true)
    {
      bool drained = DrainInbox();
      bool fired = ThreadTimers::Current().FireTimersDue();
      if (fired)
      {
        PerformMicrotaskCheckpoint();
      }
      bool ranTask = false;
      while (RunNextTask())
      {
        ranTask = true;
      }
      if (!drained && !fired && !ranTask)
      {
        break;
      }
    }

    std::erase_if(_scheduledTasks, [](const UniquePtr<Timer> &timer) { return !timer->IsActive(); });
  }

  void EventLoop::Run(MonotonicTime::duration now, Maybe<MonotonicTime::duration> budget) noexcept
  {
    auto start = MonotonicTime::Now();
    auto &timers = ThreadTimers::Current();
    timers.SetCurrentTime(now);

    PerformMicrotaskCheckpoint();
    (void)DrainInbox();
    if (timers.FireTimersDue())
    {
      PerformMicrotaskCheckpoint();
    }

    while (!budget || MonotonicTime::Now() - start < *budget)
    {
      if (!RunNextTask())
      {
        break;
      }
    }

    std::erase_if(_scheduledTasks, [](const UniquePtr<Timer> &timer) { return !timer->IsActive(); });
  }

  MonotonicTime::duration EventLoop::Now() noexcept
  {
    return ThreadTimers::Current().CurrentTime();
  }

  Maybe<MonotonicTime::duration> EventLoop::NextWakeTime() const noexcept
  {
    if (HasPendingTasks() || HasPendingMicrotasks() || _inbox.HasTasks())
    {
      return Now();
    }
    return ThreadTimers::Current().NextFireTime();
  }
}
