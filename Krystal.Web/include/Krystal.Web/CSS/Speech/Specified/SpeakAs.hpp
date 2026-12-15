#pragma once

#include "Krystal.Web/CSS/Speech/Specified/Types/SpeakAsKeywords.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'speak-as'> = normal | spell-out || digits || [ literal-punctuation | no-punctuation ]
  /// @see https://drafts.csswg.org/css-speech-1/#propdef-speak-as
  // FIXME: Support css-speech-1's other properties: speak, pause, rest, cue (each with its -before and
  // -after longhands) and voice-family, voice-rate, voice-pitch, voice-range, voice-stress, voice-volume,
  // voice-balance and voice-duration.
  struct SpeakAs : OneOf<keywords::Normal, SpeakAsKeywords>
  {
    using OneOf::OneOf;
  };
}
