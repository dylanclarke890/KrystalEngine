#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <single-animation-fill-mode> = none | forwards | backwards | both
  /// @see https://drafts.csswg.org/css-animations-1/#typedef-single-animation-fill-mode
  struct SingleAnimationFillMode
      : OneOf<keywords::None, keywords::Forwards, keywords::Backwards, keywords::Both>
  {
    using OneOf::OneOf;
  };
}
