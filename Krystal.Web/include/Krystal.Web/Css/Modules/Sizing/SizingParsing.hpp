#pragma once

#include "Krystal.Core/Memory/RefPtr.hpp"

namespace krys::web::css
{
  struct PropertyParserState;
  class TokenRange;
  class Value;

  namespace parse_property
  {
    // <'aspect-ratio'> = auto || <ratio>
    // https://drafts.csswg.org/css-sizing-4/#aspect-ratio
    KRYS_NODISCARD RefPtr<Value> ConsumeAspectRatio(TokenRange &tokens, PropertyParserState &state) noexcept;
  }
}
