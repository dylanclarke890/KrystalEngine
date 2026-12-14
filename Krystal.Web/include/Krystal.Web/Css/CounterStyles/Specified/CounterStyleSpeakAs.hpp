#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/Types/CounterStyleName.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'speak-as'> = auto | bullets | numbers | words | spell-out | <counter-style-name>
  // https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-speak-as
  struct CounterStyleSpeakAs : OneOf<keywords::Auto, keywords::Bullets, keywords::Numbers, keywords::Words,
                                     keywords::SpellOut, CounterStyleName>
  {
    using OneOf::OneOf;
  };
}
