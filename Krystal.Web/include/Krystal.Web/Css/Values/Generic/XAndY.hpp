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
#include "Krystal.Web/Css/Values/Traits/Internals/TupleLike.hpp"
#include <cstddef>
#include <tuple>
#include <type_traits>

namespace krys::web::css
{
  /// @brief A value for each axis. Unlike those of a `Point`, they can have any type.
  template <typename T>
  struct XAndY
  {
  private:
    T _x;
    T _y;

  public:
    constexpr XAndY(T x, T y) noexcept : _x(krys::move(x)), _y(krys::move(y))
    {
    }

    KRYS_NODISCARD constexpr const T &x() const noexcept KRYS_LIFETIME_BOUND
    {
      return _x;
    }

    KRYS_NODISCARD constexpr const T &y() const noexcept KRYS_LIFETIME_BOUND
    {
      return _y;
    }

    KRYS_NODISCARD constexpr bool operator==(const XAndY &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <typename T>
  struct Shape<XAndY<T>> : TupleShape<&XAndY<T>::x, &XAndY<T>::y>
  {
  };
}
