#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"

namespace krys::web::css::specified
{
  // <single-animation-composition> = replace | add | accumulate
  // https://drafts.csswg.org/css-animations-2/#animation-composition
  struct SingleAnimationComposition : OneOf<keywords::Replace, keywords::Add, keywords::Accumulate>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::SingleAnimationComposition> = true;
}
