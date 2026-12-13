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
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Core/Utils/Apply.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/MayDependOnBaseUrlIn.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"
#include "Krystal.Web/Css/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/Css/Values/Traits/ToSpecified.hpp"
#include "Krystal.Web/Css/Values/Traits/TraverseSubresourcesIn.hpp"
#include <array>
#include <type_traits>
#include <utility>

namespace krys::web
{
  class CachedResource;

  template <typename T>
  class RectEdges;
}

namespace krys::web::css
{
  /// @brief Whether a type is handled part by part, with a fixed number of them. Types that
  /// set it need `get` and the standard tuple traits.
  /// @note The `KRYS_DEFINE_*_TUPLE_LIKE_CONFORMANCE` macros set it. New types specialise `traits::Shape`
  /// with a `TupleShape` instead, which needs neither.
  template <typename>
  constexpr bool TreatAsTupleLike = false;

  template <typename T>
  concept TupleLike = TreatAsTupleLike<T> || ShapeOf<T> == ShapeKind::Tuple;

  template <typename... Ts>
  constexpr inline bool TreatAsTupleLike<Tuple<Ts...>> = true;

  template <typename T, size_t N>
  constexpr inline bool TreatAsTupleLike<std::array<T, N>> = true;

  template <typename T>
  constexpr inline bool TreatAsTupleLike<RectEdges<T>> = true;

  template <typename TTuple, typename... TContext>
  void SerialiseOnTupleLike(StringBuilder &builder, const TTuple &value,
                            // Passed to each element's conversion, so never forwarded.
                            // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
                            CSSOMStringView separator, TContext &&...context) noexcept
  {
    CSSOMStringView swappedSeparator = u8"";
    auto caller = krys::CreateVisitor(
      [&]<OptionalLike T>(const T &element)
      {
        if (!element)
        {
          return;
        }

        builder.Append(std::exchange(swappedSeparator, separator));
        Serialise(builder, *element, context...);
      },
      [&](const auto &element)
      {
        builder.Append(std::exchange(swappedSeparator, separator));
        Serialise(builder, element, context...);
      });

    ApplyToParts([&](const auto &...x) { (..., caller(x)); }, value);
  }

  template <typename TTuple, typename... TContext>
  void SerialiseOnTupleLikeCoalescing(StringBuilder &builder, const TTuple &value, CSSOMStringView separator,
                                      TContext &&...context) noexcept
  {
    if constexpr (PartCount<TTuple> == 2)
    {
      if (GetPart<0>(value) != GetPart<1>(value))
      {
        SerialiseOnTupleLike(builder, Tuple {GetPart<0>(value), GetPart<1>(value)}, separator,
                             std::forward<TContext>(context)...);
        return;
      }

      Serialise(builder, GetPart<0>(value), std::forward<TContext>(context)...);
    }
    else if constexpr (PartCount<TTuple> == 4)
    {
      if (GetPart<3>(value) != GetPart<1>(value))
      {
        SerialiseOnTupleLike(
          builder, Tuple {GetPart<0>(value), GetPart<1>(value), GetPart<2>(value), GetPart<3>(value)},
          separator, std::forward<TContext>(context)...);
        return;
      }

      if (GetPart<2>(value) != GetPart<0>(value))
      {
        SerialiseOnTupleLike(builder, Tuple {GetPart<0>(value), GetPart<1>(value), GetPart<2>(value)},
                             separator, std::forward<TContext>(context)...);
        return;
      }

      if (GetPart<1>(value) != GetPart<0>(value))
      {
        SerialiseOnTupleLike(builder, Tuple {GetPart<0>(value), GetPart<1>(value)}, separator,
                             std::forward<TContext>(context)...);
        return;
      }
      Serialise(builder, GetPart<0>(value), std::forward<TContext>(context)...);
    }
  }

  namespace traits
  {
    /// @brief A value with one part is serialised as that part. The others' traits derive from
    /// `SerialiseSeparated`, or are their own.
    template <TupleLike T>
    struct Serialise<T>
    {
      template <typename... TContext>
      void operator()(StringBuilder &builder, const T &value, TContext &&...context) noexcept
      {
        static_assert(PartCount<T> == 1uz,
                      "A value with several parts needs a trait that says what's between them");
        css::Serialise(builder, GetPart<0>(value), std::forward<TContext>(context)...);
      }
    };

    template <TupleLike T>
    struct CollectDependencies<T>
    {
      void operator()(ComputedStyleDependencies &dependencies, const T &value) noexcept
      {
        ApplyToParts([&](const auto &...part) { (..., css::CollectDependencies(dependencies, part)); },
                     value);
      }
    };

    template <TupleLike T>
    struct MayDependOnBaseUrlIn<T>
    {
      KRYS_NODISCARD bool operator()(const T &value) const noexcept
      {
        return ApplyToParts([](const auto &...part) { return (css::MayDependOnBaseUrlIn(part) || ...); },
                            value);
      }
    };

    template <TupleLike T>
    struct TraverseSubresourcesIn<T>
    {
      KRYS_NODISCARD bool operator()(const Func<bool(const CachedResource &)> &handler,
                                     const T &value) const noexcept
      {
        return ApplyToParts([&](const auto &...part)
                            { return (css::TraverseSubresourcesIn(handler, part) || ...); }, value);
      }
    };
  }

  namespace detail
  {
    template <typename T, typename TValue>
    KRYS_NODISCARD consteval bool HaveAsManyParts() noexcept
    {
      if constexpr (TupleLike<TValue>)
      {
        return PartCount<TValue> == PartCount<T>;
      }
      else
      {
        return false;
      }
    }

    template <typename T, typename TValue>
    constexpr inline bool HasAsManyPartsAs = HaveAsManyParts<T, TValue>();

    /// @brief Whether @p predicate holds for every pair of parts of @p from and @p to.
    template <typename T, typename TPredicate>
    KRYS_NODISCARD constexpr bool AllOfTuplePairs(const T &from, const T &to,
                                                  const TPredicate &predicate) noexcept
    {
      return [&]<size_t... I>(std::index_sequence<I...>)
      {
        return (predicate(GetPart<I>(from), GetPart<I>(to)) && ...);
      }(std::make_index_sequence<PartCount<T>> {});
    }

    /// @brief Converts part by part, or for a wrapper, from the value it wraps.
    template <template <typename> typename TConversion, typename T>
    struct TupleConversion
    {
      template <typename TValue, typename... TContext>
      KRYS_NODISCARD T operator()(const TValue &value, TContext &...context) noexcept
      {
        if constexpr (HasAsManyPartsAs<T, TValue>)
        {
          return [&]<size_t... I>(std::index_sequence<I...>)
          {
            return T {Convert<TConversion, remove_cvref_t<PartType<I, T>>>(GetPart<I>(value), context...)...};
          }(std::make_index_sequence<PartCount<T>> {});
        }
        else
        {
          static_assert(PartCount<T> == 1uz, "Only wrappers convert from a value without their parts");
          return T {Convert<TConversion, remove_cvref_t<PartType<0, T>>>(value, context...)};
        }
      }
    };
  }

  namespace traits
  {
    template <TupleLike T>
    struct ToComputed<T> : detail::TupleConversion<ToComputed, T>
    {
    };

    template <TupleLike T>
    struct ToSpecified<T> : detail::TupleConversion<ToSpecified, T>
    {
    };

    template <TupleLike T>
    struct Blend<T>
    {
      template <typename... TContext>
      KRYS_NODISCARD static bool Equals(const T &from, const T &to, const TContext &...context) noexcept
      {
        return detail::AllOfTuplePairs(from, to, [&](const auto &a, const auto &b)
                                       { return EqualsForBlending(a, b, context...); });
      }

      template <typename... TContext>
      KRYS_NODISCARD static bool CanBlend(const T &from, const T &to, const TContext &...context) noexcept
      {
        return detail::AllOfTuplePairs(from, to, [&](const auto &a, const auto &b)
                                       { return css::CanBlend(a, b, context...); });
      }

      template <typename... TContext>
      KRYS_NODISCARD static bool
        RequiresInterpolationForAccumulativeIteration(const T &from, const T &to,
                                                      const TContext &...context) noexcept
      {
        return !detail::AllOfTuplePairs(
          from, to, [&](const auto &a, const auto &b)
          { return !css::RequiresInterpolationForAccumulativeIteration(a, b, context...); });
      }

      template <typename TContext>
      KRYS_NODISCARD T operator()(const T &from, const T &to, const TContext &context) noexcept
      {
        return [&]<size_t... I>(std::index_sequence<I...>)
        {
          return T {css::Blend(GetPart<I>(from), GetPart<I>(to), context)...};
        }(std::make_index_sequence<PartCount<T>> {});
      }
    };
  }
}

/// @brief Defines a simple `get()` implementation for a single value `name`.
#define KRYS_DEFINE_TYPE_WRAPPER_GET(T, name)                                                                \
  template <size_t>                                                                                          \
  KRYS_NODISCARD const auto &get(const T &wrapper) noexcept                                                  \
  {                                                                                                          \
    return wrapper.name;                                                                                     \
  }

/// @brief Defines tuple-like conformance for a type with `numberOfArguments` arguments.
#define KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                                             \
  namespace std                                                                                              \
  {                                                                                                          \
    template <>                                                                                              \
    class tuple_size<T> : public std::integral_constant<size_t, numberOfArguments>                           \
    {                                                                                                        \
    };                                                                                                       \
                                                                                                             \
    template <size_t I>                                                                                      \
    class tuple_element<I, T>                                                                                \
    {                                                                                                        \
    public:                                                                                                  \
      using type = decltype(get<I>(std::declval<T>()));                                                      \
    };                                                                                                       \
  }                                                                                                          \
                                                                                                             \
  template <>                                                                                                \
  constexpr inline bool ::krys::web::css::TreatAsTupleLike<T> = true;

/// @brief Defines tuple-like conformance for a wrapper type.
#define KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(T) KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(T, 1)
