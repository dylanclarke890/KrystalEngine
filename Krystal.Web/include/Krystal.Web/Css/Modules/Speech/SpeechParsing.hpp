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
  // <'speak-as'> = normal | [ spell-out || digits || [ literal-punctuation | no-punctuation ] ]
  // https://drafts.csswg.org/css-speech-1/#speaking-props-speak-as
  KRYS_NODISCARD RefPtr<Value> ConsumeSpeakAs(TokenRange &tokens, PropertyParserState &state) noexcept;
}
