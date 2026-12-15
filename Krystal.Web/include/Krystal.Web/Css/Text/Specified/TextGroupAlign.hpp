#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-group-align'> = none | start | end | left | right | center
  /// @see https://drafts.csswg.org/css-text-4/#propdef-text-group-align
  struct TextGroupAlign : OneOf<keywords::None, keywords::Start, keywords::End, keywords::Left,
                                keywords::Right, keywords::Center>
  {
    using OneOf::OneOf;
  };
}
