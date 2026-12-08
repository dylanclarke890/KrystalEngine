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
#include "Krystal.Core/Move.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueSeparator.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Css/Values/Traits/MayDependOnBaseUrlIn.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/TraverseSubresourcesIn.hpp"
#include <algorithm>
#include <ranges>
#include <utility>

namespace krys::web
{
  class CachedResource;
}

namespace krys::web::css
{
  /// @brief Whether a type is handled item by item. Types that
  /// set it need `begin` and `end`.
  template <typename>
  constexpr bool TreatAsRangeLike = false;

  template <typename T>
  concept RangeLike = TreatAsRangeLike<T>;

  template <typename T, typename... TContext>
  void SerialiseOnRangeLike(StringBuilder &builder, const T &value,
                            // Passed to each element's conversion, so never forwarded.
                            // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
                            CSSOMStringView separator, TContext &&...context) noexcept
  {
    CSSOMStringView swappedSeparator = u8"";
    for (const auto &element : value)
    {
      builder.Append(std::exchange(swappedSeparator, separator));
      Serialise(builder, element, context...);
    }
  }

  template <RangeLike T>
  struct traits::Serialise<T>
  {
    template <typename... TContext>
    void operator()(StringBuilder &builder, const T &value, TContext &&...context) noexcept
    {
      SerialiseOnRangeLike(builder, value, SerialisationSeparatorString<T>,
                           std::forward<TContext>(context)...);
    }
  };

  template <RangeLike T>
  struct traits::CollectDependencies<T>
  {
    void operator()(ComputedStyleDependencies &dependencies, const T &value) noexcept
    {
      for (const auto &item : value)
      {
        css::CollectDependencies(dependencies, item);
      }
    }
  };

  template <RangeLike T>
  struct traits::MayDependOnBaseUrlIn<T>
  {
    KRYS_NODISCARD bool operator()(const T &value) const noexcept
    {
      return std::ranges::any_of(value, [](const auto &item) { return css::MayDependOnBaseUrlIn(item); });
    }
  };

  template <RangeLike T>
  struct traits::TraverseSubresourcesIn<T>
  {
    KRYS_NODISCARD bool operator()(const Func<bool(const CachedResource &)> &handler,
                                   const T &value) const noexcept
    {
      return std::ranges::any_of(value, [&](const auto &item)
                                 { return css::TraverseSubresourcesIn(handler, item); });
    }
  };

  namespace detail
  {
    template <typename T>
    concept ConstructibleFromRange =
      RangeLike<T>
      && requires(std::ranges::empty_view<typename T::value_type> range) { T(std::from_range, range); };

    template <typename T>
    concept BlendableList = RangeLike<T> && requires(const T &list, typename T::Container container) {
      list[0uz];
      container.push_back(list[0uz]);
      T {krys::move(container)};
    };

    /// @brief Whether @p predicate holds for every pair of items of @p from and @p to, which are as long.
    template <typename T, typename TPredicate>
    KRYS_NODISCARD constexpr bool AllOfListPairs(const T &from, const T &to,
                                                 const TPredicate &predicate) noexcept
    {
      return std::ranges::all_of(std::views::iota(0uz, from.size()),
                                 [&](size_t i) { return predicate(from[i], to[i]); });
    }

    /// @brief Converts item by item.
    template <template <typename> typename TConversion, typename T>
    struct RangeConversion
    {
      template <typename TValue, typename... TContext>
      KRYS_NODISCARD T operator()(const TValue &value, TContext &...context) noexcept
      {
        return T(std::from_range,
                 value
                   | std::views::transform(
                     [&](const auto &item)
                     { return Convert<TConversion, typename T::value_type>(item, context...); }));
      }
    };
  }

  template <detail::ConstructibleFromRange T>
  struct traits::ToComputed<T> : detail::RangeConversion<traits::ToComputed, T>
  {
  };

  template <detail::ConstructibleFromRange T>
  struct traits::ToSpecified<T> : detail::RangeConversion<traits::ToSpecified, T>
  {
  };

  /// @brief Only lists of the same length blend.
  template <detail::BlendableList T>
  struct traits::Blend<T>
  {
    template <typename... TContext>
    KRYS_NODISCARD static bool Equals(const T &from, const T &to, const TContext &...context) noexcept
    {
      return from.size() == to.size()
             && detail::AllOfListPairs(from, to, [&](const auto &a, const auto &b)
                                       { return EqualsForBlending(a, b, context...); });
    }

    template <typename... TContext>
    KRYS_NODISCARD static bool CanBlend(const T &from, const T &to, const TContext &...context) noexcept
    {
      return from.size() == to.size()
             && detail::AllOfListPairs(from, to, [&](const auto &a, const auto &b)
                                       { return css::CanBlend(a, b, context...); });
    }

    template <typename... TContext>
    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const T &from, const T &to,
                                                    const TContext &...context) noexcept
    {
      return from.size() == to.size()
             && !detail::AllOfListPairs(
               from, to, [&](const auto &a, const auto &b)
               { return !css::RequiresInterpolationForAccumulativeIteration(a, b, context...); });
    }

    template <typename TContext>
    KRYS_NODISCARD T operator()(const T &from, const T &to, const TContext &context) noexcept
    {
      typename T::Container result;
      result.reserve(from.size());
      for (size_t i = 0uz; i < from.size(); ++i)
      {
        result.push_back(css::Blend(from[i], to[i], context));
      }
      return T {krys::move(result)};
    }
  };
}

/// @brief Defines range-like conformance for a type.
#define KRYS_DEFINE_RANGE_LIKE_CONFORMANCE(T)                                                                \
  template <>                                                                                                \
  constexpr inline bool ::krys::web::css::TreatAsRangeLike<T> = true;

/// @brief Defines range-like conformance and that the type should be serialized as space separated.
#define KRYS_DEFINE_SPACE_SEPARATED_RANGE_LIKE_CONFORMANCE(T)                                                \
  KRYS_DEFINE_RANGE_LIKE_CONFORMANCE(T)                                                                      \
  KRYS_DEFINE_SERIALISATION_SEPARATOR_FOR_TYPE(T, krys::web::css::ValueSeparator::Space)

/// @brief Defines a range-like conformance and that the type should be serialized as comma separated.
#define KRYS_DEFINE_COMMA_SEPARATED_RANGE_LIKE_CONFORMANCE(T)                                                \
  KRYS_DEFINE_RANGE_LIKE_CONFORMANCE(T)                                                                      \
  KRYS_DEFINE_SERIALISATION_SEPARATOR_FOR_TYPE(T, krys::web::css::ValueSeparator::Comma)
