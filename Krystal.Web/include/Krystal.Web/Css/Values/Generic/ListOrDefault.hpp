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
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Web/Css/Values/Generic/RangeLike.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueSeparator.hpp"
#include <cstddef>
#include <memory>

namespace krys::web::css
{
  /// @brief A list that acts as if it had a single default item when it's empty.
  /// @tparam TDefaulter Called for a reference to the default item.
  template <typename TList, typename TDefaulter>
  struct ListOrDefault
  {
    /// @brief Constructs the list with only the default item.
    struct DefaultValueToken
    {
    };

    constexpr static DefaultValueToken DefaultValue {};

    using List = TList;
    using value_type = typename List::value_type;
    using const_iterator = const value_type *;

  private:
    List _list;
    KRYS_NO_UNIQUE_ADDRESS TDefaulter _defaulter;

  public:
    ListOrDefault(List &&list, TDefaulter &&defaulter = TDefaulter()) noexcept
        : _list {krys::move(list)}, _defaulter {krys::move(defaulter)}
    {
    }

    ListOrDefault(DefaultValueToken, TDefaulter &&defaulter = TDefaulter()) noexcept
        : _list {}, _defaulter {krys::move(defaulter)}
    {
    }

    KRYS_NODISCARD const_iterator begin() const noexcept
    {
      return IsDefault() ? std::addressof(_defaulter()) : std::to_address(_list.begin());
    }

    KRYS_NODISCARD const_iterator end() const noexcept
    {
      return begin() + size();
    }

    KRYS_NODISCARD size_t size() const noexcept
    {
      return IsDefault() ? 1 : _list.size();
    }

    KRYS_NODISCARD const value_type &operator[](size_t index) const noexcept
    {
      return IsDefault() ? _defaulter() : _list[index];
    }

    KRYS_NODISCARD bool IsDefault() const noexcept
    {
      return _list.empty();
    }

    KRYS_NODISCARD bool operator==(const ListOrDefault &) const noexcept = default;
  };

  template <typename TList, typename TDefaulter>
  constexpr inline bool TreatAsRangeLike<ListOrDefault<TList, TDefaulter>> = true;

  template <typename TList, typename TDefaulter>
  constexpr inline Maybe<ValueSeparator> SerialisationSeparator<ListOrDefault<TList, TDefaulter>> =
    SerialisationSeparator<TList>;

  /// @brief A type that derives from `ListOrDefault`.
  template <typename T>
  concept ListOrDefaultDerived = IsBaseOfTemplate<ListOrDefault, T>;
}

/// @brief Defines range-like conformance for a type that derives from `ListOrDefault`.
#define KRYS_DEFINE_RANGE_LIKE_CONFORMANCE_FOR_LIST_OR_DEFAULT_DERIVED_TYPE(t)                               \
  KRYS_DEFINE_RANGE_LIKE_CONFORMANCE(t)                                                                      \
  template <>                                                                                                \
  constexpr inline ::krys::Maybe<::krys::web::css::ValueSeparator>                                           \
    krys::web::css::SerialisationSeparator<t> = krys::web::css::SerialisationSeparator<typename t::List>;
