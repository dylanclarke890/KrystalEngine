#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSymbol.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AllOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  // <'pad'> = <integer [0,∞]> && <symbol>
  // https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-pad
  struct CounterStylePad : AllOf<Integer<NonNegative>, CounterStyleSymbol>
  {
    using AllOf::AllOf;

    KRYS_NODISCARD const Integer<NonNegative> &MinimumLength() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const CounterStyleSymbol &Symbol() const noexcept
    {
      return Get<1>();
    }
  };
}
