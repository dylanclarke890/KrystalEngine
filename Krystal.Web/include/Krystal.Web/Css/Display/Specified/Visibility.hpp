#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'visibility'> = visible | hidden | collapse
  // https://drafts.csswg.org/css-display-4/#propdef-visibility
  // FIXME: Take `force-hidden`; and support css-display-4's display-visibility, reading-flow and
  // reading-order.
  struct Visibility : OneOf<keywords::Visible, keywords::Hidden, keywords::Collapse>
  {
    using OneOf::OneOf;
  };
}
