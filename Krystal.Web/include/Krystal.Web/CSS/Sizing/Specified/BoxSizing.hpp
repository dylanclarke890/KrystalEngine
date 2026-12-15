#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'box-sizing'> = content-box | border-box
  /// @see https://drafts.csswg.org/css-sizing-3/#propdef-box-sizing
  struct BoxSizing : OneOf<keywords::ContentBox, keywords::BorderBox>
  {
    using OneOf::OneOf;
  };
}
