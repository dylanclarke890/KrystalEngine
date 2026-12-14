#pragma once

#include "Krystal.Web/Css/Animations/Specified/Types/KeyframesName.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <single-animation-name> = none | <keyframes-name>
  // https://drafts.csswg.org/css-animations-1/#propdef-animation-name
  struct SingleAnimationName : OneOf<keywords::None, KeyframesName>
  {
    using OneOf::OneOf;
  };
}
