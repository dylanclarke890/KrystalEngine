#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'font-variant-position'> = normal | sub | super
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-variant-position
  struct FontVariantPosition : OneOf<keywords::Normal, keywords::Sub, keywords::Super>
  {
    using OneOf::OneOf;
  };
}
