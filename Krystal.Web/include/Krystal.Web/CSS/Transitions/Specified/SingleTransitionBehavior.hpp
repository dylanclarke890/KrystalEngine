#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <transition-behavior-value> = normal | allow-discrete
  /// @see https://drafts.csswg.org/css-transitions-2/#typedef-transition-behavior-value
  /// @brief An item of `transition-behavior`.
  struct SingleTransitionBehavior : OneOf<keywords::Normal, keywords::AllowDiscrete>
  {
    using OneOf::OneOf;
  };
}
