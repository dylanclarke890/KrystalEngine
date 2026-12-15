#pragma once

#include "Krystal.Web/Css/Images/Specified/Types/CrossFade.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"

namespace krys::web::css::specified
{
  /// @brief `cross-fade()` as an image.
  struct CrossFadeFunction : Function<keywords::CrossFade, CrossFade>
  {
  };
}
