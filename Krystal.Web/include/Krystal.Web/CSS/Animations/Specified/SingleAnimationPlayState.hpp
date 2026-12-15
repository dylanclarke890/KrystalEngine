#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <single-animation-play-state> = running | paused
  /// @see https://drafts.csswg.org/css-animations-1/#typedef-single-animation-play-state
  struct SingleAnimationPlayState : OneOf<keywords::Running, keywords::Paused>
  {
    using OneOf::OneOf;
  };
}
