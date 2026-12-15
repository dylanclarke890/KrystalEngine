#pragma once

#include "Krystal.Web/CSS/Images/Specified/Types/ImageSet.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"

namespace krys::web::css::specified
{
  /// @brief `image-set()` as an image.
  struct ImageSetFunction : Function<keywords::ImageSet, ImageSet>
  {
  };
}
