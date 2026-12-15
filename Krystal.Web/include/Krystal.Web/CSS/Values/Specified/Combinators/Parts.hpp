#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Web/CSS/Syntax/TokenRange.hpp"
#include "Krystal.Web/CSS/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/OptionalLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"
#include <cstddef>
#include <tuple>
#include <utility>

namespace krys::web::css::specified::detail
{
  /// @brief The index of the first of @p Ts that is @p T.
  template <typename T, typename... Ts>
  consteval size_t IndexOfPart() noexcept
  {
    constexpr bool matches[] = {SameType<T, Ts>...};
    for (size_t i = 0; i < sizeof...(Ts); ++i)
    {
      if (matches[i])
      {
        return i;
      }
    }
    return sizeof...(Ts);
  }

  namespace detail
  {
    template <typename T>
    struct AnyOrderSlotOf
    {
      using Type = Maybe<T>;
    };

    template <OptionalLike T>
    struct AnyOrderSlotOf<T>
    {
      using Type = Maybe<OptionalValueType<T>>;
    };
  }

  /// @brief Where a part @p T is parsed to when the parts come in any order: a `Maybe` of what it holds if
  /// it's optional-like (a `?` in the grammar, which can be missing, such as a `Maybe` or a `Markable`), or
  /// else a `Maybe` of it, set once it's found.
  template <typename T>
  using AnyOrderSlot = typename detail::AnyOrderSlotOf<T>::Type;

  /// @brief The value of the slot @p slot that a part was parsed to.
  template <typename T>
  KRYS_NODISCARD constexpr T TakeFromSlot(AnyOrderSlot<T> &slot) noexcept
  {
    if constexpr (SameType<T, AnyOrderSlot<T>>)
    {
      return krys::move(slot);
    }
    else if constexpr (OptionalLike<T>)
    {
      return slot ? T {krys::move(*slot)} : T {};
    }
    else
    {
      return krys::move(*slot);
    }
  }

  /// @brief The tuple shape of a combinator @p T, whose parts are its `Parts`.
  template <typename T>
  struct PartsShape
  {
    constexpr static auto Kind = ShapeKind::Tuple;
    constexpr static size_t Size =
      std::tuple_size_v<remove_cvref_t<decltype(std::declval<const T &>().Parts)>>;

    template <size_t I, typename U>
    KRYS_NODISCARD constexpr static const auto &Get(const U &value) noexcept
    {
      return get<I>(value.Parts);
    }
  };
}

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
