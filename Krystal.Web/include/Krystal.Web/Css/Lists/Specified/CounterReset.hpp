#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Lists/Specified/CounterDirectives.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  // <'counter-reset'> = [ <counter-name> <integer>? | <reversed-counter-name> <integer>? ]+ | none
  // https://drafts.csswg.org/css-lists/#propdef-counter-reset
  // FIXME: Support <reversed-counter-name>.
  struct CounterReset
  {
    CounterDirectives Value;

    KRYS_NODISCARD bool operator==(const CounterReset &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(CounterReset, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::CounterReset> : ParseCounters<specified::CounterReset, 0>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::CounterReset);
