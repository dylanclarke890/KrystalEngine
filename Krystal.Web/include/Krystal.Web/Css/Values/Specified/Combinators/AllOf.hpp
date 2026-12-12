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
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include <cstddef>
#include <utility>

namespace krys::web::css::specified
{
  /// @brief All of @p Ts, in any order: the `&&` of a grammar, such as `legacy && [ left | right | center ]`.
  /// They're kept, and serialised, in the order the grammar gives them.
  // https://drafts.csswg.org/css-values-4/#comb-all
  template <typename... Ts>
  requires(sizeof...(Ts) >= 2uz)
  struct AllOf
  {
    AggregateTuple<Ts...> Parts;

    constexpr AllOf(Ts... parts) noexcept : Parts {krys::move(parts)...}
    {
    }

    /// @brief The part that is a @p T.
    template <SameAsAnyOf<Ts...> T>
    KRYS_NODISCARD constexpr const T &Get() const noexcept
    {
      return get<detail::IndexOfPart<T, Ts...>()>(Parts);
    }

    KRYS_NODISCARD bool operator==(const AllOf &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <typename... Ts>
  struct Shape<specified::AllOf<Ts...>>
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
  struct Parse<specified::AllOf<Ts...>>
  {
    KRYS_NODISCARD Maybe<specified::AllOf<Ts...>> operator()(TokenRange &tokens, PropertyParserState &state,
                                                             const NumberParsingOptions &) noexcept
    {
      auto copy = tokens;
      AggregateTuple<Maybe<Ts>...> parts;
      bool all = krys::apply(
        [&](auto &...part)
        { return parse_property::ConsumeAnyOrder(copy, state, part...) && (part.has_value() && ...); },
        parts);
      if (!all)
      {
        return null;
      }

      tokens = copy;
      return krys::apply([](auto &...part) { return specified::AllOf<Ts...> {krys::move(*part)...}; }, parts);
    }
  };

  template <typename... Ts>
  struct Serialise<specified::AllOf<Ts...>> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}
