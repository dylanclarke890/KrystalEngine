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
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include <cstddef>
#include <type_traits>
#include <utility>

namespace krys::web::css
{
  /// @brief The function @p C with its parameters. A function with a grammar of its own is a strong type
  /// derived from it, `struct X : FunctionNotation<...> {};`, which is parsed and serialised as it is.
  template <KeywordId C, typename T>
  struct FunctionNotation
  {
    constexpr static auto Name = C;

    T Parameters;

    // Forward * and -> to the parameters for convenience.
    KRYS_NODISCARD constexpr const T &operator*() const noexcept
    {
      return Parameters;
    }

    KRYS_NODISCARD constexpr T &operator*() noexcept
    {
      return Parameters;
    }

    KRYS_NODISCARD constexpr const T *operator->() const noexcept
    {
      return &Parameters;
    }

    KRYS_NODISCARD constexpr T *operator->() noexcept
    {
      return &Parameters;
    }

    KRYS_NODISCARD constexpr operator const T &() const noexcept
    {
      return Parameters;
    }

    KRYS_NODISCARD constexpr operator T &() noexcept
    {
      return Parameters;
    }

    constexpr bool operator==(const FunctionNotation<C, T> &) const noexcept = default;
  };

  template <size_t, KeywordId C, typename T>
  KRYS_NODISCARD constexpr const auto &get(const FunctionNotation<C, T> &function) noexcept
  {
    return function.Parameters;
  }

  template <KeywordId C, typename T>
  constexpr inline bool TreatAsTupleLike<FunctionNotation<C, T>> = true;

  namespace detail
  {
    template <KeywordId C, typename T>
    FunctionNotation<C, T> FunctionNotationBaseOf(const FunctionNotation<C, T> &);
  }

  /// @brief A `FunctionNotation`, or a type derived from one.
  template <typename T>
  concept FunctionNotationOrDerived = requires(const T &value) { detail::FunctionNotationBaseOf(value); };

  /// @brief The `FunctionNotation` that @p T is, or derives from.
  template <FunctionNotationOrDerived T>
  using FunctionNotationBase = decltype(detail::FunctionNotationBaseOf(std::declval<const T &>()));

  /// @brief A strong type derived from a `FunctionNotation`.
  template <typename T>
  concept DerivedFromFunctionNotation = FunctionNotationOrDerived<T> && !SameType<T, FunctionNotationBase<T>>;
}

namespace krys::web::css::traits
{
  template <KeywordId C, typename T>
  struct Parse<FunctionNotation<C, T>>
  {
    KRYS_NODISCARD Maybe<FunctionNotation<C, T>> operator()(TokenRange &tokens, PropertyParserState &state,
                                                            const NumberParsingOptions &options) noexcept
    {
      if (tokens.Peek().FunctionId() != C)
      {
        return null;
      }

      auto rangeCopy = tokens;
      auto args = parse_property::ConsumeFunction(rangeCopy);
      auto parameters = css::Parse<T>(args, state, options);
      if (!parameters || !args.IsAtEnd())
      {
        return null;
      }

      tokens = rangeCopy;
      return FunctionNotation<C, T> {krys::move(*parameters)};
    }
  };

  template <KeywordId C, typename T>
  struct Serialise<FunctionNotation<C, T>>
  {
    template <typename... TContext>
    void operator()(StringBuilder &builder, const FunctionNotation<C, T> &value,
                    TContext &&...context) noexcept
    {
      builder.Append(ToString(C), u8'(');
      css::Serialise(builder, value.Parameters, std::forward<TContext>(context)...);
      builder.Append(u8')');
    }
  };
}

namespace krys::web::css::traits
{
  template <DerivedFromFunctionNotation T>
  struct Shape<T> : SingleValueTuple<&FunctionNotationBase<T>::Parameters>
  {
  };

  /// @brief As the function it derives from.
  template <DerivedFromFunctionNotation T>
  struct Parse<T>
  {
    KRYS_NODISCARD Maybe<T> operator()(TokenRange &tokens, PropertyParserState &state,
                                       const NumberParsingOptions &options) noexcept
    {
      auto function = css::Parse<FunctionNotationBase<T>>(tokens, state, options);
      return function ? Maybe<T> {T {krys::move(*function)}} : null;
    }
  };

  /// @brief As the function it derives from.
  template <typename T>
  requires TupleLike<T> && DerivedFromFunctionNotation<T>
  struct Serialise<T> : Serialise<FunctionNotationBase<T>>
  {
  };
}

namespace std
{
  template <krys::web::css::KeywordId C, typename T>
  class tuple_size<krys::web::css::FunctionNotation<C, T>> : public std::integral_constant<size_t, 1>
  {
  };

  template <size_t I, krys::web::css::KeywordId C, typename T>
  class tuple_element<I, krys::web::css::FunctionNotation<C, T>>
  {
  public:
    using type = T;
  };
}
