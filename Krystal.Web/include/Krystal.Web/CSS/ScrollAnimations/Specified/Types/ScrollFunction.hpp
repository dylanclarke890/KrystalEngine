#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Specified/Types/ScrollFunctionParameters.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"

namespace krys::web::css::specified
{
  /// @grammar <scroll()> = scroll( [ <scroller> || <axis> ]? )
  /// @see https://drafts.csswg.org/scroll-animations-1/#funcdef-scroll
  struct ScrollFunction : Function<keywords::Scroll, Maybe<ScrollFunctionParameters>>
  {
  };
}
