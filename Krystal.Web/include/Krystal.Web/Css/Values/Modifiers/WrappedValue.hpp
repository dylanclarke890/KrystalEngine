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
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <ranges>
#include <tuple>
#include <utility>

/// @file
/// @brief What `Separated` and `Coalescing` have in common. They hold their value instead of deriving from
/// it, so that a conversion can't drop them.

namespace krys
{
  template <typename T>
  class FixedList;
}

namespace krys::web::css
{
  template <typename T>
  struct SharedFixedList;
}

namespace krys::web::css::detail
{
  /// @brief A value that's reached with `*` and `->`. `->` goes through all the wrappers around a value.
  template <typename T>
  struct WrappedValue
  {
  protected:
    T _value;

  public:
    constexpr WrappedValue() noexcept
    requires DefaultConstructible<T>
    = default;

    constexpr WrappedValue(T value) noexcept : _value(krys::move(value))
    {
    }

    KRYS_NODISCARD constexpr const T &operator*() const noexcept KRYS_LIFETIME_BOUND
    {
      return _value;
    }

    KRYS_NODISCARD constexpr T &operator*() noexcept KRYS_LIFETIME_BOUND
    {
      return _value;
    }

    KRYS_NODISCARD constexpr decltype(auto) operator->() const noexcept KRYS_LIFETIME_BOUND
    {
      return Arrow(_value);
    }

    KRYS_NODISCARD constexpr decltype(auto) operator->() noexcept KRYS_LIFETIME_BOUND
    {
      return Arrow(_value);
    }

    KRYS_NODISCARD constexpr bool operator==(const WrappedValue &) const noexcept = default;

  private:
    /// @brief Another wrapper, whose own `->` is applied next, or a pointer to the value.
    template <typename U>
    KRYS_NODISCARD constexpr static decltype(auto) Arrow(U &value) noexcept
    {
      if constexpr (requires { value.operator->(); })
      {
        return (value);
      }
      else
      {
        return std::addressof(value);
      }
    }
  };

  /// @brief Whether a @p T can be made from @p TArgs, one for each of its parts.
  template <typename T, typename... TArgs>
  KRYS_NODISCARD consteval bool ArePartsOf() noexcept
  {
    if constexpr (sizeof...(TArgs) < 2uz)
    {
      return false;
    }
    else if constexpr (sizeof...(TArgs) != PartCount<T>)
    {
      return false;
    }
    else
    {
      return []<size_t... I>(std::index_sequence<I...>)
      {
        return (ConvertibleTo<TArgs, PartType<I, T>> && ...);
      }(std::index_sequence_for<TArgs...> {});
    }
  }

  /// @brief A wrapped value with a fixed number of parts, which it can be made from.
  template <typename T>
  struct WrappedTuple : WrappedValue<T>
  {
    constexpr WrappedTuple(T value) noexcept : WrappedValue<T>(krys::move(value))
    {
    }

    template <typename... TArgs>
    requires(ArePartsOf<T, TArgs...>())
    constexpr WrappedTuple(TArgs &&...parts) noexcept
        : WrappedValue<T>(Create(std::index_sequence_for<TArgs...> {}, std::forward<TArgs>(parts)...))
    {
    }

    KRYS_NODISCARD constexpr bool operator==(const WrappedTuple &) const noexcept = default;

  private:
    template <size_t... I, typename... TArgs>
    KRYS_NODISCARD constexpr static T Create(std::index_sequence<I...>, TArgs &&...parts) noexcept
    {
      return T {static_cast<PartType<I, T>>(std::forward<TArgs>(parts))...};
    }
  };

  /// @brief A wrapped container, which can be read as one.
  template <typename T>
  struct WrappedRange : WrappedValue<T>
  {
    using Container = T;
    using value_type = typename T::value_type;
    using const_iterator = decltype(std::declval<const T &>().begin());
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    constexpr WrappedRange() noexcept
    requires DefaultConstructible<T>
    = default;

    constexpr WrappedRange(T value) noexcept : WrappedValue<T>(krys::move(value))
    {
    }

    constexpr WrappedRange(std::initializer_list<value_type> values) noexcept : WrappedValue<T>(T(values))
    {
    }

    constexpr WrappedRange(value_type &&value) noexcept
    requires SameAsAnyOf<T, FixedList<value_type>, SharedFixedList<value_type>>
        : WrappedValue<T>(T {krys::move(value)})
    {
    }

    template <std::ranges::input_range TRange>
    constexpr WrappedRange(std::from_range_t, TRange &&range) noexcept
        : WrappedValue<T>(T(std::from_range, std::forward<TRange>(range)))
    {
    }

    KRYS_NODISCARD constexpr const_iterator begin() const noexcept KRYS_LIFETIME_BOUND
    {
      return this->_value.begin();
    }

    KRYS_NODISCARD constexpr const_iterator end() const noexcept KRYS_LIFETIME_BOUND
    {
      return this->_value.end();
    }

    KRYS_NODISCARD constexpr const_reverse_iterator rbegin() const noexcept KRYS_LIFETIME_BOUND
    {
      return const_reverse_iterator(end());
    }

    KRYS_NODISCARD constexpr const_reverse_iterator rend() const noexcept KRYS_LIFETIME_BOUND
    {
      return const_reverse_iterator(begin());
    }

    KRYS_NODISCARD constexpr bool empty() const noexcept
    {
      return this->_value.empty();
    }

    KRYS_NODISCARD constexpr size_t size() const noexcept
    {
      return this->_value.size();
    }

    KRYS_NODISCARD constexpr const value_type &operator[](size_t index) const noexcept KRYS_LIFETIME_BOUND
    {
      return this->_value[index];
    }

    KRYS_NODISCARD constexpr const value_type &front() const noexcept KRYS_LIFETIME_BOUND
    {
      return this->_value.front();
    }

    KRYS_NODISCARD constexpr const value_type &back() const noexcept KRYS_LIFETIME_BOUND
    {
      return this->_value.back();
    }

    KRYS_NODISCARD constexpr bool contains(const value_type &value) const noexcept
    requires requires(const T &container) { container.contains(value); }
    {
      return this->_value.contains(value);
    }

    KRYS_NODISCARD constexpr bool operator==(const WrappedRange &) const noexcept = default;
  };
}
