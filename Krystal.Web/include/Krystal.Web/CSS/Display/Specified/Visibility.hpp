#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'visibility'> = visible | hidden | collapse
  /// @see https://drafts.csswg.org/css-display-4/#propdef-visibility
  // FIXME: Take `force-hidden`; and support css-display-4's display-visibility, reading-flow and
  // reading-order.
  struct Visibility : OneOf<keywords::Visible, keywords::Hidden, keywords::Collapse>
  {
    using OneOf::OneOf;
  };
}
