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
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include <cstddef>
#include <type_traits>
#include <utility>

namespace krys::web::css
{
  /// @brief The values of a box's four edges, with @p separator between them. If @p isMinimal, those that
  /// repeat the others are left out when they're serialised.
  template <ValueSeparator separator, typename T, bool isMinimal = false>
  struct SeparatedRectEdges : public RectEdges<T>
  {
    using value_type = T;

    constexpr SeparatedRectEdges(T all) noexcept : RectEdges<T> {all, all, all, all}
    {
    }

    constexpr SeparatedRectEdges(T top, T right, T bottom, T left) noexcept
        : RectEdges<T> {krys::move(top), krys::move(right), krys::move(bottom), krys::move(left)}
    {
    }

    constexpr SeparatedRectEdges(RectEdges<T> &&edges) noexcept : RectEdges<T> {krys::move(edges)}
    {
    }

    KRYS_NODISCARD constexpr bool operator==(const SeparatedRectEdges &) const noexcept = default;
  };

  template <size_t I, ValueSeparator separator, typename T, bool isMinimal>
  KRYS_NODISCARD const auto &get(const SeparatedRectEdges<separator, T, isMinimal> &edges) noexcept
  {
    if constexpr (I == 0)
    {
      return edges.Top();
    }
    else if constexpr (I == 1)
    {
      return edges.Right();
    }
    else if constexpr (I == 2)
    {
      return edges.Bottom();
    }
    else if constexpr (I == 3)
    {
      return edges.Left();
    }
  }

  template <ValueSeparator separator, typename T, bool isMinimal>
  constexpr inline bool TreatAsTupleLike<SeparatedRectEdges<separator, T, isMinimal>> = true;

  template <ValueSeparator separator, typename T, bool isMinimal>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<SeparatedRectEdges<separator, T, isMinimal>> =
    separator;

  template <ValueSeparator separator, typename T, bool isMinimal>
  constexpr inline bool SerialisationCoalescing<SeparatedRectEdges<separator, T, isMinimal>> = isMinimal;

  template <typename T>
  using SpaceSeparatedRectEdges = SeparatedRectEdges<ValueSeparator::Space, T>;

  template <typename T>
  using CommaSeparatedRectEdges = SeparatedRectEdges<ValueSeparator::Comma, T>;

  /// @brief `<type>{1,4}`, read as `margin` is: a missing left is the right, a missing bottom is the top, and
  /// a missing right is the top.
  template <typename T>
  using MinimallySerialisingSpaceSeparatedRectEdges = SeparatedRectEdges<ValueSeparator::Space, T, true>;
}

namespace std
{
  template <krys::web::css::ValueSeparator separator, typename T, bool isMinimal>
  class tuple_size<krys::web::css::SeparatedRectEdges<separator, T, isMinimal>>
      : public std::integral_constant<size_t, 4>
  {
  };

  template <size_t I, krys::web::css::ValueSeparator separator, typename T, bool isMinimal>
  class tuple_element<I, krys::web::css::SeparatedRectEdges<separator, T, isMinimal>>
  {
  public:
    using type = T;
  };
}
