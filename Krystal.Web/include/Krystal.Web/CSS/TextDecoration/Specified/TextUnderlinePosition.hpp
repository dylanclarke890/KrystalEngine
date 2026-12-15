#pragma once

#include "Krystal.Web/CSS/TextDecoration/Specified/Types/TextUnderlinePositionKeywords.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-underline-position'> = auto | [ [ under | from-font ] || [ left | right ] ]
  /// @see https://drafts.csswg.org/css-text-decor-4/#propdef-text-underline-position
  struct TextUnderlinePosition : OneOf<keywords::Auto, TextUnderlinePositionKeywords>
  {
    using OneOf::OneOf;
  };
}
