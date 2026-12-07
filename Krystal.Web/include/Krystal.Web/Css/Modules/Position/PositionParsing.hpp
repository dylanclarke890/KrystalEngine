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
  // <'top'> = auto | <length-percentage>, and anchor() and anchor-size() in its calculations.
  // https://drafts.csswg.org/css-position-3/#propdef-top
  KRYS_NODISCARD RefPtr<Value> ConsumeInsetEdge(TokenRange &tokens, PropertyParserState &state) noexcept;
}
