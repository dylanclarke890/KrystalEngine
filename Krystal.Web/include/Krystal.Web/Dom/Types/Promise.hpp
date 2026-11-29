#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Web/Dom/Types/Exception.hpp"
#include "Krystal.Web/Dom/Types/ExceptionOr.hpp"
#include <utility>

namespace krys::web::html
{
  class EventLoop;
}

namespace krys::web
{
  class Document;

  template <typename T>
  class Promise;

  namespace detail
  {
    /// @brief Queues @p job as a microtask of the current event loop, as promise jobs are.
    void QueuePromiseJob(MoveOnlyFunc<void()> job) noexcept;

    KRYS_NODISCARD WeakPtr<Document> WeakDocument(Document &document) noexcept;

    /// @brief What a promise of @p T holds once fulfilled: nothing for `void`.
    template <typename T>
    struct PromiseValue
    {
      using Type = T;
    };

    template <>
    struct PromiseValue<void>
    {
      struct Type
      {
      };
    };

    /// @brief The type of the promise that a reaction returning @p TResult settles: a value fulfils it, a
    /// promise is followed, and an `ExceptionOr`'s exception rejects it.
    template <typename TResult>
    struct ReactionResult
    {
      using Type = TResult;
    };

    template <typename T>
    struct ReactionResult<Ref<Promise<T>>>
    {
      using Type = T;
    };

    template <typename T>
    struct ReactionResult<ExceptionOr<T>>
    {
      using Type = T;
    };

    template <typename T, typename TOnFulfilled>
    struct FulfilledResult
    {
      using Type = typename ReactionResult<invoke_result_t<TOnFulfilled &, const T &>>::Type;
    };

    template <typename TOnFulfilled>
    struct FulfilledResult<void, TOnFulfilled>
    {
      using Type = typename ReactionResult<invoke_result_t<TOnFulfilled &>>::Type;
    };

    template <typename TOnRejected>
    struct RejectedResult
    {
      using Type = typename ReactionResult<invoke_result_t<TOnRejected &, const Exception &>>::Type;
    };

    template <typename TResult>
    constexpr bool IsExceptionOr = false;

    template <typename T>
    constexpr bool IsExceptionOr<ExceptionOr<T>> = true;

    template <typename TResult>
    constexpr bool IsPromiseRef = false;

    template <typename T>
    constexpr bool IsPromiseRef<Ref<Promise<T>>> = true;

    /// @brief Null, for no reaction: the outcome passes on to the next promise.
    template <typename TCallback>
    concept NoReaction = SameType<TCallback, decltype(nullptr)>;

    /// @brief Whether a callback of this type may be empty at run time, which passes the outcome on as no
    /// reaction does.
    template <typename TCallback>
    constexpr bool IsNullableCallback = IsPointer<TCallback>;

    template <typename TSignature>
    constexpr bool IsNullableCallback<Func<TSignature>> = true;

    template <typename TSignature>
    constexpr bool IsNullableCallback<MoveOnlyFunc<TSignature>> = true;

    /// @brief The type of the promise `Then` returns: the reactions' result type (both must agree), or the
    /// promise's own if neither is given.
    template <typename T, typename TOnFulfilled, typename TOnRejected, bool = NoReaction<TOnFulfilled>,
              bool = NoReaction<TOnRejected>>
    struct ChainedType
    {
      using Type = typename FulfilledResult<T, TOnFulfilled>::Type;
      static_assert(SameType<Type, typename RejectedResult<TOnRejected>::Type>,
                    "Both reactions must give the same type.");
    };

    template <typename T, typename TOnFulfilled, typename TOnRejected>
    struct ChainedType<T, TOnFulfilled, TOnRejected, true, true>
    {
      using Type = T;
    };

    template <typename T, typename TOnFulfilled, typename TOnRejected>
    struct ChainedType<T, TOnFulfilled, TOnRejected, false, true>
    {
      using Type = typename FulfilledResult<T, TOnFulfilled>::Type;
    };

    template <typename T, typename TOnFulfilled, typename TOnRejected>
    struct ChainedType<T, TOnFulfilled, TOnRejected, true, false>
    {
      using Type = typename RejectedResult<TOnRejected>::Type;
    };
  }

  /// @brief What every promise has, whatever it's a promise of: the document standing in for its realm,
  /// whether it's been handled, and its exception once it's rejected. A `PromiseRejectionEvent` refers to
  /// one.
  /// @see https://tc39.es/ecma262/#sec-properties-of-promise-instances
  class PromiseBase : public RefCounted<PromiseBase>
  {
    friend class html::EventLoop;

    KRYS_NON_COPY_MOVABLE(PromiseBase);

  private:
    /// @brief The document of its realm, whose window is told of its rejection if nothing handles it.
    WeakPtr<Document> _document;
    /// @brief Whether anything has reacted to it, or it's been marked as handled.
    bool _isHandled {false};
    /// @brief Whether its window was told it's rejected and unhandled, and it hasn't been handled since: it's
    /// in the window's outstanding rejected promises weak set.
    /// @see https://html.spec.whatwg.org/multipage/webappapis.html#outstanding-rejected-promises-weak-set
    bool _isOutstandingRejection {false};

  protected:
    explicit PromiseBase(WeakPtr<Document> document) noexcept;

  public:
    virtual ~PromiseBase() noexcept;

    /// @brief The document of its realm, unless it's gone.
    KRYS_NODISCARD Document *RelevantDocument() const noexcept;

    /// @brief The document of its realm, as a new promise in the same realm takes it.
    KRYS_NODISCARD const WeakPtr<Document> &DocumentOfRealm() const noexcept
    {
      return _document;
    }

    /// @brief Its exception if it's rejected; null otherwise.
    KRYS_NODISCARD virtual const Exception *RejectionReason() const noexcept = 0;

    /// @brief Whether anything has reacted to it, or it's been marked as handled.
    KRYS_NODISCARD bool IsHandled() const noexcept
    {
      return _isHandled;
    }

    /// @brief Keeps its rejection from being reported though nothing reacts to it, for a promise that's
    /// allowed to go unobserved (an animation's `finished` promise once it's cancelled).
    /// @see https://webidl.spec.whatwg.org/#mark-a-promise-as-handled
    void MarkAsHandled() noexcept
    {
      _isHandled = true;
    }

  protected:
    /// @brief As it's rejected: tells the event loop if nothing has handled it, as RejectPromise tells
    /// HostPromiseRejectionTracker, so that its window is told if nothing has after the next microtask
    /// checkpoint.
    void DidReject() noexcept;

    /// @brief As a reaction is added, which handles it: as PerformPromiseThen does, tells its window that a
    /// rejection it was told of has been handled.
    void WillAddReaction() noexcept;
  };

  /// @brief A promise that C++ settles: pending until it's fulfilled with a value (none for `Promise<void>`)
  /// or rejected with an exception, once. Reactions run as microtasks once it settles, and each gives a
  /// promise of its result, so they chain as JavaScript's `then()` does.
  /// @note It belongs to the event loop's thread: steps the specifications run in parallel settle it from a
  /// task they queue back, never from the job.
  /// @see https://webidl.spec.whatwg.org/#idl-promise
  template <typename T>
  class Promise final : public PromiseBase
  {
    template <typename>
    friend class Promise;

    KRYS_NON_COPY_MOVABLE(Promise);

    using Value = typename detail::PromiseValue<T>::Type;

    struct Pending
    {
    };

    using Reaction = MoveOnlyFunc<void(const Promise &settled)>;

  private:
    Variant<Pending, Value, Exception> _state;
    /// @brief Whether it's been resolved or rejected, after which it ignores both. It may still be pending: a
    /// promise resolved with another follows that one.
    /// @see https://tc39.es/ecma262/#sec-createresolvingfunctions
    bool _alreadyResolved {false};
    List<Reaction> _reactions;

    explicit Promise(WeakPtr<Document> document) noexcept : PromiseBase(krys::move(document))
    {
    }

  public:
    /// @brief A new promise in the realm of @p document (its window's).
    /// @see https://webidl.spec.whatwg.org/#a-new-promise
    KRYS_NODISCARD static Ref<Promise> Create(Document &document) noexcept
    {
      return AdoptRef(*new Promise(detail::WeakDocument(document)));
    }

    /// @brief A new promise in the same realm as @p promise.
    /// @see https://webidl.spec.whatwg.org/#a-new-promise
    KRYS_NODISCARD static Ref<Promise> CreateInRealmOf(const PromiseBase &promise) noexcept
    {
      return AdoptRef(*new Promise(promise.DocumentOfRealm()));
    }

    /// @see https://webidl.spec.whatwg.org/#a-promise-resolved-with
    KRYS_NODISCARD static Ref<Promise> CreateResolved(Document &document) noexcept
    requires Void<T>
    {
      auto promise = Create(document);
      promise->Resolve();
      return promise;
    }

    /// @see https://webidl.spec.whatwg.org/#a-promise-resolved-with
    KRYS_NODISCARD static Ref<Promise> CreateResolved(Document &document, Value value) noexcept
    requires(!Void<T>)
    {
      auto promise = Create(document);
      promise->Resolve(krys::move(value));
      return promise;
    }

    /// @see https://webidl.spec.whatwg.org/#a-promise-rejected-with
    KRYS_NODISCARD static Ref<Promise> CreateRejected(Document &document, Exception exception) noexcept
    {
      auto promise = Create(document);
      promise->Reject(krys::move(exception));
      return promise;
    }

    /// @brief Whether it's been fulfilled or rejected.
    KRYS_NODISCARD bool IsSettled() const noexcept
    {
      return !HoldsAlternative<Pending>(_state);
    }

    KRYS_NODISCARD bool IsFulfilled() const noexcept
    {
      return HoldsAlternative<Value>(_state);
    }

    KRYS_NODISCARD bool IsRejected() const noexcept
    {
      return HoldsAlternative<Exception>(_state);
    }

    KRYS_NODISCARD const Exception *RejectionReason() const noexcept override
    {
      return IsRejected() ? &std::get<Exception>(_state) : nullptr;
    }

    /// @brief Fulfils it, unless it's been resolved or rejected.
    /// @see https://webidl.spec.whatwg.org/#resolve
    void Resolve() noexcept
    requires Void<T>
    {
      if (!std::exchange(_alreadyResolved, true))
      {
        Settle(Value {});
      }
    }

    /// @brief Fulfils it with @p value, unless it's been resolved or rejected.
    /// @see https://webidl.spec.whatwg.org/#resolve
    void Resolve(Value value) noexcept
    requires(!Void<T>)
    {
      if (!std::exchange(_alreadyResolved, true))
      {
        Settle(krys::move(value));
      }
    }

    /// @brief Makes it follow @p promise, unless it's been resolved or rejected: it settles as @p promise
    /// does, two microtasks later (one to react to @p promise, one for the reaction), as in JavaScript.
    /// Resolving a promise with itself rejects it with a `TypeError`.
    /// @see https://tc39.es/ecma262/#sec-promise-resolve-functions
    void Resolve(Ref<Promise> promise) noexcept
    {
      if (_alreadyResolved)
      {
        return;
      }

      if (promise.get() == this)
      {
        Reject(Exception {ExceptionCode::TypeError, u8"A promise can't be resolved with itself."});
        return;
      }

      _alreadyResolved = true;
      detail::QueuePromiseJob(
        [follower = Ref<Promise>(ShareRef(*this)), promise = krys::move(promise)]() mutable
        {
          promise->AddReaction([follower = krys::move(follower)](const Promise &settled)
                               { follower->Settle(settled._state); });
        });
    }

    /// @brief Rejects it with @p exception, unless it's been resolved or rejected.
    /// @see https://webidl.spec.whatwg.org/#reject
    void Reject(Exception exception) noexcept
    {
      if (!std::exchange(_alreadyResolved, true))
      {
        Settle(krys::move(exception));
      }
    }

    /// @brief Calls @p onFulfilled with the value or @p onRejected with the exception as a microtask once it
    /// settles (straight away, if it has). Either may be null, or an empty function, to pass the outcome on
    /// unchanged; given both, they must return the same type.
    /// @return A promise of the reaction's result: fulfilled with a value (with nothing, if it returns
    /// nothing), following a promise it returns, or rejected with the exception of an `ExceptionOr` it
    /// returns.
    /// @see https://webidl.spec.whatwg.org/#dfn-perform-steps-once-promise-is-settled
    template <typename TOnFulfilled, typename TOnRejected = decltype(nullptr)>
    auto Then(TOnFulfilled onFulfilled, TOnRejected onRejected = nullptr) noexcept
    {
      using ChainedValue = typename detail::ChainedType<T, TOnFulfilled, TOnRejected>::Type;
      static_assert(
        !detail::NoReaction<TOnFulfilled> || Void<ChainedValue> || SameType<ChainedValue, T>,
        "Without a fulfilment reaction, the value passes on: the rejection reaction gives its type.");
      using Chained = Promise<ChainedValue>;
      Ref<Chained> chained = Chained::CreateInRealmOf(*this);
      AddReaction(
        [chained, onFulfilled = krys::move(onFulfilled),
         onRejected = krys::move(onRejected)](const Promise &settled) mutable
        {
          if (settled.IsFulfilled())
          {
            if constexpr (detail::NoReaction<TOnFulfilled>)
            {
              chained->FulfilFrom(settled);
            }
            else
            {
              if constexpr (detail::IsNullableCallback<TOnFulfilled>)
              {
                if (!onFulfilled)
                {
                  chained->FulfilFrom(settled);
                  return;
                }
              }

              if constexpr (Void<T>)
              {
                chained->SettleWithResultOf(onFulfilled);
              }
              else
              {
                chained->SettleWithResultOf(onFulfilled, std::get<Value>(settled._state));
              }
            }

            return;
          }

          const auto &exception = std::get<Exception>(settled._state);
          if constexpr (detail::NoReaction<TOnRejected>)
          {
            chained->Reject(exception);
          }
          else
          {
            if constexpr (detail::IsNullableCallback<TOnRejected>)
            {
              if (!onRejected)
              {
                chained->Reject(exception);
                return;
              }
            }

            chained->SettleWithResultOf(onRejected, exception);
          }
        });

      return chained;
    }

    /// @brief Calls @p onRejected with the exception once it's rejected: `Then(nullptr, onRejected)`.
    template <typename TOnRejected>
    auto Catch(TOnRejected onRejected) noexcept
    {
      return Then(nullptr, krys::move(onRejected));
    }

    /// @see https://webidl.spec.whatwg.org/#upon-fulfillment
    template <typename TSteps>
    auto UponFulfillment(TSteps steps) noexcept
    {
      return Then(krys::move(steps));
    }

    /// @see https://webidl.spec.whatwg.org/#upon-rejection
    template <typename TSteps>
    auto UponRejection(TSteps steps) noexcept
    {
      return Then(nullptr, krys::move(steps));
    }

    /// @brief Calls @p onSettled, with nothing, once it settles either way, then passes its outcome on, as
    /// JavaScript's `finally()` does. If @p onSettled returns a promise, the outcome waits for it, and its
    /// rejection rejects the next promise instead, as does the exception of an `ExceptionOr` it returns; any
    /// other result is ignored. It may be null, or an empty function, to just pass the outcome on.
    /// @return A promise that settles as this one did, unless @p onSettled fails.
    /// @see https://tc39.es/ecma262/#sec-promise.prototype.finally
    template <typename TOnSettled>
    Ref<Promise> Finally(TOnSettled onSettled) noexcept
    {
      Ref<Promise> chained = CreateInRealmOf(*this);
      AddReaction(
        [chained, onSettled = krys::move(onSettled)](const Promise &settled) mutable
        {
          if constexpr (detail::NoReaction<TOnSettled>)
          {
            chained->SettleAs(settled);
          }
          else
          {
            if constexpr (detail::IsNullableCallback<TOnSettled>)
            {
              if (!onSettled)
              {
                chained->SettleAs(settled);
                return;
              }
            }

            using Result = invoke_result_t<TOnSettled &>;
            if constexpr (detail::IsPromiseRef<Result>)
            {
              chained->PassOnAfter(onSettled(), settled);
            }
            else if constexpr (detail::IsExceptionOr<Result>)
            {
              auto result = onSettled();
              if (result.HasException())
              {
                chained->Reject(result.GetException());
                return;
              }
              chained->PassOnAfter(chained->ResolvedInRealm(), settled);
            }
            else
            {
              // JavaScript waits for a promise resolved with whatever it returns, so a value takes the same
              // microtasks as a promise that's already fulfilled.
              (void)onSettled();
              chained->PassOnAfter(chained->ResolvedInRealm(), settled);
            }
          }
        });
      return chained;
    }

  private:
    void AddReaction(Reaction reaction) noexcept
    {
      WillAddReaction();
      _reactions.push_back(krys::move(reaction));
      if (IsSettled())
      {
        QueueReactions();
      }
    }

    /// @brief Settles it with @p state, a value, an exception or another promise's settled state, and queues
    /// its reactions.
    template <typename TState>
    void Settle(TState &&state) noexcept
    {
      if (IsSettled())
      {
        return;
      }

      _state = std::forward<TState>(state);
      krys_debug_assert(IsSettled());
      if (IsRejected())
      {
        DidReject();
      }
      QueueReactions();
    }

    void QueueReactions() noexcept
    {
      for (auto &reaction : std::exchange(_reactions, {}))
      {
        detail::QueuePromiseJob([settled = Ref<Promise>(ShareRef(*this)),
                                 reaction = krys::move(reaction)]() mutable { reaction(*settled); });
      }
    }

    /// @brief Fulfils it as @p settled was, when a reaction passes the outcome on: with the same value, or
    /// with nothing for a `Promise<void>`.
    template <typename TFrom>
    void FulfilFrom(const Promise<TFrom> &settled) noexcept
    {
      if constexpr (Void<T>)
      {
        Resolve();
      }
      else if constexpr (SameType<T, TFrom>)
      {
        Resolve(std::get<Value>(settled._state));
      }
      else
      {
        // Only an empty function gets here: one whose result type isn't the value's can't pass it on.
        krys_debug_assert(false);
        Reject(Exception {ExceptionCode::TypeError});
      }
    }

    /// @brief Settles it as @p settled did, unless it's been resolved or rejected.
    void SettleAs(const Promise &settled) noexcept
    {
      if (!std::exchange(_alreadyResolved, true))
      {
        Settle(settled._state);
      }
    }

    /// @brief Settles it as @p settled did once @p waited is fulfilled, or rejects it as @p waited is: as
    /// `finally()` does, it follows `waited.then(() => value)` (or `() => { throw exception; }`).
    template <typename U>
    void PassOnAfter(Ref<Promise<U>> waited, const Promise &settled) noexcept
    {
      if (settled.IsRejected())
      {
        Resolve(waited->Then([exception = std::get<Exception>(settled._state)](
                               const auto &...) -> ExceptionOr<T> { return Exception {exception}; }));
      }
      else if constexpr (Void<T>)
      {
        Resolve(waited->Then([](const auto &...) {}));
      }
      else
      {
        Resolve(waited->Then([value = std::get<Value>(settled._state)](const auto &...) { return value; }));
      }
    }

    /// @brief A promise in its realm that's fulfilled with nothing.
    KRYS_NODISCARD Ref<Promise<void>> ResolvedInRealm() const noexcept
    {
      auto promise = Promise<void>::CreateInRealmOf(*this);
      promise->Resolve();
      return promise;
    }

    /// @brief Settles it with what @p reaction returns given @p arguments.
    template <typename TReaction, typename... TArguments>
    void SettleWithResultOf(TReaction &reaction, const TArguments &...arguments) noexcept
    {
      using Result = invoke_result_t<TReaction &, const TArguments &...>;
      if constexpr (Void<Result>)
      {
        reaction(arguments...);
        Resolve();
      }
      else if constexpr (SameType<Result, ExceptionOr<T>>)
      {
        auto result = reaction(arguments...);
        if (result.HasException())
        {
          Reject(result.GetException());
        }
        else if constexpr (Void<T>)
        {
          Resolve();
        }
        else
        {
          Resolve(result.ReleaseValue());
        }
      }
      else
      {
        Resolve(reaction(arguments...));
      }
    }
  };
}
