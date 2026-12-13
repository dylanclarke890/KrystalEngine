#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'ruby-position'> = over | under | inter-character
  // https://drafts.csswg.org/css-ruby-1/#rubypos
  struct RubyPosition : OneOf<keywords::Over, keywords::Under, keywords::InterCharacter>
  {
    using OneOf::OneOf;
  };
}
