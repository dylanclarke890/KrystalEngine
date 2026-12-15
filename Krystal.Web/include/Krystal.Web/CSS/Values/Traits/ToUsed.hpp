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
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include <tuple>
#include <utility>

namespace krys::web::css
{
  namespace traits
  {
    /// @brief Converts a computed value to @p TTo, the value layout uses, given what it depends on (a
    /// percentage's basis, the zoom, the box). Types specialise it:
    ///
    /// template <>
    /// struct ToUsed<computed::X, Y>
    /// {
    ///   Y operator()(const computed::X &, ...) noexcept;
    /// };
    ///
    /// A type with keywords that are used as something other than 0 (`auto` as the percentages' basis) also
    /// has a `KeywordsAsZero` with the same parameters, for where they're 0 instead (minimum sizes). Without
    /// one, `ToUsedKeywordsAsZero` is the same as `ToUsed`.
    ///
    /// It's chosen by both types, as many computed types are used as the same one (`LayoutUnit`, `float`).
    template <typename TFrom, typename TTo>
    struct ToUsed;
  }

  namespace detail
  {
    template <typename TFrom, typename TTo, typename T1>
    concept HasToUsedWithOneArgument =
      requires { traits::ToUsed<TFrom, TTo> {}(std::declval<const TFrom &>(), std::declval<T1>()); };

    template <typename TFrom, typename TTo, typename T1, typename T2>
    concept HasToUsedWithTwoArguments = requires {
      traits::ToUsed<TFrom, TTo> {}(std::declval<const TFrom &>(), std::declval<T1>(), std::declval<T2>());
    };

    template <typename TFrom, typename TTo, typename T1, typename T2, typename T3>
    concept HasToUsedWithThreeArguments = requires {
      traits::ToUsed<TFrom, TTo> {}(std::declval<const TFrom &>(), std::declval<T1>(), std::declval<T2>(),
                                    std::declval<T3>());
    };

    /// @brief Calls `traits::ToUsed`, dropping the arguments it doesn't take from the end.
    template <typename TTo>
    struct ToUsedInvoker
    {
      template <typename TFrom>
      KRYS_NODISCARD TTo operator()(const TFrom &value) const noexcept
      {
        return traits::ToUsed<TFrom, TTo> {}(value);
      }

      template <typename TFrom, typename T1>
      KRYS_NODISCARD TTo operator()(const TFrom &value, T1 &&t1) const noexcept
      {
        if constexpr (HasToUsedWithOneArgument<TFrom, TTo, T1>)
        {
          return traits::ToUsed<TFrom, TTo> {}(value, std::forward<T1>(t1));
        }
        else
        {
          return operator()(value);
        }
      }

      template <typename TFrom, typename T1, typename T2>
      KRYS_NODISCARD TTo operator()(const TFrom &value, T1 &&t1, T2 &&t2) const noexcept
      {
        if constexpr (HasToUsedWithTwoArguments<TFrom, TTo, T1, T2>)
        {
          return traits::ToUsed<TFrom, TTo> {}(value, std::forward<T1>(t1), std::forward<T2>(t2));
        }
        else
        {
          return operator()(value, std::forward<T1>(t1));
        }
      }

      template <typename TFrom, typename T1, typename T2, typename T3>
      KRYS_NODISCARD TTo operator()(const TFrom &value, T1 &&t1, T2 &&t2, T3 &&t3) const noexcept
      {
        if constexpr (HasToUsedWithThreeArguments<TFrom, TTo, T1, T2, T3>)
        {
          return traits::ToUsed<TFrom, TTo> {}(value, std::forward<T1>(t1), std::forward<T2>(t2),
                                               std::forward<T3>(t3));
        }
        else
        {
          return operator()(value, std::forward<T1>(t1), std::forward<T2>(t2));
        }
      }
    };
  }

  /// @brief The @p TTo that the computed value is used as: `css::ToUsed<LayoutUnit>(length, basis, zoom)`.
  template <typename TTo>
  constexpr detail::ToUsedInvoker<TTo> ToUsed {};

  namespace detail
  {
    /// @brief Calls `traits::ToUsed`'s `KeywordsAsZero`, or the trait itself if it has none.
    template <typename TTo>
    struct ToUsedKeywordsAsZeroInvoker
    {
      template <typename TFrom, typename... TContext>
      KRYS_NODISCARD TTo operator()(const TFrom &value, TContext &&...context) const noexcept
      {
        if constexpr (requires {
                        traits::ToUsed<TFrom, TTo> {}.KeywordsAsZero(value,
                                                                     std::forward<TContext>(context)...);
                      })
        {
          return traits::ToUsed<TFrom, TTo> {}.KeywordsAsZero(value, std::forward<TContext>(context)...);
        }
        else
        {
          return css::ToUsed<TTo>(value, std::forward<TContext>(context)...);
        }
      }
    };
  }

  /// @brief The same as `ToUsed`, but with keywords as 0.
  template <typename TTo>
  constexpr detail::ToUsedKeywordsAsZeroInvoker<TTo> ToUsedKeywordsAsZero {};

  namespace traits
  {
    /// @brief A variant-like value is used as the alternative it holds.
    template <VariantLike TFrom, typename TTo>
    struct ToUsed<TFrom, TTo>
    {
      template <typename... TRest>
      KRYS_NODISCARD TTo operator()(const TFrom &value, TRest &&...rest) noexcept
      {
        return krys::SwitchOn(value, [&](const auto &alternative)
                              { return css::ToUsed<TTo>(alternative, std::forward<TRest>(rest)...); });
      }

      template <typename... TRest>
      KRYS_NODISCARD TTo KeywordsAsZero(const TFrom &value, TRest &&...rest) noexcept
      {
        return krys::SwitchOn(
          value, [&](const auto &alternative)
          { return css::ToUsedKeywordsAsZero<TTo>(alternative, std::forward<TRest>(rest)...); });
      }
    };

    /// @brief A value that wraps one is used as it.
    template <TupleLike TFrom, typename TTo>
    requires(PartCount<TFrom> == 1)
    struct ToUsed<TFrom, TTo>
    {
      template <typename... TRest>
      KRYS_NODISCARD TTo operator()(const TFrom &value, TRest &&...rest) noexcept
      {
        return css::ToUsed<TTo>(GetPart<0>(value), std::forward<TRest>(rest)...);
      }

      template <typename... TRest>
      KRYS_NODISCARD TTo KeywordsAsZero(const TFrom &value, TRest &&...rest) noexcept
      {
        return css::ToUsedKeywordsAsZero<TTo>(GetPart<0>(value), std::forward<TRest>(rest)...);
      }
    };
  }
}
