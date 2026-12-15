#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'caption-side'> = top | bottom
  /// @see https://drafts.csswg.org/css-tables-3/#propdef-caption-side
  struct CaptionSide : OneOf<keywords::Top, keywords::Bottom>
  {
    using OneOf::OneOf;
  };
}
