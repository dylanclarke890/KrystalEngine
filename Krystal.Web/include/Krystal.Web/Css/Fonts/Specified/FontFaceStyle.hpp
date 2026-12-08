#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontStyle.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include <tuple>

namespace krys::web::css::specified
{
  // <'font-style'> = auto | normal | italic | oblique [ <angle [-90deg,90deg]>{1,2} ]?
  // https://drafts.csswg.org/css-fonts-4/#descdef-font-face-font-style
  // FIXME: Add `auto`.
  using FontFaceStyle =
    Variant<keywords::Normal, keywords::Italic, keywords::Oblique, FontObliqueWithAngle,
            SpaceSeparated<std::tuple<keywords::Oblique, FontObliqueAngle, FontObliqueAngle>>>;
}
