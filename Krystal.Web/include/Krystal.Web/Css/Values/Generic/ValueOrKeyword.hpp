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
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include <utility>

namespace krys::web::css
{
  /// @brief Wraps a `markable` type and enforces the invariant that it is either created with a non-empty
  /// value or the provided keyword.
  template <typename T, typename K, typename Traits = MarkableTraits<T>>
  struct ValueOrKeyword
  {
    using Base = ValueOrKeyword<T, K, Traits>;
    using Value = T;
    using Keyword = K;

  protected:
    constexpr ValueOrKeyword(Maybe<Value> &&maybeValue) : _value {krys::move(maybeValue)}
    {
    }

    Markable<Value, Traits> _value {};

  public:
    constexpr ValueOrKeyword(Keyword) noexcept
    {
    }

    constexpr ValueOrKeyword(Value &&initialValue) noexcept : _value {krys::move(initialValue)}
    {
    }

    KRYS_NODISCARD constexpr bool IsKeyword() const noexcept
    {
      return !_value;
    }

    KRYS_NODISCARD constexpr bool IsValue() const noexcept
    {
      return !!_value;
    }

    KRYS_NODISCARD constexpr Maybe<Value> TryValue() const noexcept
    {
      return _value;
    }

    template <typename U>
    KRYS_NODISCARD constexpr bool HoldsAlternative() const noexcept
    {
      if constexpr (SameType<U, Keyword>)
      {
        return IsKeyword();
      }
      else if constexpr (SameType<U, Value>)
      {
        return IsValue();
      }
    }

    template <typename... F>
    KRYS_NODISCARD constexpr decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (IsKeyword())
      {
        return visitor(Keyword {});
      }

      return visitor(*_value);
    }

    constexpr bool operator==(const ValueOrKeyword &) const noexcept = default;
  };

  /// @brief A type that derives from `ValueOrKeyword`.
  template <typename T>
  concept ValueOrKeywordDerived = IsBaseOfTemplate<ValueOrKeyword, T>;
}

namespace krys::web::css::traits
{
  /// @brief A `ValueOrKeyword`, or a class derived from one, is handled as its keyword or its value.
  template <ValueOrKeywordDerived T>
  struct Shape<T> : VariantShape
  {
  };

  /// @brief The keyword, or the value.
  template <ValueOrKeywordDerived T>
  struct Parse<T>
  {
    KRYS_NODISCARD Maybe<T> operator()(TokenRange &tokens, PropertyParserState &state,
                                       const NumberParsingOptions &options) noexcept
    {
      if (auto keyword = css::Parse<typename T::Keyword>(tokens, state, options))
      {
        return T {*keyword};
      }
      auto value = css::Parse<typename T::Value>(tokens, state, options);
      return value ? Maybe<T> {T {krys::move(*value)}} : null;
    }
  };
}
