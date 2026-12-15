#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'font-synthesis-weight'> = auto | none
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-synthesis-weight
  struct FontSynthesisWeight : OneOf<keywords::Auto, keywords::None>
  {
    using OneOf::OneOf;
  };
}
