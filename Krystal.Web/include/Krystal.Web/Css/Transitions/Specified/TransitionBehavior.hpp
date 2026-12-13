#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"

namespace krys::web::css::specified
{
  // <transition-behavior-value> = normal | allow-discrete
  // https://drafts.csswg.org/css-transitions-2/#typedef-transition-behavior-value
  struct TransitionBehavior : OneOf<keywords::Normal, keywords::AllowDiscrete>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::TransitionBehavior> = true;
}
