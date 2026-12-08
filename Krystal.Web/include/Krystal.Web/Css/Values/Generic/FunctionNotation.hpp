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
#include "Krystal.Web/Css/Values/Generic/Conformance.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"
#include <cstddef>
#include <type_traits>
#include <utility>

namespace krys::web::css
{
  /// @brief The function @p C with its parameters.
  template <ValueId C, typename T>
  struct FunctionNotation
  {
    constexpr static auto Name = C;

    T Parameters;

    // Forward * and -> to the parameters for convenience.
    KRYS_NODISCARD constexpr const T &operator*() const noexcept
    {
      return Parameters;
    }

    KRYS_NODISCARD constexpr T &operator*() noexcept
    {
      return Parameters;
    }

    KRYS_NODISCARD constexpr const T *operator->() const noexcept
    {
      return &Parameters;
    }

    KRYS_NODISCARD constexpr T *operator->() noexcept
    {
      return &Parameters;
    }

    KRYS_NODISCARD constexpr operator const T &() const noexcept
    {
      return Parameters;
    }

    KRYS_NODISCARD constexpr operator T &() noexcept
    {
      return Parameters;
    }

    constexpr bool operator==(const FunctionNotation<C, T> &) const noexcept = default;
  };

  // Deduction guide for getter/setters that return values and take r-value references.
  template <typename Keyword, typename T>
  FunctionNotation(Keyword, T) -> FunctionNotation<Keyword::Value, T>;

  template <size_t, ValueId C, typename T>
  KRYS_NODISCARD constexpr const auto &get(const FunctionNotation<C, T> &function) noexcept
  {
    return function.Parameters;
  }

  template <ValueId C, typename T>
  constexpr inline bool TreatAsTupleLike<FunctionNotation<C, T>> = true;
}

namespace std
{
  template <krys::web::css::ValueId C, typename T>
  class tuple_size<krys::web::css::FunctionNotation<C, T>> : public std::integral_constant<size_t, 1>
  {
  };

  template <size_t I, krys::web::css::ValueId C, typename T>
  class tuple_element<I, krys::web::css::FunctionNotation<C, T>>
  {
  public:
    using type = T;
  };
}
