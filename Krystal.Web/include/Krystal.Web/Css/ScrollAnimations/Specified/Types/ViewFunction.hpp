#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/Types/ViewFunctionParameters.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"

namespace krys::web::css::specified
{
  /// @grammar <view()> = view( [ <axis> || <'view-timeline-inset'> ]? )
  /// @see https://drafts.csswg.org/scroll-animations-1/#funcdef-view
  struct ViewFunction : Function<keywords::View, Maybe<ViewFunctionParameters>>
  {
  };
}
