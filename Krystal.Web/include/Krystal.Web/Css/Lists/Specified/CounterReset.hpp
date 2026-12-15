#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Lists/Specified/Internals/CounterDirectivesParsing.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'counter-reset'> = [ <counter-name> <integer>? | <reversed-counter-name> <integer>? ]+ | none
  /// @see https://drafts.csswg.org/css-lists-3/#propdef-counter-reset
  // FIXME: Support <reversed-counter-name>.
  struct CounterReset
  {
    CounterDirectives Value;

    KRYS_NODISCARD bool operator==(const CounterReset &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<specified::CounterReset> : TupleShape<&specified::CounterReset::Value>
  {
  };

  template <>
  struct Parse<specified::CounterReset> : ParseCounters<specified::CounterReset, 0>
  {
  };
}
