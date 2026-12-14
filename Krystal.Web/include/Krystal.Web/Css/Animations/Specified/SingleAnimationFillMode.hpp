#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <single-animation-fill-mode> = none | forwards | backwards | both
  // https://drafts.csswg.org/css-animations-1/#typedef-single-animation-fill-mode
  struct SingleAnimationFillMode
      : OneOf<keywords::None, keywords::Forwards, keywords::Backwards, keywords::Both>
  {
    using OneOf::OneOf;
  };
}
