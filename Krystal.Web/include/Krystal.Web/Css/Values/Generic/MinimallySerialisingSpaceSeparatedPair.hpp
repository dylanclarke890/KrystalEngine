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
  /// @brief Two values of a single type, serialised as one if they're equal.
  template <typename T>
  struct MinimallySerialisingSpaceSeparatedPair
  {
    using Array = SpaceSeparatedPair<T>;
    using value_type = T;

    SpaceSeparatedPair<T> Value;

    constexpr MinimallySerialisingSpaceSeparatedPair(T p1, T p2) noexcept
        : Value {krys::move(p1), krys::move(p2)}
    {
    }

    constexpr MinimallySerialisingSpaceSeparatedPair(SpaceSeparatedPair<T> &&array) noexcept
        : Value {krys::move(array)}
    {
    }

    KRYS_NODISCARD constexpr bool
      operator==(const MinimallySerialisingSpaceSeparatedPair<T> &) const noexcept = default;

    KRYS_NODISCARD constexpr const T &first() const noexcept
    {
      return get<0>(Value);
    }

    KRYS_NODISCARD constexpr const T &second() const noexcept
    {
      return get<1>(Value);
    }
  };

  template <size_t I, typename T>
  KRYS_NODISCARD decltype(auto) get(const MinimallySerialisingSpaceSeparatedPair<T> &pair) noexcept
  {
    return get<I>(pair.Value);
  }

  template <typename T>
  constexpr inline bool TreatAsTupleLike<MinimallySerialisingSpaceSeparatedPair<T>> = true;

  template <typename T>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<MinimallySerialisingSpaceSeparatedPair<T>> =
    ValueSeparator::Space;

  template <typename T>
  constexpr inline bool SerialisationCoalescing<MinimallySerialisingSpaceSeparatedPair<T>> = true;
}

namespace std
{
  template <typename T>
  class tuple_size<krys::web::css::MinimallySerialisingSpaceSeparatedPair<T>>
      : public std::integral_constant<size_t, 2>
  {
  };

  template <size_t I, typename T>
  class tuple_element<I, krys::web::css::MinimallySerialisingSpaceSeparatedPair<T>>
  {
  public:
    using type = T;
  };
}
