#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Lists/Specified/Internals/CounterDirectivesParsing.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'counter-set'> = [ <counter-name> <integer>? ]+ | none
  /// @see https://drafts.csswg.org/css-lists-3/#propdef-counter-set
  struct CounterSet
  {
    CounterDirectives Value;

    KRYS_NODISCARD bool operator==(const CounterSet &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<specified::CounterSet> : TupleShape<&specified::CounterSet::Value>
  {
  };

  template <>
  struct Parse<specified::CounterSet> : ParseCounters<specified::CounterSet, 0>
  {
  };
}
