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

#include "Krystal.Web/Css/Values/Internals/Conversions.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedKeyword.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueIdMappings.hpp"

/// @file
/// @brief The conversions of types derived from `ValueOrKeyword` and the like.

namespace krys::web::css
{
  template <ValueOrKeywordDerived T>
  struct ToComputed<T>
  {
    KRYS_NODISCARD T operator()(const typename T::Specified &value, const style::BuilderState &state) noexcept
    {
      return krys::SwitchOn(
        value, [](typename T::Keyword keyword) -> T { return keyword; },
        [&](const auto &other) -> T
        {
          if constexpr (requires { typename T::Value::CSS; })
          {
            return ConvertToComputed<typename T::Value>(typename T::Value::CSS {other}, state);
          }
          else
          {
            return ConvertToComputed<typename T::Value>(other, state);
          }
        });
    }
  };

  template <ListOrNoneDerived T>
  struct ToComputed<T>
  {
    template <typename TValue>
    KRYS_NODISCARD T operator()(const CommaSeparatedList<TValue> &value, style::BuilderState &state) noexcept
    {
      if (SpecifiedKeyword(value) == ValueId::None)
      {
        return keywords::None {};
      }
      return ConvertToComputed<typename T::List>(value, state);
    }
  };

  template <ListOrDefaultDerived T>
  struct ToComputed<T>
  {
    template <typename TValue>
    KRYS_NODISCARD T operator()(const CommaSeparatedList<TValue> &value, style::BuilderState &state) noexcept
    {
      return ConvertToComputed<typename T::List>(value, state);
    }
  };

  template <EnumSetOrKeywordBaseDerived T>
  struct ToComputed<T>
  {
    KRYS_NODISCARD T operator()(const typename T::Specified &value) noexcept
    {
      return krys::SwitchOn(
        value.Value, [](typename T::Keyword keyword) -> T { return keyword; },
        [](const auto &combination) -> T
        {
          typename T::EnumSet result;
          auto add = [&]<ValueId C>(const Maybe<KeywordValueConstant<C>> &keyword)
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
