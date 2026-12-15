#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <single-animation-composition> = replace | add | accumulate
  /// @see https://drafts.csswg.org/css-animations-2/#animation-composition
  struct SingleAnimationComposition : OneOf<keywords::Replace, keywords::Add, keywords::Accumulate>
  {
    using OneOf::OneOf;
  };
}
