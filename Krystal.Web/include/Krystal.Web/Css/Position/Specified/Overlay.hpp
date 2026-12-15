#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'overlay'> = none | auto
  /// @see https://drafts.csswg.org/css-position-4/#propdef-overlay
  // FIXME: Add the user agent sheet's `* { overlay: none !important; }`, so authors can't set it.
  struct Overlay : OneOf<keywords::None, keywords::Auto>
  {
    using OneOf::OneOf;
  };
}
