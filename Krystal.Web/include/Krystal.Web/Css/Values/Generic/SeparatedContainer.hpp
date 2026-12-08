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
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Generic/RangeLike.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueSeparator.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include <cstddef>
#include <initializer_list>
#include <ranges>
#include <utility>

namespace krys
{
  template <typename T>
  class FixedList;
}

namespace krys::web::css
{
  /// @brief Any number of values of a single type in a @p TContainer, with @p separator between them.
  template <ValueSeparator separator, typename TContainer>
  struct SeparatedContainer
  {
    using Container = TContainer;
    using const_iterator = typename Container::const_iterator;
    using const_reverse_iterator = typename Container::const_reverse_iterator;
    using value_type = typename Container::value_type;

    Container Value;

    SeparatedContainer() noexcept = default;

    SeparatedContainer(std::initializer_list<value_type> values) noexcept : Value {values}
    {
    }

    SeparatedContainer(Container &&container) noexcept : Value {krys::move(container)}
    {
    }

    SeparatedContainer(value_type &&value) noexcept
    requires SameType<Container, FixedList<value_type>>
        : Value {krys::move(value)}
    {
    }

    template <std::ranges::input_range TRange>
    SeparatedContainer(std::from_range_t, TRange &&range) noexcept
        : Value(std::from_range, std::forward<TRange>(range))
    {
    }

    KRYS_NODISCARD const_iterator begin() const noexcept KRYS_LIFETIME_BOUND
    {
      return Value.begin();
    }

    KRYS_NODISCARD const_iterator end() const noexcept KRYS_LIFETIME_BOUND
    {
      return Value.end();
    }

    KRYS_NODISCARD const_reverse_iterator rbegin() const noexcept KRYS_LIFETIME_BOUND
    {
      return Value.rbegin();
    }

    KRYS_NODISCARD const_reverse_iterator rend() const noexcept KRYS_LIFETIME_BOUND
    {
      return Value.rend();
    }

    KRYS_NODISCARD bool empty() const noexcept
    {
      return Value.empty();
    }

    KRYS_NODISCARD size_t size() const noexcept
    {
      return Value.size();
    }

    KRYS_NODISCARD const value_type &operator[](size_t index) const noexcept KRYS_LIFETIME_BOUND
    {
      return Value[index];
    }

    KRYS_NODISCARD const value_type &front() const noexcept KRYS_LIFETIME_BOUND
    {
      return Value.front();
    }

    KRYS_NODISCARD const value_type &back() const noexcept KRYS_LIFETIME_BOUND
    {
      return Value.back();
    }

    KRYS_NODISCARD bool contains(const value_type &value) const noexcept
    requires requires(const Container &container) { container.contains(value); }
    {
      return Value.contains(value);
    }

    KRYS_NODISCARD bool operator==(const SeparatedContainer &) const noexcept = default;
  };

  template <ValueSeparator separator, typename TContainer>
  constexpr inline bool TreatAsRangeLike<SeparatedContainer<separator, TContainer>> = true;

  template <ValueSeparator separator, typename TContainer>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<SeparatedContainer<separator, TContainer>> =
    separator;

  template <typename TContainer>
  struct traits::Parse<SeparatedContainer<ValueSeparator::Comma, TContainer>>
  {
    using List = SeparatedContainer<ValueSeparator::Comma, TContainer>;

    KRYS_NODISCARD Maybe<List> operator()(TokenRange &tokens, PropertyParserState &state,
                                          const NumberParsingOptions &options) noexcept
    {
      auto rangeCopy = tokens;
      List list;
      do
      {
        auto item = css::Parse<typename List::value_type>(rangeCopy, state, options);
        if (!item)
        {
          return null;
        }
        list.Value.push_back(krys::move(*item));
      } while (parse_property::ConsumeComma(rangeCopy));

      tokens = rangeCopy;
      return list;
    }
  };
}
