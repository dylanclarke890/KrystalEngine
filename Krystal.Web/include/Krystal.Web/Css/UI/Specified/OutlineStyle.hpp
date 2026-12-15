#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'outline-style'> = auto | <outline-line-style>
  /// @see https://drafts.csswg.org/css-ui-4/#propdef-outline-style
  // FIXME: outline-color takes `auto | <'border-top-color'>` and outline-offset `<length> | inset`:
  // take their auto and inset.
  struct OutlineStyle
      : OneOf<keywords::Auto, keywords::None, keywords::Inset, keywords::Groove, keywords::Outset,
              keywords::Ridge, keywords::Dotted, keywords::Dashed, keywords::Solid, keywords::Double>
  {
    using OneOf::OneOf;
  };
}
