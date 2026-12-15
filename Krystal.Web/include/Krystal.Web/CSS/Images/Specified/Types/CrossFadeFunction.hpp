#pragma once

#include "Krystal.Web/CSS/Images/Specified/Types/CrossFade.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"

namespace krys::web::css::specified
{
  /// @brief `cross-fade()` as an image.
  struct CrossFadeFunction : Function<keywords::CrossFade, CrossFade>
  {
  };
}
