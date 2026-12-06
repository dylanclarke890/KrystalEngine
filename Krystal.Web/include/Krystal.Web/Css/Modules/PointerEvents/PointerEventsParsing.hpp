#pragma once

#include "Krystal.Core/Memory/RefPtr.hpp"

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
  KRYS_NODISCARD RefPtr<Value> ConsumeTouchAction(TokenRange &tokens, PropertyParserState &state) noexcept;
}
