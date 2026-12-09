#pragma once

#include "Krystal.Web/Css/Text/Generic/WhiteSpaceCollapse.hpp"

namespace krys::web::css::specified
{
  // <'white-space-collapse'> = collapse | discard | preserve | preserve-breaks | preserve-spaces |
  // break-spaces
  // https://drafts.csswg.org/css-text-4/#propdef-white-space-collapse
  using WhiteSpaceCollapse = css::WhiteSpaceCollapse;
}
