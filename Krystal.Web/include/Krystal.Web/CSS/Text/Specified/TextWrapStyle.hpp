#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-wrap-style'> = auto | balance | stable | pretty | avoid-short-last-line
  /// @see https://drafts.csswg.org/css-text-4/#propdef-text-wrap-style
  // FIXME: Support avoid-short-last-line; and wrap-inside, wrap-before and wrap-after.
  struct TextWrapStyle : OneOf<keywords::Auto, keywords::Balance, keywords::Pretty, keywords::Stable>
  {
    using OneOf::OneOf;
  };
}
