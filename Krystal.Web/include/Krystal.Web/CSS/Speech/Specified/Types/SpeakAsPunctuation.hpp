#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // [ literal-punctuation | no-punctuation ]
  struct SpeakAsPunctuation : OneOf<keywords::LiteralPunctuation, keywords::NoPunctuation>
  {
    using OneOf::OneOf;
  };
}
