#pragma once

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"

namespace krys::web::css::specified
{
  struct SpeakAs;
}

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
  KRYS_NODISCARD Maybe<css::specified::SpeakAs> ConsumeSpeakAs(TokenRange &tokens,
                                                               PropertyParserState &state) noexcept;
}
