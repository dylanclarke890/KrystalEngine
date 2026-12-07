/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedKeyword.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web::style
{
  // Specialization for `TupleLike` (wrapper).
  template <css::TupleLike StyleType>
  requires(std::tuple_size_v<StyleType> == 1)
  struct SpecifiedConversion<StyleType>
  {
    template <typename Specified>
    KRYS_NODISCARD StyleType operator()(BuilderState &state, const Specified &value) noexcept
    {
      return {ConvertSpecified<remove_cvref_t<std::tuple_element_t<0, StyleType>>>(state, value)};
    }
  };

  // Specialization for `css::CommaSeparatedFixedList`.
  template <typename StyleType>
  struct SpecifiedConversion<css::CommaSeparatedFixedList<StyleType>>
  {
    template <typename Specified>
    KRYS_NODISCARD css::CommaSeparatedFixedList<StyleType>
      operator()(BuilderState &state, const css::CommaSeparatedList<Specified> &value) noexcept
    {
      return css::CommaSeparatedFixedList<StyleType>(
        std::from_range, value
                           | std::views::transform([&](const auto &item)
                                                   { return ConvertSpecified<StyleType>(state, item); }));
    }
  };

  // Specialization for types derived from `css::ValueOrKeyword`, which name their specified type.
  template <css::ValueOrKeywordDerived T>
  struct SpecifiedConversion<T>
  {
    KRYS_NODISCARD T operator()(BuilderState &state, const typename T::Specified &value) noexcept
    {
      return krys::SwitchOn(
        value, [](typename T::Keyword keyword) -> T { return keyword; },
        [&](const auto &other) -> T
        {
          if constexpr (requires { typename T::Value::CSS; })
          {
            return ConvertToStyle(typename T::Value::CSS {other}, state);
          }
          else if constexpr (SameType<remove_cvref_t<decltype(other)>, typename T::Value>)
          {
            return typename T::Value {other};
          }
          else
          {
            return ConvertToStyle(other, state);
          }
        });
    }
  };

  // Specialization for types derived from `css::ListOrNone`.
  template <css::ListOrNoneDerived T>
  struct SpecifiedConversion<T>
  {
    template <typename Specified>
    KRYS_NODISCARD T operator()(BuilderState &state, const css::CommaSeparatedList<Specified> &value) noexcept
    {
      if (css::SpecifiedKeyword(value) == css::ValueId::None)
      {
        return css::keywords::None {};
      }
      return ConvertSpecified<typename T::List>(state, value);
    }
  };

  // Specialization for types derived from `css::ListOrDefault`.
  template <css::ListOrDefaultDerived T>
  struct SpecifiedConversion<T>
  {
    template <typename Specified>
    KRYS_NODISCARD T operator()(BuilderState &state, const css::CommaSeparatedList<Specified> &value) noexcept
    {
      return ConvertSpecified<typename T::List>(state, value);
    }
  };

  // Specialization for types derived from `css::EnumSetOrKeywordBase`.
  template <css::EnumSetOrKeywordBaseDerived T>
  struct SpecifiedConversion<T>
  {
    KRYS_NODISCARD T operator()(BuilderState &, const typename T::Specified &value) noexcept
    {
      return krys::SwitchOn(
        value.Value, [](typename T::Keyword keyword) -> T { return keyword; },
        [](const auto &combination) -> T
        {
          typename T::EnumSet result;
          auto add = [&]<css::ValueId C>(const Maybe<css::KeywordValueConstant<C>> &keyword)
          {
            if (keyword)
            {
              result.Value.Add(FromValueId<typename T::value_type>(C));
            }
          };
          krys::apply([&](const auto &...keywords) { (add(keywords), ...); }, combination);
          return result;
        });
    }
  };
}
