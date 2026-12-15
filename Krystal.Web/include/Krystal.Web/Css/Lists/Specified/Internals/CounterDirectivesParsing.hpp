#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Lists/Specified/Types/CounterDirectives.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::detail
{
  /// @param defaultValue The value of a counter that doesn't have one.
  KRYS_NODISCARD Maybe<specified::CounterDirectives>
    ParseCounterDirectives(TokenRange &tokens, PropertyParserState &state, int defaultValue) noexcept;
}

namespace krys::web::css::traits
{
  /// @brief Parses a @p T that wraps `CounterDirectives`, where a counter without a value has @p TDefault.
  template <typename T, int TDefault>
  struct ParseCounters
  {
    KRYS_NODISCARD Maybe<T> operator()(TokenRange &tokens, PropertyParserState &state,
                                       const NumberParsingOptions &) noexcept
    {
      auto directives = detail::ParseCounterDirectives(tokens, state, TDefault);
      return directives ? Maybe<T> {T {krys::move(*directives)}} : null;
    }
  };
}
