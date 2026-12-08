/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Syntax/Token.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Parsing/List.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsingOptions.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/String.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/AllowedSymbols.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css
{
  template <ValueId Id>
  struct traits::Parse<KeywordValueConstant<Id>>
  {
    KRYS_NODISCARD Maybe<KeywordValueConstant<Id>> operator()(TokenRange &tokens, PropertyParserState &,
                                                              const NumberParsingOptions &,
                                                              const AllowedSymbols &) noexcept
    {
      if (tokens.Peek().Type() != TokenType::Ident || tokens.Peek().ValueId() != Id)
      {
        return null;
      }

      tokens.DiscardIncludingWhitespace();
      return KeywordValueConstant<Id> {};
    }
  };

  template <>
  struct traits::Parse<CSSOMStringAtom>
  {
    KRYS_NODISCARD Maybe<CSSOMStringAtom> operator()(TokenRange &tokens, PropertyParserState &,
                                                     const NumberParsingOptions &,
                                                     const AllowedSymbols &) noexcept
    {
      auto string = parse_property::ConsumeString(tokens);
      return string ? Maybe<CSSOMStringAtom> {CSSOMStringAtom {*string}} : null;
    }
  };

  namespace detail
  {
    /// @brief The first of @p Ts that the tokens start with, as the variant @p TResult.
    template <typename TResult, typename... Ts>
    struct ParseFirstOf
    {
      KRYS_NODISCARD Maybe<TResult> operator()(TokenRange &tokens, PropertyParserState &state,
                                               const NumberParsingOptions &options,
                                               const AllowedSymbols &symbols) noexcept
      {
        Maybe<TResult> result;
        auto tryConsume = [&]<typename T>(std::type_identity<T>)
        {
          if (auto value = traits::Parse<T> {}(tokens, state, options, symbols))
          {
            result = TResult {krys::move(*value)};
          }
          return result.has_value();
        };
        (void)(tryConsume(std::type_identity<Ts> {}) || ...);
        return result;
      }
    };
  }

  template <typename... Ts>
  struct traits::Parse<Variant<Ts...>> : detail::ParseFirstOf<Variant<Ts...>, Ts...>
  {
  };

  template <typename... Ts>
  struct traits::Parse<specified::NumericVariant<Ts...>>
      : detail::ParseFirstOf<specified::NumericVariant<Ts...>, Ts...>
  {
  };

  template <typename T>
  Maybe<T> Parse(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    return traits::Parse<T> {}(tokens, state, {}, {});
  }

  /// @brief As above, with @p options for its numbers, and the keywords that a relative colour allows in
  /// them.
  template <typename T>
  KRYS_NODISCARD Maybe<T> Parse(TokenRange &tokens, PropertyParserState &state,
                                const NumberParsingOptions &options,
                                const AllowedSymbols &symbols = {}) noexcept
  {
    return traits::Parse<T> {}(tokens, state, options, symbols);
  }

  /// @brief One of several types, tried in order.
  template <typename T, typename U, typename... Ts>
  KRYS_NODISCARD Maybe<Variant<T, U, Ts...>> Parse(TokenRange &tokens, PropertyParserState &state,
                                                   const NumberParsingOptions &options = {},
                                                   const AllowedSymbols &symbols = {}) noexcept
  {
    return traits::Parse<Variant<T, U, Ts...>> {}(tokens, state, options, symbols);
  }

  template <typename T>
  Maybe<CommaSeparatedList<T>> ParseList(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    return parse_property::ConsumeCommaSeparatedList(tokens, [&](TokenRange &range)
                                                     { return Parse<T>(range, state); });
  }
}
