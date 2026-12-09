/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"

/// @file
/// @brief How computed values are combined by animations and transitions.

namespace krys::web::css
{
  namespace traits
  {
    /// @brief How two values of a computed type are combined. Types with
    /// parts combine part by part. Other types specialise it:
    ///
    /// template <>
    /// struct Blend<computed::X>
    /// {
    ///   static bool Equals(const computed::X &, const computed::X &) noexcept;   // Or operator==.
    ///   static bool CanBlend(const computed::X &, const computed::X &) noexcept; // Or true.
    ///   static bool RequiresInterpolationForAccumulativeIteration(const computed::X &,
    ///                                                             const computed::X &) noexcept; // Or
    ///                                                             false.
    ///   computed::X operator()(const computed::X &, const computed::X &, const BlendingContext &) noexcept;
    /// };
    ///
    /// A type whose discrete animation isn't a swap halfway, such as `display`, also has
    /// `constexpr static bool HasOwnDiscreteSteps = true;`, and is blended even when it can't be.
    ///
    /// The first three take the context too if they need it. Types that need the styles the values are from,
    /// or the animation, take a `const css::lerp::Context &`.
    template <typename T>
    struct Blend;
  }

  struct EqualsForBlendingInvoker
  {
    /// @brief Whether there's nothing to animate between @p from and @p to.
    template <typename T, typename... TContext>
    KRYS_NODISCARD bool operator()(const T &from, const T &to, const TContext &...context) const noexcept
    {
      static_assert(sizeof(traits::Blend<T>), "The header with its blending is missing");
      if constexpr (requires { traits::Blend<T> {}.Equals(from, to, context...); })
      {
        return traits::Blend<T> {}.Equals(from, to, context...);
      }
      else if constexpr (requires { traits::Blend<T> {}.Equals(from, to); })
      {
        return traits::Blend<T> {}.Equals(from, to);
      }
      else
      {
        static_assert(!requires { &traits::Blend<T>::Equals; }, "Equals needs a context");
        return from == to;
      }
    }
  };

  constexpr EqualsForBlendingInvoker EqualsForBlending {};

  struct CanBlendInvoker
  {
    /// @brief Whether there are values between @p from and @p to, or else they're swapped halfway.
    template <typename T, typename... TContext>
    KRYS_NODISCARD bool operator()(const T &from, const T &to, const TContext &...context) const noexcept
    {
      static_assert(sizeof(traits::Blend<T>), "The header with its blending is missing");
      if constexpr (requires { traits::Blend<T> {}.CanBlend(from, to, context...); })
      {
        return traits::Blend<T> {}.CanBlend(from, to, context...);
      }
      else if constexpr (requires { traits::Blend<T> {}.CanBlend(from, to); })
      {
        return traits::Blend<T> {}.CanBlend(from, to);
      }
      else
      {
        static_assert(!requires { &traits::Blend<T>::CanBlend; }, "CanBlend needs a context");
        return true;
      }
    }
  };

  constexpr CanBlendInvoker CanBlend {};

  struct RequiresInterpolationForAccumulativeIterationInvoker
  {
    /// @brief Whether iterations that accumulate have to interpolate between @p from and @p to first.
    template <typename T, typename... TContext>
    KRYS_NODISCARD bool operator()(const T &from, const T &to, const TContext &...context) const noexcept
    {
      static_assert(sizeof(traits::Blend<T>), "The header with its blending is missing");
      if constexpr (requires {
                      traits::Blend<T> {}.RequiresInterpolationForAccumulativeIteration(from, to, context...);
                    })
      {
        return traits::Blend<T> {}.RequiresInterpolationForAccumulativeIteration(from, to, context...);
      }
      else if constexpr (requires {
                           traits::Blend<T> {}.RequiresInterpolationForAccumulativeIteration(from, to);
                         })
      {
        return traits::Blend<T> {}.RequiresInterpolationForAccumulativeIteration(from, to);
      }
      else
      {
        static_assert(
          !requires { &traits::Blend<T>::RequiresInterpolationForAccumulativeIteration; },
          "RequiresInterpolationForAccumulativeIteration needs a context");
        return false;
      }
    }
  };

  constexpr RequiresInterpolationForAccumulativeIterationInvoker
    RequiresInterpolationForAccumulativeIteration {};

  struct BlendInvoker
  {
    /// @brief The value between @p from and @p to that @p context asks for.
    template <typename T, typename TContext>
    KRYS_NODISCARD T operator()(const T &from, const T &to, const TContext &context) const noexcept
    {
      static_assert(sizeof(traits::Blend<T>), "The header with its blending is missing");
      if constexpr (!requires { requires traits::Blend<T>::HasOwnDiscreteSteps; })
      {
        // Nothing is between them, so it's whichever is nearer.
        if (context.IsDiscrete)
        {
          return context.Progress < 0.5 ? from : to;
        }
      }
      return traits::Blend<T> {}(from, to, context);
    }
  };

  constexpr BlendInvoker Blend {};
}
