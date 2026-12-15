#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include <tuple>
#include <utility>

namespace krys::web::css
{
  struct ParserContext;

  /// @brief Parses the whole of @p string with @p consume, ignoring the whitespace around the value.
  /// @param consume Reads a value from the `TokenRange &` and `PropertyParserState &` it's given, returning
  /// it, or what converts to false if there isn't one.
  /// @return What @p consume returns, or an empty one if it failed or left anything after the value.
  template <typename F>
  KRYS_NODISCARD auto ParseString(CSSOMStringView string, const ParserContext &context, F &&consume) noexcept
  {
    InputStream input {string};
    Tokenizer tokenizer {input};
    std::ignore = tokenizer.PumpTokenizer();
    auto tokens = tokenizer.Tokens();
    tokens.DiscardWhitespace();

    auto state = PropertyParserState {.Context = context};
    auto result = std::forward<F>(consume)(tokens, state);
    tokens.DiscardWhitespace();
    if (!result || !tokens.IsAtEnd())
    {
      return decltype(result) {};
    }
    return result;
  }

  /// @brief Parses the whole of @p string as a @p T, ignoring the whitespace around it.
  /// @return The value, or null if @p string isn't one.
  template <typename T>
  KRYS_NODISCARD Maybe<T> ParseString(CSSOMStringView string, const ParserContext &context) noexcept
  {
    return ParseString(string, context, [](TokenRange &tokens, PropertyParserState &state)
                       { return css::Parse<T>(tokens, state); });
  }
}
