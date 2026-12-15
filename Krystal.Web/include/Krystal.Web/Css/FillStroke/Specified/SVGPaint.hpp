#pragma once

#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/FillStroke/Specified/Types/SVGPaintUrlAndFallback.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <paint> = none | <color> | <url> [ none | <color> ]?
  /// @see https://svgwg.org/svg2-draft/painting.html#SpecifyingPaint
  // FIXME: Take `context-fill` and `context-stroke`; and fill-stroke-3's layered <paint>, which adds <image>
  // and child().
  struct SVGPaint : OneOf<keywords::None, Color, SVGPaintUrlAndFallback>
  {
    using UrlAndFallback = SVGPaintUrlAndFallback;

    using OneOf::OneOf;
  };
}
