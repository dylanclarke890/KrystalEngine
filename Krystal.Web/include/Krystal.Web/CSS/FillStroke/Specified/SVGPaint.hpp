#pragma once

#include "Krystal.Web/CSS/Color/Specified/Color.hpp"
#include "Krystal.Web/CSS/FillStroke/Specified/Types/SVGPaintUrlAndFallback.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <paint> = none | <color> | <url> [ none | <color> ]? | context-fill | context-stroke
  /// @see https://svgwg.org/svg2-draft/painting.html#SpecifyingPaint
  // FIXME: Take fill-stroke-3's layered <paint>, which adds <image> and child().
  struct SVGPaint
      : OneOf<keywords::None, Color, SVGPaintUrlAndFallback, keywords::ContextFill, keywords::ContextStroke>
  {
    using UrlAndFallback = SVGPaintUrlAndFallback;

    using OneOf::OneOf;
  };
}
