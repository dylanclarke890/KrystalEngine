#pragma once

#include "Krystal.Core/Types/AggregateTuple.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/Types/FontObliqueAngle.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

namespace krys::web::css::specified
{
  /// @brief `oblique` and its angle, which is never known to be zero: that's `normal`.
  using FontObliqueWithAngle = SpaceSeparated<AggregateTuple<keywords::Oblique, FontObliqueAngle>>;
}
