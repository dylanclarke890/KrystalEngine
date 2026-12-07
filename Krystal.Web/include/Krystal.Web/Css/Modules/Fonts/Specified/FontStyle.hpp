#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"

namespace krys::web::css::specified
{
  using FontObliqueAngle = Angle<Range {-90, 90}>;

  /// @brief `oblique` and its angle, which is never known to be zero: that's `normal`.
  using FontObliqueWithAngle = SpaceSeparatedTuple<keywords::Oblique, FontObliqueAngle>;

  // <'font-style'> = normal | italic | oblique <angle [-90deg,90deg]>?
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-style
  using FontStyle = Variant<keywords::Normal, keywords::Italic, keywords::Oblique, FontObliqueWithAngle>;
}

namespace krys::web::css
{
  // Instantiated in FontStyle.cpp.
  extern template struct SpecifiedType<specified::FontStyle>;
}
