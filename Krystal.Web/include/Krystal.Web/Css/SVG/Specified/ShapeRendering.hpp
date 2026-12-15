#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'shape-rendering'> = auto | optimizeSpeed | crispEdges | geometricPrecision
  /// @see https://svgwg.org/svg2-draft/painting.html#ShapeRenderingProperty
  struct ShapeRendering
      : OneOf<keywords::Auto, keywords::OptimizeSpeed, keywords::Crispedges, keywords::GeometricPrecision>
  {
    using OneOf::OneOf;
  };
}
