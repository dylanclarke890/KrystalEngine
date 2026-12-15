#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/CounterStyles/Specified/Types/CounterStyleName.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'speak-as'> = auto | bullets | numbers | words | spell-out | <counter-style-name>
  /// @see https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-speak-as
  struct CounterStyleSpeakAs : OneOf<keywords::Auto, keywords::Bullets, keywords::Numbers, keywords::Words,
                                     keywords::SpellOut, CounterStyleName>
  {
    using OneOf::OneOf;
  };
}
