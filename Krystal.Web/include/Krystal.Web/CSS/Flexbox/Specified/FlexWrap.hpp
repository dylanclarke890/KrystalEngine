#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'flex-wrap'> = nowrap | wrap | wrap-reverse
  /// @see https://drafts.csswg.org/css-flexbox-1/#propdef-flex-wrap
  struct FlexWrap : OneOf<keywords::Nowrap, keywords::Wrap, keywords::WrapReverse>
  {
    using OneOf::OneOf;
  };
}
