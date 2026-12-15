#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'hyphens'> = none | manual | auto
  /// @see https://drafts.csswg.org/css-text-3/#propdef-hyphens
  struct Hyphens : OneOf<keywords::None, keywords::Manual, keywords::Auto>
  {
    using OneOf::OneOf;
  };
}
