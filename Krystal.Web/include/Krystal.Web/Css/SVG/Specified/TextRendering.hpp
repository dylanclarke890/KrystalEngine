#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'text-rendering'> = auto | optimizeSpeed | optimizeLegibility | geometricPrecision
  // https://svgwg.org/svg2-draft/painting.html#TextRenderingProperty
  using TextRendering = Variant<keywords::Auto, keywords::OptimizeSpeed, keywords::OptimizeLegibility,
                                keywords::GeometricPrecision>;
}
