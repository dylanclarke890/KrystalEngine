#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'text-justify'> = auto | none | inter-word | inter-character | distribute
  // https://www.w3.org/TR/css-text-3/#text-justify
  struct TextJustify : OneOf<keywords::Auto, keywords::None, keywords::InterWord, keywords::InterCharacter,
                             keywords::Distribute>
  {
    using OneOf::OneOf;
  };
}
