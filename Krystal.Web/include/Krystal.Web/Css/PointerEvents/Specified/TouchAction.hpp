#pragma once

#include "Krystal.Web/Css/PointerEvents/Specified/Types/TouchActionKeywords.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'touch-action'> = auto | none | [ [ pan-x | pan-left | pan-right ] || [ pan-y | pan-up | pan-down ] ] |
  //                    manipulation
  // https://w3c.github.io/pointerevents/#the-touch-action-css-property
  // FIXME: Take `pan-left`, `pan-right`, `pan-up` and `pan-down`.
  struct TouchAction : OneOf<keywords::Auto, keywords::None, keywords::Manipulation, TouchActionKeywords>
  {
    using OneOf::OneOf;
  };
}
