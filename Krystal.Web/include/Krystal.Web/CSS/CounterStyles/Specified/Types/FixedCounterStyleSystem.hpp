#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar fixed <integer>?
  /// @see https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-system
  struct FixedCounterStyleSystem : Sequence<keywords::Fixed, Maybe<Integer<>>>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD const keywords::Fixed &Fixed() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Maybe<Integer<>> &FirstSymbolValue() const noexcept
    {
      return Get<1>();
    }
  };
}
