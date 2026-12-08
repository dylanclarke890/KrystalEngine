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
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Web/Css/Values/Generic/Conformance.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueSeparator.hpp"
#include <array>
#include <cstddef>
#include <utility>

namespace krys::web::css
{
  /// @brief @p N values of a single type, with @p separator between them.
  template <ValueSeparator separator, typename T, size_t N>
  struct SeparatedArray
  {
    using Array = std::array<T, N>;
    using value_type = T;

    Array Value;

    template <typename... Ts>
    requires(sizeof...(Ts) == N && krys::AllTrue<ConvertibleTo<Ts, T>...>)
    constexpr SeparatedArray(Ts... values) noexcept : Value {static_cast<T>(std::forward<Ts>(values))...}
    {
    }

    constexpr SeparatedArray(Array &&array) noexcept : Value(krys::move(array))
    {
    }

    KRYS_NODISCARD constexpr bool operator==(const SeparatedArray &) const noexcept = default;
  };

  template <size_t I, ValueSeparator separator, typename T, size_t N>
  KRYS_NODISCARD constexpr decltype(auto) get(const SeparatedArray<separator, T, N> &array) noexcept
  {
    return std::get<I>(array.Value);
  }

  template <ValueSeparator separator, typename T, size_t N>
  constexpr inline bool TreatAsTupleLike<SeparatedArray<separator, T, N>> = true;

  template <ValueSeparator separator, typename T, size_t N>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<SeparatedArray<separator, T, N>> = separator;

  template <typename T, size_t N>
  using SpaceSeparatedArray = SeparatedArray<ValueSeparator::Space, T, N>;

  template <typename T, size_t N>
  using CommaSeparatedArray = SeparatedArray<ValueSeparator::Comma, T, N>;

  template <typename T>
  using SpaceSeparatedPair = SpaceSeparatedArray<T, 2>;

  template <typename T>
  using CommaSeparatedPair = CommaSeparatedArray<T, 2>;
}

namespace std
{
  template <krys::web::css::ValueSeparator separator, typename T, size_t N>
  class tuple_size<krys::web::css::SeparatedArray<separator, T, N>> : public std::integral_constant<size_t, N>
  {
  };

  template <size_t I, krys::web::css::ValueSeparator separator, typename T, size_t N>
  class tuple_element<I, krys::web::css::SeparatedArray<separator, T, N>>
  {
  public:
    using type = T;
  };
}
