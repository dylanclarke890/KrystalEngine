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

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include <cstddef>
#include <utility>

namespace krys::web::css
{
  /// @brief Wraps a list and enforces the invariant that it is either created with a non-empty value or
  /// `keywords::None`.
  template <typename T>
  struct ListOrNone
  {
    using List = T;
    using const_iterator = typename List::const_iterator;
    using const_reverse_iterator = typename List::const_reverse_iterator;
    using value_type = typename List::value_type;

  protected:
    // An empty list indicates the value `none`. This invariant is ensured
    // with a release assert in the constructor.
    List _value;

  public:
    ListOrNone(List list) noexcept : _value {krys::move(list)}
    {
      krys_assert(!_value.empty());
    }

    ListOrNone(keywords::None) noexcept : _value {}
    {
    }

    KRYS_NODISCARD const_iterator begin() const noexcept
    {
      return _value.begin();
    }

    KRYS_NODISCARD const_iterator end() const noexcept
    {
      return _value.end();
    }

    KRYS_NODISCARD const_reverse_iterator rbegin() const noexcept
    {
      return _value.rbegin();
    }

    KRYS_NODISCARD const_reverse_iterator rend() const noexcept
    {
      return _value.rend();
    }

    KRYS_NODISCARD const value_type &front() const noexcept
    {
      return _value.front();
    }

    KRYS_NODISCARD const value_type &back() const noexcept
    {
      return _value.back();
    }

    KRYS_NODISCARD size_t size() const noexcept
    {
      return _value.size();
    }

    KRYS_NODISCARD const value_type &operator[](size_t i) const noexcept
    {
      return _value[i];
    }

    KRYS_NODISCARD bool operator==(const ListOrNone &) const noexcept = default;

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      return _value.empty();
    }

    KRYS_NODISCARD bool IsList() const noexcept
    {
      return !_value.empty();
    }

    template <typename... F>
    KRYS_NODISCARD decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (IsNone())
      {
        return visitor(keywords::None {});
      }

      return visitor(_value);
    }
  };

  /// @brief A type that derives from `ListOrNone`.
  template <typename T>
  concept ListOrNoneDerived = IsBaseOfTemplate<ListOrNone, T>;
}

namespace krys::web::css::traits
{
  /// @brief A `ListOrNone`, or a class derived from one, is handled as `none` or its list.
  template <ListOrNoneDerived T>
  struct Shape<T> : VariantShape
  {
  };

  /// @brief `none`, or the list.
  template <ListOrNoneDerived T>
  struct Parse<T>
  {
    KRYS_NODISCARD Maybe<T> operator()(TokenRange &tokens, PropertyParserState &state,
                                       const NumberParsingOptions &options) noexcept
    {
      if (auto none = css::Parse<keywords::None>(tokens, state, options))
      {
        return T {*none};
      }
      auto list = css::Parse<typename T::List>(tokens, state, options);
      return list ? Maybe<T> {T {krys::move(*list)}} : null;
    }
  };
}
