#pragma once

#include "Krystal.Web/Css/SVG/Generic/PointerEvents.hpp"

namespace krys::web::css::specified
{
  // <'pointer-events'> = auto | bounding-box | visiblePainted | visibleFill | visibleStroke | visible |
  // painted
  //   | fill | stroke | all | none
  // https://svgwg.org/svg2-draft/interact.html#PointerEventsProperty
  using PointerEvents = css::PointerEvents;
}
