#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/CounterStyles/Specified/Types/CounterStyleSymbol.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/Sequence.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'negative'> = <symbol> <symbol>?
  /// @see https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-negative
  struct CounterStyleNegative : Sequence<CounterStyleSymbol, Maybe<CounterStyleSymbol>>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD const CounterStyleSymbol &Prefix() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Maybe<CounterStyleSymbol> &Suffix() const noexcept
    {
      return Get<1>();
    }
  };
}
