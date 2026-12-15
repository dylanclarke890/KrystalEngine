#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'font-optical-sizing'> = auto | none
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-optical-sizing
  struct FontOpticalSizing : OneOf<keywords::Auto, keywords::None>
  {
    using OneOf::OneOf;
  };
}
