#pragma once

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"

namespace krys::web::css::specified
{
  struct TouchAction;
}

namespace krys::web::css
{
  struct PropertyParserState;
  class TokenRange;
  class Value;
}

namespace krys::web::css::parse_property
{
  // <'touch-action'> = auto | none | [ pan-x || pan-y || pinch-zoom ] | manipulation
  // https://w3c.github.io/pointerevents/#the-touch-action-css-property
  KRYS_NODISCARD Maybe<css::specified::TouchAction> ConsumeTouchAction(TokenRange &tokens,
                                                                       PropertyParserState &state) noexcept;
}
