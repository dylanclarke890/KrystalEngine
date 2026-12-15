#pragma once

#include "Krystal.Web/Css/Speech/Specified/Types/SpeakAsPunctuation.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief `spell-out || digits || [ literal-punctuation | no-punctuation ]`.
  struct SpeakAsKeywords : AnyOf<keywords::SpellOut, keywords::Digits, SpeakAsPunctuation>
  {
    using AnyOf::AnyOf;
  };
}
