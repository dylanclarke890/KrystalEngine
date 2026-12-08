#pragma once

#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css::parse_property
{
  /// @brief Consumes `[ T | Ts... ]{1,2}` into @p Container (a pair or a size): a left-out second value is
  /// the first.
  template <typename Container, typename T, typename... Ts>
  KRYS_NODISCARD Maybe<Container> ConsumeOneOrTwo(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    auto first = ConsumeSpecified<T, Ts...>(tokens, state);
    if (!first)
    {
      return null;
    }
    auto second = ConsumeSpecified<T, Ts...>(tokens, state);
    if (!second)
    {
      return Container {*first, *first};
    }
    return Container {krys::move(*first), krys::move(*second)};
  }
}
