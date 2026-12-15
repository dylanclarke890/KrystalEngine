#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar [ size | inline-size ]
  /// @see https://drafts.csswg.org/css-contain-2/#propdef-contain
  struct ContainSize : OneOf<keywords::Size, keywords::InlineSize>
  {
    using OneOf::OneOf;
  };
}
