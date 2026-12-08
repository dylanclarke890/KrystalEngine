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
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include <algorithm>
#include <ranges>
#include <tuple>
#include <utility>

/// @file
/// @brief How computed values are combined by animations and transitions.

namespace krys::web
{
  struct BlendingContext;
}

namespace krys::web::css::lerp
{
  struct Context;
}

namespace krys::web::css
{
  namespace traits
  {
    template <typename T>
    struct Blend;
  }

  namespace detail
  {
    template <typename T>
    concept BlendableList = RangeLike<T> && requires(const T &list, typename T::Container container) {
      list[0uz];
      container.push_back(list[0uz]);
      T {krys::move(container)};
    };

    /// @brief Whether @p predicate holds for every pair of members of @p from and @p to.
    template <typename T, typename TPredicate>
    KRYS_NODISCARD constexpr bool AllOfTuplePairs(const T &from, const T &to,
                                                  const TPredicate &predicate) noexcept
    {
      return [&]<size_t... I>(std::index_sequence<I...>)
      {
        using std::get;
        return (predicate(get<I>(from), get<I>(to)) && ...);
      }(std::make_index_sequence<std::tuple_size_v<T>> {});
    }

    /// @brief Whether @p predicate holds for every pair of elements of @p from and @p to, which are as long.
    template <typename T, typename TPredicate>
    KRYS_NODISCARD constexpr bool AllOfListPairs(const T &from, const T &to,
                                                 const TPredicate &predicate) noexcept
    {
      return std::ranges::all_of(std::views::iota(0uz, from.size()),
                                 [&](size_t i) { return predicate(from[i], to[i]); });
    }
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
      // Nothing is between them, so it's whichever is nearer.
      if (context.IsDiscrete)
      {
        return context.Progress < 0.5 ? from : to;
      }
      return traits::Blend<T> {}(from, to, context);
    }
  };

  constexpr BlendInvoker Blend {};

  /// @brief How two values of a computed type are combined. By default, member by member; other types
  /// specialise it:
  ///
  /// template <>
  /// struct traits::Blend<computed::X>
  /// {
  ///   static bool Equals(const computed::X &, const computed::X &) noexcept;   // Or operator==.
  ///   static bool CanBlend(const computed::X &, const computed::X &) noexcept; // Or true.
  ///   static bool RequiresInterpolationForAccumulativeIteration(const computed::X &,
  ///                                                             const computed::X &) noexcept; // Or false.
  ///   computed::X operator()(const computed::X &, const computed::X &, const BlendingContext &) noexcept;
  /// };
  ///
  /// The first three take the context too if they need it. Types that need the styles the values are from, or
  /// the animation, take a `const css::lerp::Context &`.
  template <typename T>
  struct traits::Blend
  {
    template <typename... TContext>
    KRYS_NODISCARD static bool Equals(const T &from, const T &to, const TContext &...context) noexcept
    {
      auto equals = [&](const auto &a, const auto &b)
      {
        return EqualsForBlending(a, b, context...);
      };

      if constexpr (OptionalLike<T>)
      {
        return from && to ? equals(*from, *to) : !from && !to;
      }
      else if constexpr (detail::IsVariant<T>)
      {
        return std::visit(krys::CreateVisitor([&]<typename U>(const U &a, const U &b) -> bool
                                              { return equals(a, b); },
                                              [](const auto &, const auto &) -> bool { return false; }),
                          from, to);
      }
      else if constexpr (detail::BlendableList<T>)
      {
        return from.size() == to.size() && css::detail::AllOfListPairs(from, to, equals);
      }
      else if constexpr (TupleLike<T>)
      {
        return css::detail::AllOfTuplePairs(from, to, equals);
      }
      else
      {
        return from == to;
      }
    }

    template <typename... TContext>
    KRYS_NODISCARD static bool CanBlend(const T &from, const T &to, const TContext &...context) noexcept
    {
      auto canBlend = [&](const auto &a, const auto &b)
      {
        return css::CanBlend(a, b, context...);
      };

      if constexpr (OptionalLike<T>)
      {
        return from && to ? canBlend(*from, *to) : !from && !to;
      }
      else if constexpr (detail::IsVariant<T>)
      {
        return std::visit(krys::CreateVisitor([&]<typename U>(const U &a, const U &b) -> bool
                                              { return canBlend(a, b); },
                                              [](const auto &, const auto &) -> bool { return false; }),
                          from, to);
      }
      else if constexpr (detail::BlendableList<T>)
      {
        return from.size() == to.size() && css::detail::AllOfListPairs(from, to, canBlend);
      }
      else if constexpr (TupleLike<T>)
      {
        return css::detail::AllOfTuplePairs(from, to, canBlend);
      }
      else
      {
        return true;
      }
    }

    template <typename... TContext>
    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const T &from, const T &to,
                                                    const TContext &...context) noexcept
    {
      auto requiresNone = [&](const auto &a, const auto &b)
      {
        return !css::RequiresInterpolationForAccumulativeIteration(a, b, context...);
      };

      if constexpr (OptionalLike<T>)
      {
        return from && to && !requiresNone(*from, *to);
      }
      else if constexpr (detail::IsVariant<T>)
      {
        return std::visit(krys::CreateVisitor([&]<typename U>(const U &a, const U &b) -> bool
                                              { return !requiresNone(a, b); },
                                              [](const auto &, const auto &) -> bool { return false; }),
                          from, to);
      }
      else if constexpr (detail::BlendableList<T>)
      {
        return from.size() == to.size() && !css::detail::AllOfListPairs(from, to, requiresNone);
      }
      else if constexpr (TupleLike<T>)
      {
        return !css::detail::AllOfTuplePairs(from, to, requiresNone);
      }
      else
      {
        return false;
      }
    }

    template <typename TContext>
    KRYS_NODISCARD T operator()(const T &from, const T &to, const TContext &context) noexcept
    {
      if constexpr (OptionalLike<T>)
      {
        if (from && to)
        {
          return css::Blend(*from, *to, context);
        }
        return null;
      }
      else if constexpr (detail::IsVariant<T>)
      {
        return std::visit(krys::CreateVisitor([&]<typename U>(const U &a, const U &b) -> T
                                              { return css::Blend(a, b, context); },
                                              [](const auto &, const auto &) -> T { krys_unreachable(); }),
                          from, to);
      }
      else if constexpr (detail::BlendableList<T>)
      {
        typename T::Container result;
        result.reserve(from.size());
        for (size_t i = 0uz; i < from.size(); ++i)
        {
          result.push_back(css::Blend(from[i], to[i], context));
        }
        return T {krys::move(result)};
      }
      else
      {
        static_assert(TupleLike<T>, "This type needs its own blending");
        return [&]<size_t... I>(std::index_sequence<I...>)
        {
          using std::get;
          return T {css::Blend(get<I>(from), get<I>(to), context)...};
        }(std::make_index_sequence<std::tuple_size_v<T>> {});
      }
    }
  };

  template <ValueId C>
  struct traits::Blend<KeywordValueConstant<C>>
  {
    KRYS_NODISCARD KeywordValueConstant<C> operator()(KeywordValueConstant<C>, KeywordValueConstant<C>,
                                                      const BlendingContext &) noexcept
    {
      return {};
    }
  };
}
