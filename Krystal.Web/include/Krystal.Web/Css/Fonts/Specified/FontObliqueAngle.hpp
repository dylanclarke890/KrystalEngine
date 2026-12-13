#pragma once

#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  using FontObliqueAngle = Angle<NumericRange {-90, 90}>;

  /// @brief `oblique` and its angle, which is never known to be zero: that's `normal`.
  using FontObliqueWithAngle = SpaceSeparated<Tuple<keywords::Oblique, FontObliqueAngle>>;
}
