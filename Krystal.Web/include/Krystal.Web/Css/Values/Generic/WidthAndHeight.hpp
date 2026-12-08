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
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include <cstddef>
#include <tuple>
#include <type_traits>

namespace krys::web::css
{
  /// @brief A value for each dimension. Unlike those of a `Size`, they can have any type.
  template <typename T>
  struct WidthAndHeight
  {
  private:
    T _width;
    T _height;

  public:
    constexpr WidthAndHeight(T width, T height) noexcept
        : _width(krys::move(width)), _height(krys::move(height))
    {
    }

    KRYS_NODISCARD constexpr const T &Width() const noexcept KRYS_LIFETIME_BOUND
    {
      return _width;
    }

    KRYS_NODISCARD constexpr const T &Height() const noexcept KRYS_LIFETIME_BOUND
    {
      return _height;
    }

    KRYS_NODISCARD constexpr bool operator==(const WidthAndHeight &) const noexcept = default;
  };

  template <size_t I, typename T>
  KRYS_NODISCARD constexpr const T &get(const WidthAndHeight<T> &value) noexcept
  {
    static_assert(I < 2uz);
    if constexpr (I == 0uz)
    {
      return value.Width();
    }
    else
    {
      return value.Height();
    }
  }

  template <typename T>
  constexpr inline bool TreatAsTupleLike<WidthAndHeight<T>> = true;
}

namespace std
{
  template <typename T>
  struct tuple_size<krys::web::css::WidthAndHeight<T>> : integral_constant<size_t, 2uz>
  {
  };

  template <size_t I, typename T>
  struct tuple_element<I, krys::web::css::WidthAndHeight<T>>
  {
    using type = T;
  };
}
