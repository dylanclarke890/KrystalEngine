#pragma once

#include "Krystal.Web/Css/Animations/Specified/Types/KeyframesName.hpp"
#include "Krystal.Web/Css/Values/Generic/ValueOrKeyword.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"

namespace krys::web::css::specified
{
  /// @brief `none` is held as an empty name, so it takes no more room than a name.
  // <single-animation-name> = none | <keyframes-name>
  // https://drafts.csswg.org/css-animations-1/#propdef-animation-name
  struct SingleAnimationName : ValueOrKeyword<KeyframesName, keywords::None>
  {
    using ValueOrKeyword::ValueOrKeyword;
  };
}
