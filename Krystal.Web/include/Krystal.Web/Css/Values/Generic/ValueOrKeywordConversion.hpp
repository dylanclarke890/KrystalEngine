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

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Generic/ListOrDefault.hpp"
#include "Krystal.Web/Css/Values/Generic/ListOrNone.hpp"
#include "Krystal.Web/Css/Values/Generic/ValueOrKeyword.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/ToComputed.hpp"

/// @file
/// @brief The conversions of types derived from `ValueOrKeyword` and the like.

namespace krys::web::css::traits
{
  template <ValueOrKeywordDerived T>
  struct ToComputed<T>
  {
    KRYS_NODISCARD T operator()(const typename T::Specified &value, const StyleBuilderState &state) noexcept
    {
      return krys::SwitchOn(
        value, [](typename T::Keyword keyword) -> T { return keyword; },
        [&](const auto &other) -> T
        {
          if constexpr (requires { typename T::Value::CSS; })
          {
            return css::ToComputed<typename T::Value>(typename T::Value::CSS {other}, state);
          }
          else
          {
            return css::ToComputed<typename T::Value>(other, state);
          }
        });
    }
  };

  template <ListOrNoneDerived T>
  struct ToComputed<T>
  {
    template <typename TValue>
    KRYS_NODISCARD T operator()(const CommaSeparated<SmallList<TValue, 0>> &value,
                                StyleBuilderState &state) noexcept
    {
      // An item is a OneOf, or a wrapper of a variant in its `Value`.
      const auto &first = [&]() -> const auto &
      {
        if constexpr (requires { value[0].Value; })
        {
          return value[0].Value;
        }
        else
        {
          return value[0];
        }
      };
      if (value.size() == 1uz && krys::HoldsAlternative<keywords::None>(first()))
      {
        return keywords::None {};
      }
      return css::ToComputed<typename T::List>(value, state);
    }
  };

  template <ListOrDefaultDerived T>
  struct ToComputed<T>
  {
    template <typename TValue>
    KRYS_NODISCARD T operator()(const CommaSeparated<SmallList<TValue, 0>> &value,
                                StyleBuilderState &state) noexcept
    {
      return css::ToComputed<typename T::List>(value, state);
    }
  };
}
