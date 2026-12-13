#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'ruby-overhang'> = auto | none
  // https://www.w3.org/TR/css-ruby-1/#propdef-ruby-overhang
  struct RubyOverhang : OneOf<keywords::Auto, keywords::None>
  {
    using OneOf::OneOf;
  };
}
