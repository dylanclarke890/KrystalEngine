#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Generic/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::parse_property
{
  /// @brief Consumes one component of `A || B || ...` into the first of @p components that it matches and
  /// that isn't set yet, for a shorthand that interleaves them with other longhands' values.
  /// @return Whether one was consumed.
  template <typename... Ts>
  KRYS_NODISCARD bool ConsumeAnyOrderComponent(TokenRange &tokens, PropertyParserState &state,
                                               Maybe<Ts> &...components) noexcept
  {
    bool consumed = false;
    auto tryComponent = [&]<typename T>(Maybe<T> &component)
    {
      if (consumed || component)
      {
        return;
      }
      if (auto value = Parse<T>(tokens, state))
      {
        component = krys::move(*value);
        consumed = true;
      }
    };
    (tryComponent(components), ...);
    return consumed;
  }

  /// @brief Consumes `A || B || ...` into @p components: each at most once, in any order.
  /// @return Whether any was consumed.
  template <typename... Ts>
  KRYS_NODISCARD bool ConsumeAnyOrder(TokenRange &tokens, PropertyParserState &state,
                                      Maybe<Ts> &...components) noexcept
  {
    bool consumedAny = false;
    while (!tokens.IsAtEnd() && ConsumeAnyOrderComponent(tokens, state, components...))
    {
      consumedAny = true;
    }
    return consumedAny;
  }
}
