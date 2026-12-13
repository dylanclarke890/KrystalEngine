#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'continue'> = auto | discard
  // https://drafts.csswg.org/css-overflow-4/#propdef-continue
  struct OverflowContinue : OneOf<keywords::Auto, keywords::Discard>
  {
    using OneOf::OneOf;
  };
}
