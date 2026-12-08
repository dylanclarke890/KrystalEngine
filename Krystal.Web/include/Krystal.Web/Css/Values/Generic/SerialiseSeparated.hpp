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

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Values/Generic/RangeLike.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueSeparator.hpp"
#include <utility>

namespace krys::web::css
{
  /// @brief Serialises the parts or items of a value with @p TSeparator between them. A type whose grammar
  /// says what's between its members derives its trait from it:
  ///
  /// template <>
  /// struct traits::Serialise<specified::X> : SerialiseSeparated<ValueSeparator::Space>
  /// {
  /// };
  ///
  /// `Separated` does it for containers, which don't have a separator of their own.
  template <ValueSeparator TSeparator>
  struct SerialiseSeparated
  {
    template <typename T, typename... TContext>
    void operator()(StringBuilder &builder, const T &value, TContext &&...context) noexcept
    {
      if constexpr (RangeLike<T>)
      {
        SerialiseOnRangeLike(builder, value, ToCssText(TSeparator), std::forward<TContext>(context)...);
      }
      else
      {
        SerialiseOnTupleLike(builder, value, ToCssText(TSeparator), std::forward<TContext>(context)...);
      }
    }
  };

  /// @brief As `SerialiseSeparated`, for two or four parts, without those that repeat the others.
  /// `Coalescing` does it for containers.
  template <ValueSeparator TSeparator>
  struct SerialiseCoalescing
  {
    template <typename T, typename... TContext>
    void operator()(StringBuilder &builder, const T &value, TContext &&...context) noexcept
    {
      static_assert(std::tuple_size_v<T> == 2uz || std::tuple_size_v<T> == 4uz);
      SerialiseOnTupleLikeCoalescing(builder, value, ToCssText(TSeparator),
                                     std::forward<TContext>(context)...);
    }
  };
}
