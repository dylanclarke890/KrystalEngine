#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-wrap-mode'> = wrap | nowrap
  /// @see https://drafts.csswg.org/css-text-4/#propdef-text-wrap-mode
  struct TextWrapMode : OneOf<keywords::Wrap, keywords::Nowrap>
  {
    using OneOf::OneOf;
  };
}
