#include "Krystal.Web/Dom/Types/Promise.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Dom/Events/EventListenerHandle.hpp"
#include "Krystal.Web/Dom/Events/EventNames.hpp"
#include "Krystal.Web/Dom/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/Html/EventLoop/EventLoop.hpp"
#include "Krystal.Web/Html/Events/PromiseRejectionEvent.hpp"
#include "Krystal.Web/Html/Window.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include <string>

namespace krys::web::tests
{
  namespace
  {
    /// @brief Records what the reactions saw, in the order they ran. Reactions only ever run as microtasks,
    /// so each test checks the log is empty until it runs them.
    struct PromiseLog
    {
      List<utf8_string> Entries;
      /// @brief The code of the last exception a rejection reaction got.
      Maybe<ExceptionCode> RejectionCode;

      /// @brief A reaction that logs @p entry.
      KRYS_NODISCARD auto Logs(const char8_t *entry) noexcept
      {
        return [this, entry]
        {
          Entries.emplace_back(entry);
        };
      }

      /// @brief A fulfilment reaction for a `Promise<int>` that logs the value.
      KRYS_NODISCARD auto LogsValue() noexcept
      {
        return [this](int value)
        {
          Entries.push_back(u8"value " + ToUtf8(value));
        };
      }

      /// @brief A rejection reaction that logs "rejected", and keeps the exception's code.
      KRYS_NODISCARD auto LogsRejection() noexcept
      {
        return [this](const Exception &exception)
        {
          Entries.emplace_back(u8"rejected");
          RejectionCode = exception.Code();
        };
      }

      KRYS_NODISCARD static utf8_string ToUtf8(int value) noexcept
      {
        auto text = std::to_string(value);
        return utf8_string(text.begin(), text.end());
      }
    };

    /// @brief Runs the reactions queued so far, and those they queue.
    void RunPromiseJobs() noexcept
    {
      html::EventLoop::Current().PerformMicrotaskCheckpoint();
    }

    /// @brief A document in a frame, so it has a window: the realm of the promises a test makes.
    struct PromiseFixture
    {
      Ref<web::Frame> TestFrame {web::Frame::Create()};
      Ref<HTMLDocument> TestDocument {CreateRef<HTMLDocument>()};

      PromiseFixture() noexcept
      {
        TestFrame->SetDocument(ShareRefPtr<web::Document>(TestDocument.get()));
      }
    };

    /// @brief Records the promise rejection events fired at a window: each one's type, and its reason's
    /// code.
    struct RejectionEventLog
    {
      List<utf8_string> Types;
      List<ExceptionCode> Codes;
      EventListenerHandle UnhandledListener;
      EventListenerHandle HandledListener;

      explicit RejectionEventLog(web::Window &window) noexcept
          : UnhandledListener(
              window.AddEventListener(event_names::UnhandledRejection, [this](Event &event) { Log(event); })),
            HandledListener(
              window.AddEventListener(event_names::RejectionHandled, [this](Event &event) { Log(event); }))
      {
      }

      void Log(Event &event) noexcept
      {
        auto &rejection = Downcast<PromiseRejectionEvent>(event);
        Types.emplace_back(rejection.Type().View());
        Codes.push_back(rejection.Reason() ? rejection.Reason()->Code() : ExceptionCode::UnknownError);
      }
    };

    /// @brief Runs the event loop: the microtasks, then the task that reports the unhandled rejections.
    void RunPromiseTasks() noexcept
    {
      html::EventLoop::Current().RunUntilIdle();
    }
  }

  TEST_CASE_METHOD(PromiseFixture, "Promise: settling it runs its reactions as microtasks",
                   "[DOM][Promise][webidl:a-new-promise][webidl:resolve][webidl:reject]"
                   "[webidl:dfn-perform-steps-once-promise-is-settled]")
  {
    PromiseLog log;

    SECTION("a fulfilment reaction gets the value, at the next checkpoint")
    {
      auto promise = Promise<int>::Create(*TestDocument);
      promise->Then(log.LogsValue(), log.LogsRejection());

      promise->Resolve(4);
      CHECK(promise->IsFulfilled());
      CHECK(log.Entries.empty());

      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"value 4"});
    }

    SECTION("a rejection reaction gets the exception, at the next checkpoint")
    {
      auto promise = Promise<int>::Create(*TestDocument);
      promise->Then(log.LogsValue(), log.LogsRejection());

      promise->Reject(Exception {ExceptionCode::AbortError});
      CHECK(promise->IsRejected());
      CHECK(log.Entries.empty());

      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"rejected"});
      CHECK(log.RejectionCode == ExceptionCode::AbortError);
    }

    SECTION("a reaction added after it settles also waits for the next checkpoint")
    {
      auto promise = Promise<int>::CreateResolved(*TestDocument, 4);

      promise->Then(log.LogsValue());
      CHECK(log.Entries.empty());

      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"value 4"});
    }

    SECTION("it settles once: later resolves and rejects are ignored")
    {
      auto promise = Promise<int>::Create(*TestDocument);
      promise->Then(log.LogsValue(), log.LogsRejection());

      promise->Resolve(1);
      promise->Resolve(2);
      promise->Reject(Exception {ExceptionCode::AbortError});

      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"value 1"});
    }

    SECTION("only the reaction for its outcome runs")
    {
      auto promise = Promise<void>::Create(*TestDocument);
      promise->UponFulfillment(log.Logs(u8"fulfilled"));
      promise->UponRejection([&](const Exception &) { log.Entries.emplace_back(u8"rejected"); });

      promise->Reject(Exception {ExceptionCode::AbortError});

      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"rejected"});
    }

    SECTION("a reaction may own what can only be moved")
    {
      auto promise = Promise<void>::Create(*TestDocument);
      promise->UponFulfillment([&, owned = CreateUnique<int>(7)]
                               { log.Entries.push_back(PromiseLog::ToUtf8(*owned)); });

      promise->Resolve();

      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"7"});
    }

    SECTION("a queued reaction keeps its promise alive")
    {
      {
        auto promise = Promise<int>::Create(*TestDocument);
        promise->Then(log.LogsValue());
        promise->Resolve(3);
      }

      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"value 3"});
    }
  }

  TEST_CASE_METHOD(PromiseFixture, "Promise: reactions chain",
                   "[DOM][Promise][webidl:dfn-perform-steps-once-promise-is-settled]"
                   "[webidl:upon-fulfillment][webidl:upon-rejection]")
  {
    PromiseLog log;

    SECTION("each reaction's result fulfils the next promise")
    {
      auto promise = Promise<int>::Create(*TestDocument);
      Ref<Promise<int>> doubled = promise->Then([](int value) { return value * 2; });
      Ref<Promise<void>> logged = doubled->Then(log.LogsValue());
      logged->UponFulfillment(log.Logs(u8"done"));

      promise->Resolve(3);

      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"value 6", u8"done"});
    }

    SECTION("a rejection skips fulfilment reactions to the first rejection reaction, which can recover")
    {
      auto promise = Promise<int>::Create(*TestDocument);
      Ref<Promise<int>> recovered =
        promise->Then([](int value) { return value * 2; })->Catch([](const Exception &) { return 0; });
      recovered->Then(log.LogsValue());

      promise->Reject(Exception {ExceptionCode::AbortError});

      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"value 0"});
    }

    SECTION("a reaction rejects the next promise by returning an exception")
    {
      auto promise = Promise<void>::Create(*TestDocument);
      Ref<Promise<int>> failed =
        promise->Then([]() -> ExceptionOr<int> { return Exception {ExceptionCode::AbortError}; });
      failed->Then(log.LogsValue(), log.LogsRejection());

      promise->Resolve();

      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"rejected"});
      CHECK(log.RejectionCode == ExceptionCode::AbortError);
    }

    SECTION("a reaction that returns a promise makes the next promise follow it")
    {
      auto promise = Promise<void>::Create(*TestDocument);
      auto inner = Promise<int>::Create(*TestDocument);
      Ref<Promise<int>> outer = promise->Then([inner] { return inner; });
      outer->Then(log.LogsValue());

      promise->Resolve();
      RunPromiseJobs();
      // The next promise waits for the one returned.
      CHECK(log.Entries.empty());

      inner->Resolve(5);
      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"value 5"});
    }

    SECTION("an empty function passes the outcome on, as no reaction does")
    {
      auto promise = Promise<void>::Create(*TestDocument);
      promise->Then(MoveOnlyFunc<void()>(), MoveOnlyFunc<void(const Exception &)>())
        ->Then(log.Logs(u8"fulfilled"), log.LogsRejection());

      promise->Reject(Exception {ExceptionCode::AbortError});

      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"rejected"});
      CHECK(log.RejectionCode == ExceptionCode::AbortError);
    }
  }

  TEST_CASE_METHOD(PromiseFixture, "Promise: Finally runs either way and passes the outcome on",
                   "[DOM][Promise]")
  {
    PromiseLog log;

    SECTION("when it's fulfilled, the value passes on")
    {
      auto promise = Promise<int>::Create(*TestDocument);
      promise->Finally(log.Logs(u8"finally"))->Then(log.LogsValue(), log.LogsRejection());

      promise->Resolve(4);
      CHECK(log.Entries.empty());

      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"finally", u8"value 4"});
    }

    SECTION("when it's rejected, the rejection passes on")
    {
      auto promise = Promise<int>::Create(*TestDocument);
      promise->Finally(log.Logs(u8"finally"))->Then(log.LogsValue(), log.LogsRejection());

      promise->Reject(Exception {ExceptionCode::AbortError});
      CHECK(log.Entries.empty());

      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"finally", u8"rejected"});
      CHECK(log.RejectionCode == ExceptionCode::AbortError);
    }

    SECTION("the outcome waits for a promise it returns")
    {
      auto promise = Promise<int>::Create(*TestDocument);
      auto cleanup = Promise<void>::Create(*TestDocument);
      promise->Finally([cleanup] { return cleanup; })->Then(log.LogsValue());

      promise->Resolve(4);
      RunPromiseJobs();
      CHECK(log.Entries.empty());

      cleanup->Resolve();
      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"value 4"});
    }

    SECTION("a rejection of the promise it returns rejects the next promise instead")
    {
      auto promise = Promise<int>::Create(*TestDocument);
      promise
        ->Finally(
          [this]
          {
            return Promise<void>::CreateRejected(*TestDocument, Exception {ExceptionCode::NotAllowedError});
          })
        ->Then(log.LogsValue(), log.LogsRejection());

      promise->Resolve(4);

      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"rejected"});
      CHECK(log.RejectionCode == ExceptionCode::NotAllowedError);
    }

    SECTION("returning an exception rejects the next promise instead")
    {
      auto promise = Promise<int>::Create(*TestDocument);
      promise
        ->Finally([]() -> ExceptionOr<void> { return Exception {ExceptionCode::NotAllowedError}; })
        ->Then(log.LogsValue(), log.LogsRejection());

      promise->Reject(Exception {ExceptionCode::AbortError});

      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"rejected"});
      CHECK(log.RejectionCode == ExceptionCode::NotAllowedError);
    }

    SECTION("an empty function just passes the outcome on")
    {
      auto promise = Promise<int>::Create(*TestDocument);
      promise->Finally(MoveOnlyFunc<void()>())->Then(log.LogsValue());

      promise->Resolve(4);

      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"value 4"});
    }

    SECTION("the outcome passes on three microtasks after its reaction runs, as in JavaScript")
    {
      // In JavaScript, Promise.resolve().finally(F).then(A) alongside
      // Promise.resolve().then(P1).then(P2).then(P3).then(P4) logs F, P1, P2, P3, A, P4.
      auto settled = Promise<void>::CreateResolved(*TestDocument);
      auto plain = Promise<void>::CreateResolved(*TestDocument);
      settled->Finally(log.Logs(u8"F"))->UponFulfillment(log.Logs(u8"A"));
      plain->UponFulfillment(log.Logs(u8"P1"))
        ->UponFulfillment(log.Logs(u8"P2"))
        ->UponFulfillment(log.Logs(u8"P3"))
        ->UponFulfillment(log.Logs(u8"P4"));

      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"F", u8"P1", u8"P2", u8"P3", u8"A", u8"P4"});
    }
  }

  TEST_CASE_METHOD(PromiseFixture, "Promise: resolving it with another promise",
                   "[DOM][Promise][webidl:resolve]")
  {
    PromiseLog log;

    SECTION("it settles as the other one does")
    {
      auto other = Promise<int>::Create(*TestDocument);
      auto promise = Promise<int>::Create(*TestDocument);
      promise->Then(log.LogsValue());

      promise->Resolve(other);
      RunPromiseJobs();
      CHECK_FALSE(promise->IsSettled());

      other->Resolve(2);
      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"value 2"});
    }

    SECTION("it takes two microtasks longer than a promise resolved with a value, as in JavaScript")
    {
      // In JavaScript, with `following` resolved with `Promise.resolve()` and `plain` with a value,
      // following.then(F) and plain.then(P1).then(P2).then(P3) log P1, P2, F, P3.
      auto following = Promise<void>::Create(*TestDocument);
      following->Resolve(Promise<void>::CreateResolved(*TestDocument));
      auto plain = Promise<void>::CreateResolved(*TestDocument);
      following->UponFulfillment(log.Logs(u8"F"));
      plain->UponFulfillment(log.Logs(u8"P1"))
        ->UponFulfillment(log.Logs(u8"P2"))
        ->UponFulfillment(log.Logs(u8"P3"));

      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"P1", u8"P2", u8"F", u8"P3"});
    }

    SECTION("once it follows another, it ignores being resolved or rejected")
    {
      auto other = Promise<int>::Create(*TestDocument);
      auto promise = Promise<int>::Create(*TestDocument);
      promise->Then(log.LogsValue(), log.LogsRejection());

      promise->Resolve(other);
      promise->Resolve(1);
      promise->Reject(Exception {ExceptionCode::AbortError});
      other->Resolve(2);

      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"value 2"});
    }

    SECTION("resolving it with itself rejects it with a TypeError")
    {
      auto promise = Promise<void>::Create(*TestDocument);
      promise->Then(log.Logs(u8"fulfilled"), log.LogsRejection());

      promise->Resolve(promise);

      RunPromiseJobs();
      CHECK(log.Entries == List<utf8_string> {u8"rejected"});
      CHECK(log.RejectionCode == ExceptionCode::TypeError);
    }
  }

  TEST_CASE_METHOD(PromiseFixture, "Promise: a rejection nothing handles is reported to its window",
                   "[DOM][Promise][webidl:mark-a-promise-as-handled][html:notify-about-rejected-promises]"
                   "[html:the-hostpromiserejectiontracker-implementation][html:promiserejectionevent]")
  {
    REQUIRE(TestDocument->Window());
    RejectionEventLog events(*TestDocument->Window());

    SECTION("by an unhandledrejection event, in a task after the next microtask checkpoint")
    {
      auto promise = Promise<void>::Create(*TestDocument);
      RefPtr<PromiseRejectionEvent> fired;
      auto listener = TestDocument->Window()->AddEventListener(
        event_names::UnhandledRejection,
        [&](Event &event) { fired = ShareRefPtr(&Downcast<PromiseRejectionEvent>(event)); });

      promise->Reject(Exception {ExceptionCode::AbortError});
      RunPromiseJobs();
      CHECK(events.Types.empty());

      RunPromiseTasks();
      CHECK(events.Types == List<utf8_string> {u8"unhandledrejection"});
      CHECK(events.Codes == List<ExceptionCode> {ExceptionCode::AbortError});
      REQUIRE(fired);
      CHECK(&fired->Promise() == promise.get());
      CHECK(fired->IsTrusted());
      CHECK(fired->Cancelable());
      CHECK_FALSE(fired->Bubbles());
    }

    SECTION("not if a reaction handles it")
    {
      auto promise = Promise<void>::Create(*TestDocument);
      promise->Catch([](const Exception &) {});

      promise->Reject(Exception {ExceptionCode::AbortError});

      RunPromiseTasks();
      CHECK(events.Types.empty());
    }

    SECTION("not if a reaction handles it before the checkpoint")
    {
      auto promise = Promise<void>::CreateRejected(*TestDocument, Exception {ExceptionCode::AbortError});
      promise->Catch([](const Exception &) {});

      RunPromiseTasks();
      CHECK(events.Types.empty());
    }

    SECTION("not if a reaction handles it before the task that reports it")
    {
      auto promise = Promise<void>::CreateRejected(*TestDocument, Exception {ExceptionCode::AbortError});
      RunPromiseJobs();

      promise->Catch([](const Exception &) {});

      RunPromiseTasks();
      CHECK(events.Types.empty());
    }

    SECTION("not if it's marked as handled")
    {
      auto promise = Promise<void>::Create(*TestDocument);
      promise->MarkAsHandled();

      promise->Reject(Exception {ExceptionCode::AbortError});

      RunPromiseTasks();
      CHECK(events.Types.empty());
    }

    SECTION("once, for the end of a chain it passes through, as in JavaScript")
    {
      auto promise = Promise<int>::Create(*TestDocument);
      promise->Then([](int value) { return value * 2; })->Then([](int) {});

      promise->Reject(Exception {ExceptionCode::AbortError});

      RunPromiseTasks();
      CHECK(events.Types == List<utf8_string> {u8"unhandledrejection"});
    }

    SECTION("when a reaction returns an exception that nothing handles")
    {
      auto promise = Promise<void>::Create(*TestDocument);
      promise->Then([]() -> ExceptionOr<void> { return Exception {ExceptionCode::NotAllowedError}; });

      promise->Resolve();

      RunPromiseTasks();
      CHECK(events.Codes == List<ExceptionCode> {ExceptionCode::NotAllowedError});
    }

    SECTION("handling it later fires a rejectionhandled event")
    {
      auto promise = Promise<void>::CreateRejected(*TestDocument, Exception {ExceptionCode::AbortError});
      RunPromiseTasks();
      REQUIRE(events.Types == List<utf8_string> {u8"unhandledrejection"});

      promise->Catch([](const Exception &) {});
      CHECK(events.Types.size() == 1);

      RunPromiseTasks();
      CHECK(events.Types == List<utf8_string> {u8"unhandledrejection", u8"rejectionhandled"});
      CHECK(events.Codes == List<ExceptionCode> {ExceptionCode::AbortError, ExceptionCode::AbortError});
    }

    SECTION("a listener that handles it gets no rejectionhandled event")
    {
      auto listener = TestDocument->Window()->AddEventListener(
        event_names::UnhandledRejection,
        [](Event &event) { Downcast<PromiseRejectionEvent>(event).Promise().MarkAsHandled(); });
      auto promise = Promise<void>::CreateRejected(*TestDocument, Exception {ExceptionCode::AbortError});
      RunPromiseTasks();

      promise->Catch([](const Exception &) {});

      RunPromiseTasks();
      CHECK(events.Types == List<utf8_string> {u8"unhandledrejection"});
    }
  }
}
