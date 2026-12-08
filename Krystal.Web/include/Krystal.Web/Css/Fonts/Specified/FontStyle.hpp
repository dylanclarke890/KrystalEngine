#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
#include <tuple>

namespace krys::web::css::specified
{
  using FontObliqueAngle = Angle<NumericRange {-90, 90}>;

  /// @brief `oblique` and its angle, which is never known to be zero: that's `normal`.
  using FontObliqueWithAngle = SpaceSeparated<std::tuple<keywords::Oblique, FontObliqueAngle>>;

  // <'font-style'> = normal | italic | oblique <angle [-90deg,90deg]>?
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-style
  using FontStyle = Variant<keywords::Normal, keywords::Italic, keywords::Oblique, FontObliqueWithAngle>;
}
