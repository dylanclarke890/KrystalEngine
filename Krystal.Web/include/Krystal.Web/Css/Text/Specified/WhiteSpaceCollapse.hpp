#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'white-space-collapse'> = collapse | discard | preserve | preserve-breaks | preserve-spaces |
  // break-spaces
  // https://drafts.csswg.org/css-text-4/#propdef-white-space-collapse
  struct WhiteSpaceCollapse
      : OneOf<keywords::Collapse, keywords::Preserve, keywords::PreserveBreaks, keywords::BreakSpaces>
  {
    using OneOf::OneOf;
  };
}
