#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontObliqueAngle.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'font-style'> = normal | italic | oblique <angle [-90deg,90deg]>?
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-style
  using FontStyle = Variant<keywords::Normal, keywords::Italic, keywords::Oblique, FontObliqueWithAngle>;
}
