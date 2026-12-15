#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/Types/CounterStyleSymbol.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AllOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @brief Serialised weight first.
  /// @grammar <integer [0,∞]> && <symbol>
  /// @see https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-additive-symbols
  struct AdditiveSymbol : AllOf<Integer<NonNegative>, CounterStyleSymbol>
  {
    using AllOf::AllOf;

    KRYS_NODISCARD const Integer<NonNegative> &Weight() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const CounterStyleSymbol &Symbol() const noexcept
    {
      return Get<1>();
    }
  };
}
