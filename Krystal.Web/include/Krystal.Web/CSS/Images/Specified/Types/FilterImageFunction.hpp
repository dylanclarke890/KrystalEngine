#pragma once

#include "Krystal.Web/CSS/FilterEffects/Specified/Filter.hpp"
#include "Krystal.Web/CSS/Images/Specified/Types/FilterImage.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"

namespace krys::web::css::specified
{
  /// @brief `filter()` as an image.
  struct FilterImageFunction : Function<keywords::Filter, FilterImage>
  {
  };
}
