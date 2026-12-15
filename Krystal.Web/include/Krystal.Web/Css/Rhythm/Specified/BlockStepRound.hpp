#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'block-step-round'> = up | down | nearest
  /// @see https://drafts.csswg.org/css-rhythm-1/#propdef-block-step-round
  struct BlockStepRound : OneOf<keywords::Up, keywords::Down, keywords::Nearest>
  {
    using OneOf::OneOf;
  };
}
