#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/AggregateTuple.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Utils/Apply.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Parsing/AnyOrder.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Parts.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include <cstddef>
#include <utility>

namespace krys::web::css::specified
{
  /// @brief One or more of @p Ts, each at most once, in any order: the `||` of a grammar, such as
  /// `<line-width> || <line-style> || <color>`. Those given are serialised in the order the grammar gives
  /// them.
  // https://drafts.csswg.org/css-values-4/#comb-any
  template <typename... Ts>
  requires(sizeof...(Ts) >= 2uz)
  struct AnyOf
  {
    AggregateTuple<Maybe<Ts>...> Parts;

    constexpr AnyOf(Maybe<Ts>... parts) noexcept : Parts {krys::move(parts)...}
    {
    }

    /// @brief The part that is a @p T, if it was given.
    template <SameAsAnyOf<Ts...> T>
    KRYS_NODISCARD constexpr const Maybe<T> &Get() const noexcept
    {
      return get<detail::IndexOfPart<T, Ts...>()>(Parts);
    }

    KRYS_NODISCARD bool operator==(const AnyOf &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <typename... Ts>
  struct Shape<specified::AnyOf<Ts...>>
  {
    constexpr static auto Kind = ShapeKind::Tuple;
    constexpr static size_t Size = sizeof...(Ts);

    template <size_t I, typename T>
    KRYS_NODISCARD constexpr static const auto &Get(const T &value) noexcept
    {
      return get<I>(value.Parts);
    }
  };

  template <typename... Ts>
  struct Parse<specified::AnyOf<Ts...>>
  {
    KRYS_NODISCARD Maybe<specified::AnyOf<Ts...>> operator()(TokenRange &tokens, PropertyParserState &state,
                                                             const NumberParsingOptions &) noexcept
    {
      auto copy = tokens;
      AggregateTuple<Maybe<Ts>...> parts;
      if (!krys::apply([&](auto &...part) { return parse_property::ConsumeAnyOrder(copy, state, part...); },
                       parts))
      {
        return null;
      }

      tokens = copy;
      return krys::apply([](auto &...part) { return specified::AnyOf<Ts...> {krys::move(part)...}; }, parts);
    }
  };

  /// @brief The parts given, in the order of the grammar.
  template <typename... Ts>
  struct Serialise<specified::AnyOf<Ts...>> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}
