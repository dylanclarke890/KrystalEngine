#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'text-spacing-trim'> = space-all | trim-all | auto
  // https://drafts.csswg.org/css-text-4/#propdef-text-spacing-trim
  struct TextSpacingTrim : OneOf<keywords::SpaceAll, keywords::TrimAll, keywords::Auto>
  {
    using OneOf::OneOf;
  };
}
