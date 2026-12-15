#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'font-synthesis-small-caps'> = auto | none
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-synthesis-small-caps
  struct FontSynthesisSmallCaps : OneOf<keywords::Auto, keywords::None>
  {
    using OneOf::OneOf;
  };
}
