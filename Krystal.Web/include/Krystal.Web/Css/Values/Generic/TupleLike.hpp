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
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Core/Utils/Apply.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Values/Generic/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueSeparator.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Css/Values/Traits/MayDependOnBaseUrlIn.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/TraverseSubresourcesIn.hpp"
#include <tuple>
#include <type_traits>
#include <utility>

namespace krys::web
{
  class CachedResource;
}

namespace krys::web::css
{
  /// @brief Whether a type is handled part by part, with a fixed number of them. Types that
  /// set it need `get` and the standard tuple traits.
  /// @note The `KRYS_DEFINE_*_TUPLE_LIKE_CONFORMANCE` macros set it.
  template <typename>
  constexpr bool TreatAsTupleLike = false;

  template <typename T>
  concept TupleLike = TreatAsTupleLike<T>;

  template <typename... Ts>
  constexpr inline bool TreatAsTupleLike<std::tuple<Ts...>> = true;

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

    krys::apply([&](const auto &...x) { (..., caller(x)); }, value);
  }

  template <typename TTuple, typename... TContext>
  void SerialiseOnTupleLikeCoalescing(StringBuilder &builder, const TTuple &value, CSSOMStringView separator,
                                      TContext &&...context) noexcept
  {
    if constexpr (std::tuple_size_v<TTuple> == 2)
    {
      if (get<0>(value) != get<1>(value))
      {
        SerialiseOnTupleLike(builder, std::tuple {get<0>(value), get<1>(value)}, separator,
                             std::forward<TContext>(context)...);
        return;
      }

      Serialise(builder, get<0>(value), std::forward<TContext>(context)...);
    }
    else if constexpr (std::tuple_size_v<TTuple> == 4)
    {
      if (get<3>(value) != get<1>(value))
      {
        SerialiseOnTupleLike(builder, std::tuple {get<0>(value), get<1>(value), get<2>(value), get<3>(value)},
                             separator, std::forward<TContext>(context)...);
        return;
      }

      if (get<2>(value) != get<0>(value))
      {
        SerialiseOnTupleLike(builder, std::tuple {get<0>(value), get<1>(value), get<2>(value)}, separator,
                             std::forward<TContext>(context)...);
        return;
      }

      if (get<1>(value) != get<0>(value))
      {
        SerialiseOnTupleLike(builder, std::tuple {get<0>(value), get<1>(value)}, separator,
                             std::forward<TContext>(context)...);
        return;
      }
      Serialise(builder, get<0>(value), std::forward<TContext>(context)...);
    }
  }

  template <TupleLike T>
  struct traits::Serialise<T>
  {
    template <typename... TContext>
    void operator()(StringBuilder &builder, const T &value, TContext &&...context) noexcept
    {
      if constexpr (SerialisationCoalescing<T>)
      {
        SerialiseOnTupleLikeCoalescing(builder, value, SerialisationSeparatorString<T>,
                                       std::forward<TContext>(context)...);
      }
      else
      {
        SerialiseOnTupleLike(builder, value, SerialisationSeparatorString<T>,
                             std::forward<TContext>(context)...);
      }
    }
  };

  template <TupleLike T>
  struct traits::CollectDependencies<T>
  {
    void operator()(ComputedStyleDependencies &dependencies, const T &value) noexcept
    {
      krys::apply([&](const auto &...part) { (..., css::CollectDependencies(dependencies, part)); }, value);
    }
  };

  template <TupleLike T>
  struct traits::MayDependOnBaseUrlIn<T>
  {
    KRYS_NODISCARD bool operator()(const T &value) const noexcept
    {
      return krys::apply([](const auto &...part) { return (css::MayDependOnBaseUrlIn(part) || ...); }, value);
    }
  };

  template <TupleLike T>
  struct traits::TraverseSubresourcesIn<T>
  {
    KRYS_NODISCARD bool operator()(const Func<bool(const CachedResource &)> &handler,
                                   const T &value) const noexcept
    {
      return krys::apply([&](const auto &...part)
                         { return (css::TraverseSubresourcesIn(handler, part) || ...); }, value);
    }
  };

  namespace detail
  {
    template <typename T, typename TValue>
    KRYS_NODISCARD consteval bool HaveAsManyParts() noexcept
    {
      if constexpr (TupleLike<TValue>)
      {
        return std::tuple_size_v<TValue> == std::tuple_size_v<T>;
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
        using std::get;
        return (predicate(get<I>(from), get<I>(to)) && ...);
      }(std::make_index_sequence<std::tuple_size_v<T>> {});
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
            using std::get;
            return T {
              Convert<TConversion, remove_cvref_t<std::tuple_element_t<I, T>>>(get<I>(value), context...)...};
          }(std::make_index_sequence<std::tuple_size_v<T>> {});
        }
        else
        {
          static_assert(std::tuple_size_v<T> == 1uz,
                        "Only wrappers convert from a value without their parts");
          return T {Convert<TConversion, remove_cvref_t<std::tuple_element_t<0, T>>>(value, context...)};
        }
      }
    };
  }

  template <TupleLike T>
  struct traits::ToComputed<T> : detail::TupleConversion<traits::ToComputed, T>
  {
  };

  template <TupleLike T>
  struct traits::ToSpecified<T> : detail::TupleConversion<traits::ToSpecified, T>
  {
  };

  template <TupleLike T>
  struct traits::Blend<T>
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
        using std::get;
        return T {css::Blend(get<I>(from), get<I>(to), context)...};
      }(std::make_index_sequence<std::tuple_size_v<T>> {});
    }
  };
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

/// @brief Defines tuple-like conformance and that the type should be serialized as space separated.
#define KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                             \
  KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                                                   \
  KRYS_DEFINE_SERIALISATION_SEPARATOR_FOR_TYPE(T, krys::web::css::ValueSeparator::Space)

/// @brief Defines tuple-like conformance and that the type should be serialized as coalescing and space
/// separated.
#define KRYS_DEFINE_COALESCING_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                  \
  static_assert(numberOfArguments == 2 || numberOfArguments == 4);                                           \
  KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                                   \
  template <>                                                                                                \
  constexpr inline bool krys::web::css::SerialisationCoalescing<T> = true;

/// @brief Defines tuple-like conformance and that the type should be serialized as comma separated.
#define KRYS_DEFINE_COMMA_SEPARATED_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                             \
  KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                                                   \
  KRYS_DEFINE_SERIALISATION_SEPARATOR_FOR_TYPE(T, krys::web::css::ValueSeparator::Comma)

/// @brief Defines tuple-like conformance and that the type should be serialized as slash separated.
#define KRYS_DEFINE_SLASH_SEPARATED_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                             \
  KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(T, numberOfArguments)                                                   \
  KRYS_DEFINE_SERIALISATION_SEPARATOR_FOR_TYPE(T, krys::web::css::ValueSeparator::Slash)

/// @brief Defines tuple-like conformance for a wrapper type.
#define KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(T) KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(T, 1)
