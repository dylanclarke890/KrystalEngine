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
#include "Krystal.Core/Containers/RefCountedFixedList.hpp"
#include "Krystal.Core/Memory/PointerComparison.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Web/Css/Values/Generic/Conformance.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueSeparator.hpp"
#include <cstddef>
#include <initializer_list>
#include <ranges>
#include <utility>

namespace krys::web::css
{
  /// @brief Any number of values of a single type, with @p separator between them. Copies share the values.
  template <ValueSeparator separator, typename T>
  struct SeparatedRefCountedFixedList
  {
    using Container = krys::RefCountedFixedList<T>;
    using const_iterator = typename Container::const_iterator;
    using const_reverse_iterator = typename Container::const_reverse_iterator;
    using value_type = typename Container::value_type;

    Ref<Container> Value;

    SeparatedRefCountedFixedList(T &&value) noexcept : Value {Container::Create(krys::move(value))}
    {
    }

    SeparatedRefCountedFixedList(std::initializer_list<T> initializerList) noexcept
        : Value {Container::Create(initializerList)}
    {
    }

    SeparatedRefCountedFixedList(Ref<Container> &&value) noexcept : Value {krys::move(value)}
    {
    }

    template <std::ranges::forward_range TRange>
    SeparatedRefCountedFixedList(std::from_range_t, TRange &&range) noexcept
        : Value {Container::Create(std::from_range, std::forward<TRange>(range))}
    {
    }

    KRYS_NODISCARD const_iterator begin() const noexcept KRYS_LIFETIME_BOUND
    {
      return Value->begin();
    }

    KRYS_NODISCARD const_iterator end() const noexcept KRYS_LIFETIME_BOUND
    {
      return Value->end();
    }

    KRYS_NODISCARD const_reverse_iterator rbegin() const noexcept KRYS_LIFETIME_BOUND
    {
      return Value->rbegin();
    }

    KRYS_NODISCARD const_reverse_iterator rend() const noexcept KRYS_LIFETIME_BOUND
    {
      return Value->rend();
    }

    KRYS_NODISCARD bool empty() const noexcept
    {
      return Value->empty();
    }

    KRYS_NODISCARD size_t size() const noexcept
    {
      return Value->size();
    }

    KRYS_NODISCARD const T &operator[](size_t i) const noexcept KRYS_LIFETIME_BOUND
    {
      return (*Value)[i];
    }

    KRYS_NODISCARD const T &front() const noexcept KRYS_LIFETIME_BOUND
    {
      return Value->front();
    }

    KRYS_NODISCARD const T &back() const noexcept KRYS_LIFETIME_BOUND
    {
      return Value->back();
    }

    KRYS_NODISCARD bool operator==(const SeparatedRefCountedFixedList &other) const noexcept
    {
      return ArePointingToEqualData(Value, other.Value);
    }
  };

  template <ValueSeparator separator, typename T>
  constexpr inline bool TreatAsRangeLike<SeparatedRefCountedFixedList<separator, T>> = true;

  template <ValueSeparator separator, typename T>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<SeparatedRefCountedFixedList<separator, T>> =
    separator;

  template <typename T>
  using SpaceSeparatedRefCountedFixedList = SeparatedRefCountedFixedList<ValueSeparator::Space, T>;

  template <typename T>
  using CommaSeparatedRefCountedFixedList = SeparatedRefCountedFixedList<ValueSeparator::Comma, T>;
}
