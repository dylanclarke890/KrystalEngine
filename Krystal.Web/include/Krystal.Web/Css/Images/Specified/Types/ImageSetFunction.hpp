#pragma once

#include "Krystal.Web/Css/Images/Specified/Types/ImageSet.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"

namespace krys::web::css::specified
{
  /// @brief `image-set()` as an image.
  struct ImageSetFunction : Function<keywords::ImageSet, ImageSet>
  {
  };
}
