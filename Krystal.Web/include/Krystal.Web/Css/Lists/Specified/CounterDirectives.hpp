#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  /// @brief `<counter-name> <integer>?`, the integer filled in with the property's default when left out (1
  /// for `counter-increment`, 0 otherwise).
  struct CounterDirective
  {
    CustomIdentifier Name;
    Integer<> Value;

    KRYS_NODISCARD bool operator==(const CounterDirective &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const CounterDirective &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Name;
    }
    else if constexpr (I == 1)
    {
      return value.Value;
    }
  }

  // none | [ <counter-name> <integer>? ]+
  /// @brief What `counter-reset`, `counter-increment` and `counter-set` take.
  struct CounterDirectives : OneOf<keywords::None, SpaceSeparated<SmallList<CounterDirective, 0>>>
  {
    using OneOf::OneOf;
  };
}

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

  template <>
  struct Serialise<specified::CounterDirective> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::CounterDirective, 2)
