#pragma once

#include "Krystal.Web/CSS/Fonts/Specified/Types/FontSizeAdjustValue.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'font-size-adjust'> = none | [ ex-height | cap-height | ch-width | ic-width | ic-height ]? [ from-font | <number [0,∞]> ]
  /// @see https://drafts.csswg.org/css-fonts-5/#propdef-font-size-adjust
  struct FontSizeAdjust : OneOf<keywords::None, FontSizeAdjustValue>
  {
    using OneOf::OneOf;
  };
}
