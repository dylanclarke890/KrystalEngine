#pragma once

#include "Krystal.Web/Css/Fonts/Specified/Types/FontSizeAdjustValue.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'font-size-adjust'> = none | [ ex-height | cap-height | ch-width | ic-width | ic-height ]?
  //                        [ from-font | <number [0,∞]> ]
  // https://drafts.csswg.org/css-fonts-5/#propdef-font-size-adjust
  struct FontSizeAdjust : OneOf<keywords::None, FontSizeAdjustValue>
  {
    using OneOf::OneOf;
  };
}
