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
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/MayDependOnBaseUrlIn.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/Css/Values/Traits/ToSpecified.hpp"
#include "Krystal.Web/Css/Values/Traits/TraverseSubresourcesIn.hpp"
#include <utility>

namespace krys::web
{
  class CachedResource;
}

namespace krys::web::css
{
  /// @brief Whether a type is handled as a value that may be missing. Types that
  /// set it need a conversion to bool and `operator*`.
  template <typename>
  constexpr bool TreatAsOptionalLike = false;

  template <typename T>
  concept OptionalLike = TreatAsOptionalLike<T>;

  template <typename T>
  constexpr inline bool TreatAsOptionalLike<Maybe<T>> = true;

  template <typename T, typename TTraits>
  constexpr inline bool TreatAsOptionalLike<Markable<T, TTraits>> = true;

  /// @brief The value an optional-like @p T holds when it isn't missing.
  template <OptionalLike T>
  using OptionalValueType = remove_cvref_t<decltype(*std::declval<const T &>())>;

  namespace traits
  {
    /// @brief Nothing, if it's missing.
    template <OptionalLike T>
    struct Serialise<T>
    {
      template <typename... TContext>
      void operator()(StringBuilder &builder, const T &value, TContext &&...context) noexcept
      {
        if (value)
        {
          css::Serialise(builder, *value, std::forward<TContext>(context)...);
        }
      }
    };

    template <OptionalLike T>
    struct CollectDependencies<T>
    {
      void operator()(ComputedStyleDependencies &dependencies, const T &value) noexcept
      {
        if (value)
        {
          css::CollectDependencies(dependencies, *value);
        }
      }
    };

    template <OptionalLike T>
    struct MayDependOnBaseUrlIn<T>
    {
      KRYS_NODISCARD bool operator()(const T &value) const noexcept
      {
        return value && css::MayDependOnBaseUrlIn(*value);
      }
    };

    template <OptionalLike T>
    struct TraverseSubresourcesIn<T>
    {
      KRYS_NODISCARD bool operator()(const Func<bool(const CachedResource &)> &handler,
                                     const T &value) const noexcept
      {
        return value && css::TraverseSubresourcesIn(handler, *value);
      }
    };
  }

  namespace detail
  {
    /// @brief Converts what @p value holds, if it isn't missing.
    template <template <typename> typename TConversion, typename T>
    struct OptionalConversion
    {
      template <typename TValue, typename... TContext>
      KRYS_NODISCARD T operator()(const TValue &value, TContext &...context) noexcept
      {
        using Value = remove_cvref_t<decltype(*std::declval<const T &>())>;
        if (value)
        {
          return Convert<TConversion, Value>(*value, context...);
        }
        return null;
      }
    };
  }

  namespace traits
  {
    template <OptionalLike T>
    struct ToComputed<T> : detail::OptionalConversion<ToComputed, T>
    {
    };

    template <OptionalLike T>
    struct ToSpecified<T> : detail::OptionalConversion<ToSpecified, T>
    {
    };

    /// @brief A value only blends with another if they're both there, or both missing.
    template <OptionalLike T>
    struct Blend<T>
    {
      template <typename... TContext>
      KRYS_NODISCARD static bool Equals(const T &from, const T &to, const TContext &...context) noexcept
      {
        return from && to ? EqualsForBlending(*from, *to, context...) : !from && !to;
      }

      template <typename... TContext>
      KRYS_NODISCARD static bool CanBlend(const T &from, const T &to, const TContext &...context) noexcept
      {
        return from && to ? css::CanBlend(*from, *to, context...) : !from && !to;
      }

      template <typename... TContext>
      KRYS_NODISCARD static bool
        RequiresInterpolationForAccumulativeIteration(const T &from, const T &to,
                                                      const TContext &...context) noexcept
      {
        return from && to && css::RequiresInterpolationForAccumulativeIteration(*from, *to, context...);
      }

      template <typename TContext>
      KRYS_NODISCARD T operator()(const T &from, const T &to, const TContext &context) noexcept
      {
        if (from && to)
        {
          return css::Blend(*from, *to, context);
        }
        return null;
      }
    };
  }
}
