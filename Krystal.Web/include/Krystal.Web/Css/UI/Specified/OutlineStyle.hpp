#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'outline-style'> = auto | <outline-line-style>
  // https://drafts.csswg.org/css-ui-4/#propdef-outline-style
  struct OutlineStyle
      : OneOf<keywords::Auto, keywords::None, keywords::Inset, keywords::Groove, keywords::Outset,
              keywords::Ridge, keywords::Dotted, keywords::Dashed, keywords::Solid, keywords::Double>
  {
    using OneOf::OneOf;
  };
}
