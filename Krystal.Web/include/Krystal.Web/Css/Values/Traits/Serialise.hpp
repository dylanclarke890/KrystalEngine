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
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include <utility>

namespace krys::web::css
{
  namespace traits
  {
    /// @brief Appends a value's CSS text. Types that aren't built from others specialise it:
    ///
    /// template <>
    /// struct traits::Serialise<T>
    /// {
    ///   void operator()(StringBuilder &, const T &) noexcept;
    /// };
    ///
    /// A computed type that needs the style it's from takes a `const RenderStyle &` after the value.
    template <typename T>
    struct Serialise;
  }

  struct SerialiseInvoker
  {
    /// @param context What @p value or the values in it may need, such as the `RenderStyle` of a computed
    /// value. Types whose trait doesn't take it are serialised without it.
    template <typename T, typename... TContext>
    void operator()(StringBuilder &builder, const T &value, TContext &&...context) const noexcept
    {
      if constexpr (requires { traits::Serialise<T> {}(builder, value, std::forward<TContext>(context)...); })
      {
        traits::Serialise<T> {}(builder, value, std::forward<TContext>(context)...);
      }
      else
      {
        traits::Serialise<T> {}(builder, value);
      }
    }

    template <typename CSSType, typename... Rest>
    requires(!SameType<CSSType, StringBuilder>)
    KRYS_NODISCARD CSSOMString operator()(const CSSType &value, Rest &&...rest) const noexcept
    {
      StringBuilder builder;
      this->operator()(builder, value, std::forward<Rest>(rest)...);
      return krys::move(builder).ToString();
    }
  };

  constexpr SerialiseInvoker Serialise {};
}
