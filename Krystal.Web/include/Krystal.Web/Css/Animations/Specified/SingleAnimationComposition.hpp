#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <single-animation-composition> = replace | add | accumulate
  /// @see https://drafts.csswg.org/css-animations-2/#animation-composition
  struct SingleAnimationComposition : OneOf<keywords::Replace, keywords::Add, keywords::Accumulate>
  {
    using OneOf::OneOf;
  };
}
