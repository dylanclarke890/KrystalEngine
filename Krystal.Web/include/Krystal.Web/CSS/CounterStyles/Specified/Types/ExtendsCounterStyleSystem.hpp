#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/CounterStyles/Specified/Types/CounterStyleName.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/Sequence.hpp"

namespace krys::web::css::specified
{
  /// @grammar extends <counter-style-name>
  /// @see https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-system
  struct ExtendsCounterStyleSystem : Sequence<keywords::Extends, CounterStyleName>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD const keywords::Extends &Extends() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const CounterStyleName &Name() const noexcept
    {
      return Get<1>();
    }
  };
}
