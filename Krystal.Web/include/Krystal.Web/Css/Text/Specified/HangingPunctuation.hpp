#pragma once

#include "Krystal.Web/Css/Text/Specified/Types/HangingPunctuationKeywords.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'hanging-punctuation'> = none | [ first || [ force-end | allow-end ] || last ]
  // https://drafts.csswg.org/css-text-4/#propdef-hanging-punctuation
  struct HangingPunctuation : OneOf<keywords::None, HangingPunctuationKeywords>
  {
    using OneOf::OneOf;
  };
}
