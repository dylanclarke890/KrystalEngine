#pragma once

#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/Css/Fonts/Specified/Types/FontObliqueAngle.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"

namespace krys::web::css::specified
{
  /// @brief `oblique` and its angle, which is never known to be zero: that's `normal`.
  using FontObliqueWithAngle = SpaceSeparated<Tuple<keywords::Oblique, FontObliqueAngle>>;
}
