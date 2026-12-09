#pragma once

#include "Krystal.Web/Css/SVG/Generic/ShapeRendering.hpp"

namespace krys::web::css::computed
{
  // <'shape-rendering'> = auto | optimizeSpeed | crispEdges | geometricPrecision
  // https://svgwg.org/svg2-draft/painting.html#ShapeRenderingProperty
  using ShapeRendering = css::ShapeRendering;
}
