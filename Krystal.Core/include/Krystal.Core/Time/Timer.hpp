/*
 * Copyright (C) 2006-2025 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Time/MonotonicTime.hpp"
#include "Krystal.Core/Types/Func.hpp"

namespace krys
{
  class ThreadTimers;

  /// @brief A timer that fires once, or repeatedly, after an interval of the host's time: the thread's loop
  /// fires the timers that are due when it runs with the current time (see `ThreadTimers`).
  /// @note A timer stops when it's destroyed, so its owner may hold it as a member. It belongs to the thread
  /// that starts it, which alone may start, stop or destroy it while it's active.
  // (No timer alignment or nesting levels: they're for script timers, and scripting isn't planned.)
  class TimerBase
  {
    friend class ThreadTimers;
    KRYS_NON_COPY_MOVABLE(TimerBase);

    constexpr static size_t NotInHeap = static_cast<size_t>(-1);

  private:
    MonotonicTime::duration _nextFireTime {};
    MonotonicTime::duration _repeatInterval {};
    uint64 _heapInsertionOrder {0};
    size_t _heapIndex {NotInHeap};
    ThreadTimers *_timers {nullptr};

  public:
    TimerBase() noexcept = default;

    virtual ~TimerBase() noexcept;

    /// @brief Fires after @p nextFireInterval, then every @p repeatInterval if it isn't zero.
    void Start(MonotonicTime::duration nextFireInterval, MonotonicTime::duration repeatInterval) noexcept;

    void StartRepeating(MonotonicTime::duration repeatInterval) noexcept
    {
      Start(repeatInterval, repeatInterval);
    }

    void StartOneShot(MonotonicTime::duration delay) noexcept
    {
      Start(delay, {});
    }

    void Stop() noexcept;

    KRYS_NODISCARD bool IsActive() const noexcept
    {
      return _heapIndex != NotInHeap;
    }

    /// @brief When the timer fires next, in the host's time, if it's active.
    KRYS_NODISCARD MonotonicTime::duration NextFireTime() const noexcept
    {
      return _nextFireTime;
    }

    /// @brief How long until the timer fires, from the host's current time; zero if it's due.
    KRYS_NODISCARD MonotonicTime::duration NextFireInterval() const noexcept;

    KRYS_NODISCARD MonotonicTime::duration RepeatInterval() const noexcept
    {
      return _repeatInterval;
    }

  private:
    virtual void Fired() noexcept = 0;
  };

  /// @brief A timer that calls a function when it fires.
  class Timer final : public TimerBase
  {
  private:
    MoveOnlyFunc<void()> _function;

  public:
    explicit Timer(MoveOnlyFunc<void()> &&function) noexcept : _function(krys::move(function))
    {
    }

    template <typename TFiredClass>
    Timer(TFiredClass &object, void (TFiredClass::*function)() noexcept) noexcept
        : _function([&object, function] { (object.*function)(); })
    {
    }

  private:
    void Fired() noexcept override
    {
      _function();
    }
  };
}
