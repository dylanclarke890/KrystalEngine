#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Lists/Specified/CounterDirectives.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  // <'counter-increment'> = [ <counter-name> <integer>? ]+ | none
  // https://drafts.csswg.org/css-lists/#propdef-counter-increment
  struct CounterIncrement
  {
    CounterDirectives Value;

    KRYS_NODISCARD bool operator==(const CounterIncrement &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(CounterIncrement, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::CounterIncrement> : ParseCounters<specified::CounterIncrement, 1>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::CounterIncrement);
