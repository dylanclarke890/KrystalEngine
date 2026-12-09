#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Lists/Specified/CounterDirectives.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  // <'counter-set'> = [ <counter-name> <integer>? ]+ | none
  // https://drafts.csswg.org/css-lists/#propdef-counter-set
  struct CounterSet
  {
    CounterDirectives Value;

    KRYS_NODISCARD bool operator==(const CounterSet &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(CounterSet, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::CounterSet> : ParseCounters<specified::CounterSet, 0>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::CounterSet);
