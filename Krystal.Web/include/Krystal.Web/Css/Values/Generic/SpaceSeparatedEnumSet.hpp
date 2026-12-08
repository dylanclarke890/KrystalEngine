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
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Web/Css/Values/Generic/Conformance.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueSeparator.hpp"
#include <cstddef>
#include <initializer_list>
#include <ranges>
#include <utility>

namespace krys::web::css
{
  /// @brief A set of keywords, serialised in the order of their enumerators.
  template <IsEnum T>
  struct SpaceSeparatedEnumSet
  {
    using Container = EnumSet<T>;
    using StorageType = typename Container::StorageType;
    using const_iterator = typename Container::iterator;
    using value_type = T;

    Container Value;

    constexpr SpaceSeparatedEnumSet() noexcept = default;

    constexpr SpaceSeparatedEnumSet(std::initializer_list<T> initializerList) noexcept
        : Value {initializerList}
    {
    }

    constexpr SpaceSeparatedEnumSet(Container &&container) noexcept : Value {krys::move(container)}
    {
    }

    template <std::ranges::input_range TRange>
    constexpr SpaceSeparatedEnumSet(std::from_range_t, TRange &&range) noexcept
        : Value(std::from_range, std::forward<TRange>(range))
    {
    }

    KRYS_NODISCARD constexpr static SpaceSeparatedEnumSet FromRaw(StorageType rawValue) noexcept
    {
      return Container::FromRaw(rawValue);
    }

    KRYS_NODISCARD constexpr StorageType ToRaw() const noexcept
    {
      return Value.ToRaw();
    }

    KRYS_NODISCARD constexpr const_iterator begin() const noexcept
    {
      return Value.begin();
    }

    KRYS_NODISCARD constexpr const_iterator end() const noexcept
    {
      return Value.end();
    }

    KRYS_NODISCARD constexpr bool empty() const noexcept
    {
      return Value.empty();
    }

    KRYS_NODISCARD constexpr size_t size() const noexcept
    {
      return Value.size();
    }

    KRYS_NODISCARD constexpr bool contains(T e) const noexcept
    {
      return Value.contains(e);
    }

    KRYS_NODISCARD constexpr bool ContainsAny(Container other) const noexcept
    {
      return Value.ContainsAny(other);
    }

    KRYS_NODISCARD constexpr bool ContainsAll(Container other) const noexcept
    {
      return Value.ContainsAll(other);
    }

    KRYS_NODISCARD constexpr bool ContainsOnly(Container other) const noexcept
    {
      return Value.ContainsOnly(other);
    }

    friend constexpr SpaceSeparatedEnumSet operator&(SpaceSeparatedEnumSet lhs,
                                                     SpaceSeparatedEnumSet rhs) noexcept
    {
      return lhs.Value & rhs.Value;
    }

    friend constexpr SpaceSeparatedEnumSet operator-(SpaceSeparatedEnumSet lhs,
                                                     SpaceSeparatedEnumSet rhs) noexcept
    {
      return lhs.Value - rhs.Value;
    }

    friend constexpr SpaceSeparatedEnumSet operator^(SpaceSeparatedEnumSet lhs,
                                                     SpaceSeparatedEnumSet rhs) noexcept
    {
      return lhs.Value ^ rhs.Value;
    }

    constexpr bool operator==(const SpaceSeparatedEnumSet &) const noexcept = default;
  };

  template <typename T>
  constexpr inline auto TreatAsRangeLike<SpaceSeparatedEnumSet<T>> = true;

  template <typename T>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<SpaceSeparatedEnumSet<T>> =
    ValueSeparator::Space;
}
