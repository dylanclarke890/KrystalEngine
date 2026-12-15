#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-rendering'> = auto | optimizeSpeed | optimizeLegibility | geometricPrecision
  /// @see https://svgwg.org/svg2-draft/painting.html#TextRenderingProperty
  struct TextRendering : OneOf<keywords::Auto, keywords::OptimizeSpeed, keywords::OptimizeLegibility,
                               keywords::GeometricPrecision>
  {
    using OneOf::OneOf;
  };
}
