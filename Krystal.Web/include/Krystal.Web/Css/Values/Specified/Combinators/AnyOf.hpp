#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/AggregateTuple.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Utils/Apply.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Parsing/AnyOrder.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Parts.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include <cstddef>
#include <utility>

namespace krys::web::css::specified
{
  /// @brief One or more of @p Ts, each at most once, in any order: the `||` of a grammar, such as
  /// `<line-width> || <line-style> || <color>`. Those given are serialised in the order the grammar gives
  /// them. A value made of it is a strong type derived from it:
  /// `struct X : AnyOf<...> { using AnyOf::AnyOf; };`.
  // https://drafts.csswg.org/css-values-4/#comb-any
  template <typename... Ts>
  struct AnyOf
  {
    static_assert(sizeof...(Ts) >= 2uz, "An AnyOf has at least two parts.");

    /// @brief Each part, if it was given: as a `Markable` when it has an empty value of its own.
    AggregateTuple<CompactMaybe<Ts>...> Parts;

    constexpr AnyOf(CompactMaybe<Ts>... parts) noexcept : Parts {krys::move(parts)...}
    {
    }

    /// @brief The part that is a @p T, if it was given.
    template <SameAsAnyOf<Ts...> T>
    KRYS_NODISCARD constexpr const CompactMaybe<T> &Get() const noexcept
    {
      return get<detail::IndexOfPart<T, Ts...>()>(Parts);
    }

    /// @brief Part @p I, if it was given.
    template <size_t I>
    KRYS_NODISCARD constexpr const auto &Get() const noexcept
    {
      return get<I>(Parts);
    }

    KRYS_NODISCARD bool operator==(const AnyOf &) const noexcept = default;
  };

  namespace detail
  {
    /// @brief Parses a @p T derived from `AnyOf<Ts...>` (@p TBase).
    template <typename T, typename TBase>
    struct ParseAnyOf;

    template <typename T, typename... Ts>
    struct ParseAnyOf<T, AnyOf<Ts...>>
    {
      KRYS_NODISCARD Maybe<T> operator()(TokenRange &tokens, PropertyParserState &state,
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
        return krys::apply([](auto &...part) { return T {krys::move(part)...}; }, parts);
      }
    };
  }
}

namespace krys::web::css::traits
{
  template <typename T>
  requires DerivedFromSpecializationOf<T, specified::AnyOf>
  struct Shape<T> : specified::detail::PartsShape<T>
  {
  };

  template <typename T>
  requires DerivedFromSpecializationOf<T, specified::AnyOf>
  struct Parse<T> : specified::detail::ParseAnyOf<T, SpecializationBase<T, specified::AnyOf>>
  {
  };

  /// @brief The parts given, in the order of the grammar.
  template <typename T>
  requires TupleLike<T> && DerivedFromSpecializationOf<T, specified::AnyOf>
  struct Serialise<T> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}
