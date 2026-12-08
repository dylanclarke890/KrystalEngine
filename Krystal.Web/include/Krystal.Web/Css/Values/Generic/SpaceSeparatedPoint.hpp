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
#include "Krystal.Web/Css/Values/Generic/SeparatedArray.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueSeparator.hpp"
#include <cstddef>
#include <type_traits>
#include <utility>

namespace krys::web::css
{
  /// @brief A point's two values. If @p isMinimal, it can be made from one value for both, and equal values
  /// are serialised as one.
  template <typename T, bool isMinimal = false>
  struct SpaceSeparatedPoint
  {
    using Array = SpaceSeparatedPair<T>;
    using value_type = T;

    Array Value;

    template <typename U>
    requires isMinimal
    constexpr SpaceSeparatedPoint(const U &both) noexcept : Value(both, both)
    {
    }

    constexpr SpaceSeparatedPoint(T first, T second) noexcept : Value(krys::move(first), krys::move(second))
    {
    }

    constexpr SpaceSeparatedPoint(Array &&array) noexcept : Value(krys::move(array))
    {
    }

    KRYS_NODISCARD constexpr bool operator==(const SpaceSeparatedPoint &) const noexcept = default;

    KRYS_NODISCARD constexpr const T &x() const noexcept
    {
      return get<0>(Value);
    }

    KRYS_NODISCARD constexpr const T &y() const noexcept
    {
      return get<1>(Value);
    }
  };

  template <size_t I, typename T, bool isMinimal>
  KRYS_NODISCARD constexpr decltype(auto) get(const SpaceSeparatedPoint<T, isMinimal> &point) noexcept
  {
    return get<I>(point.Value);
  }

  template <typename T, bool isMinimal>
  constexpr inline bool TreatAsTupleLike<SpaceSeparatedPoint<T, isMinimal>> = true;

  template <typename T, bool isMinimal>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<SpaceSeparatedPoint<T, isMinimal>> =
    ValueSeparator::Space;

  template <typename T, bool isMinimal>
  constexpr inline bool SerialisationCoalescing<SpaceSeparatedPoint<T, isMinimal>> = isMinimal;

  template <typename T>
  using MinimallySerialisingSpaceSeparatedPoint = SpaceSeparatedPoint<T, true>;
}

namespace std
{
  template <typename T, bool isMinimal>
  class tuple_size<krys::web::css::SpaceSeparatedPoint<T, isMinimal>>
      : public std::integral_constant<size_t, 2>
  {
  };

  template <size_t I, typename T, bool isMinimal>
  class tuple_element<I, krys::web::css::SpaceSeparatedPoint<T, isMinimal>>
  {
  public:
    using type = T;
  };
}
