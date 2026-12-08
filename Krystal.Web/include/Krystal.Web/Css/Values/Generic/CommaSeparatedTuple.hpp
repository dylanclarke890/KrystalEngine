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
#include "Krystal.Web/Css/Values/Generic/Conformance.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueSeparator.hpp"
#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace krys::web::css
{
  /// @brief Values of different types, with commas between them.
  template <typename... Ts>
  struct CommaSeparatedTuple
  {
    using Tuple = std::tuple<Ts...>;

    std::tuple<Ts...> Value;

    constexpr CommaSeparatedTuple(Ts &&...values) noexcept
        : Value(std::make_tuple(std::forward<Ts>(values)...))
    {
    }

    constexpr CommaSeparatedTuple(const Ts &...values) noexcept : Value(std::make_tuple(values...))
    {
    }

    constexpr CommaSeparatedTuple(std::tuple<Ts...> &&tuple) noexcept : Value(krys::move(tuple))
    {
    }

    KRYS_NODISCARD constexpr bool operator==(const CommaSeparatedTuple<Ts...> &) const noexcept = default;
  };

  template <size_t I, typename... Ts>
  KRYS_NODISCARD decltype(auto) get(const CommaSeparatedTuple<Ts...> &tuple) noexcept
  {
    return std::get<I>(tuple.Value);
  }

  template <typename... Ts>
  constexpr inline bool TreatAsTupleLike<CommaSeparatedTuple<Ts...>> = true;

  template <typename... Ts>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<CommaSeparatedTuple<Ts...>> =
    ValueSeparator::Comma;
}

namespace std
{
  template <typename... Ts>
  class tuple_size<krys::web::css::CommaSeparatedTuple<Ts...>>
      : public std::integral_constant<size_t, sizeof...(Ts)>
  {
  };

  template <size_t I, typename... Ts>
  class tuple_element<I, krys::web::css::CommaSeparatedTuple<Ts...>>
  {
  public:
    using type = tuple_element_t<I, tuple<Ts...>>;
  };
}
