#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // [ literal-punctuation | no-punctuation ]
  struct SpeakAsPunctuation : OneOf<keywords::LiteralPunctuation, keywords::NoPunctuation>
  {
    using OneOf::OneOf;
  };
}
