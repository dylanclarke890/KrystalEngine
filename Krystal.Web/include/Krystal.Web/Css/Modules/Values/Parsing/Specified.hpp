#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"

namespace krys::web::css
{
  struct PropertyParserState;
  class TokenRange;
}

namespace krys::web::css::parse_property
{
  /// @brief A property's specified value @p T: a number, or one of several numbers and keywords, tried in the
  /// order @p T lists them.
  /// @note Defined in SpecifiedDefinitions.hpp, and instantiated with each @p T's `SpecifiedType`.
  template <typename T>
  KRYS_NODISCARD Maybe<T> ConsumeSpecified(TokenRange &tokens, PropertyParserState &state) noexcept;

  /// @brief A comma-separated list of them.
  template <typename T>
  KRYS_NODISCARD Maybe<CommaSeparatedList<T>> ConsumeSpecifiedList(TokenRange &tokens,
                                                                   PropertyParserState &state) noexcept;
}
