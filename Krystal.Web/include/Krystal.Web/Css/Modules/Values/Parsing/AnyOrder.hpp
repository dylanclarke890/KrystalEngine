#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"

namespace krys::web::css::parse_property
{
  namespace detail
  {
    /// @brief The consumer of a component of a `||` or `&&` combination: a variant's alternatives, or the
    /// type.
    template <typename T>
    struct AnyOrderComponentConsumer
    {
      using Type = MetaConsumer<T>;
    };

    template <typename... Ts>
    struct AnyOrderComponentConsumer<Variant<Ts...>>
    {
      using Type = MetaConsumer<Ts...>;
    };
  }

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
      if (auto value = detail::AnyOrderComponentConsumer<T>::Type::Consume(tokens, state))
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
