#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'scrollbar-width'> = auto | thin | none
  /// @see https://drafts.csswg.org/css-scrollbars-1/#propdef-scrollbar-width
  struct ScrollbarWidth : OneOf<keywords::Auto, keywords::Thin, keywords::None>
  {
    using OneOf::OneOf;
  };
}
