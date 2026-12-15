#pragma once

#include "Krystal.Web/CSS/PointerEvents/Specified/Types/TouchActionKeywords.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'touch-action'> = auto | none | [ [ pan-x | pan-left | pan-right ] || [ pan-y | pan-up | pan-down ] ] | manipulation
  /// @see https://w3c.github.io/pointerevents/#the-touch-action-css-property
  // FIXME: Take `pan-left`, `pan-right`, `pan-up` and `pan-down`.
  struct TouchAction : OneOf<keywords::Auto, keywords::None, keywords::Manipulation, TouchActionKeywords>
  {
    using OneOf::OneOf;
  };
}
