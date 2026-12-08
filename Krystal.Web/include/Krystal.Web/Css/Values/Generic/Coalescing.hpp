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
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/WrappedValue.hpp"
#include <cstddef>
#include <tuple>
#include <utility>

namespace krys::web::css
{
  /// @brief A value with two or four parts, `<x>{1,2}` or `<x>{1,4}`, without those that repeat the others
  /// when it's serialised. A missing second or third part is the first, and a missing fourth is the second,
  /// as `margin`'s are.
  /// @note What's between the parts is up to the `Separated` around it, which serialises and parses it.
  template <typename T>
  struct Coalescing : detail::WrappedTuple<T>
  {
    using detail::WrappedTuple<T>::WrappedTuple;

    /// @brief All the parts are @p all.
    template <typename U>
    requires(!OneOf<U, T, Coalescing<T>> && ConvertibleTo<const U &, std::tuple_element_t<0uz, T>>)
    constexpr Coalescing(const U &all) noexcept
        : detail::WrappedTuple<T>(Fill(std::make_index_sequence<std::tuple_size_v<T>> {}, all))
    {
    }

    KRYS_NODISCARD constexpr bool operator==(const Coalescing &) const noexcept = default;

  private:
    template <size_t... I, typename U>
    KRYS_NODISCARD constexpr static T Fill(std::index_sequence<I...>, const U &all) noexcept
    {
      return T {static_cast<std::tuple_element_t<I, T>>(all)...};
    }
  };

  template <size_t I, typename T>
  KRYS_NODISCARD constexpr const auto &get(const Coalescing<T> &value) noexcept
  {
    using std::get;
    return get<I>(*value);
  }

  template <typename T>
  constexpr inline bool TreatAsTupleLike<Coalescing<T>> = TupleLike<T>;
}

namespace std
{
  template <typename T>
  requires krys::web::css::TupleLike<T>
  struct tuple_size<krys::web::css::Coalescing<T>> : tuple_size<T>
  {
  };

  template <size_t I, typename T>
  requires krys::web::css::TupleLike<T>
  struct tuple_element<I, krys::web::css::Coalescing<T>> : tuple_element<I, T>
  {
  };
}
