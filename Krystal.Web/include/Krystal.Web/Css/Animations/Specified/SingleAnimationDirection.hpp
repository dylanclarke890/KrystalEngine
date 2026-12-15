#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <single-animation-direction> = normal | reverse | alternate | alternate-reverse
  /// @see https://drafts.csswg.org/css-animations-1/#typedef-single-animation-direction
  struct SingleAnimationDirection
      : OneOf<keywords::Normal, keywords::Reverse, keywords::Alternate, keywords::AlternateReverse>
  {
    using OneOf::OneOf;
  };
}
