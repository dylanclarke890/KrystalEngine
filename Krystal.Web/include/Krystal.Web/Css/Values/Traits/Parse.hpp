#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Generic/SeparatedList.hpp"

namespace krys::web::css
{
  struct PropertyParserState;
  class TokenRange;

  namespace traits
  {
    /// @brief Parses a @p T. It gives null, and leaves the tokens as they were, if they don't start with one:
    ///
    /// template <>
    /// struct traits::Parse<T>
    /// {
    ///   Maybe<T> operator()(TokenRange &, PropertyParserState &, const NumberParsingOptions &,
    ///                       const AllowedSymbols &) noexcept;
    /// };
    template <typename T>
    struct Parse;
  }

  /// @brief A property's specified value @p T: a number, or one of several numbers and keywords, tried in the
  /// order @p T lists them.
  /// @note Defined in ParseDefinitions.hpp, and instantiated with each @p T's `SpecifiedType`.
  template <typename T>
  KRYS_NODISCARD Maybe<T> Parse(TokenRange &tokens, PropertyParserState &state) noexcept;

  /// @brief A comma-separated list of them.
  template <typename T>
  KRYS_NODISCARD Maybe<CommaSeparatedList<T>> ParseList(TokenRange &tokens,
                                                        PropertyParserState &state) noexcept;
}
