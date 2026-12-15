#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'block-step-align'> = auto | center | start | end
  /// @see https://drafts.csswg.org/css-rhythm-1/#propdef-block-step-align
  struct BlockStepAlign : OneOf<keywords::Auto, keywords::Center, keywords::Start, keywords::End>
  {
    using OneOf::OneOf;
  };
}
