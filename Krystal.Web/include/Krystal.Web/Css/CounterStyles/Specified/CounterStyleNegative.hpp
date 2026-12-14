#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSymbol.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  // <'negative'> = <symbol> <symbol>?
  // https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-negative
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
