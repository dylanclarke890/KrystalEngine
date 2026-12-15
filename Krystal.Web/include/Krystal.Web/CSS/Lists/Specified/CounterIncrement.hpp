#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Lists/Specified/Internals/CounterDirectivesParsing.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'counter-increment'> = [ <counter-name> <integer>? ]+ | none
  /// @see https://drafts.csswg.org/css-lists-3/#propdef-counter-increment
  struct CounterIncrement
  {
    CounterDirectives Value;

    KRYS_NODISCARD bool operator==(const CounterIncrement &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<specified::CounterIncrement> : TupleShape<&specified::CounterIncrement::Value>
  {
  };

  template <>
  struct Parse<specified::CounterIncrement> : ParseCounters<specified::CounterIncrement, 1>
  {
  };
}
