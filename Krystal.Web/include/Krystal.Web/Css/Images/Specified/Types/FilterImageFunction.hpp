#pragma once

#include "Krystal.Web/Css/FilterEffects/Specified/Filter.hpp"
#include "Krystal.Web/Css/Images/Specified/Types/FilterImage.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"

namespace krys::web::css::specified
{
  /// @brief `filter()` as an image.
  struct FilterImageFunction : Function<keywords::Filter, FilterImage>
  {
  };
}
