#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'pointer-events'> = auto | bounding-box | visiblePainted | visibleFill | visibleStroke | visible |
  // painted
  //   | fill | stroke | all | none
  // https://svgwg.org/svg2-draft/interact.html#PointerEventsProperty
  struct PointerEvents
      : OneOf<keywords::None, keywords::Auto, keywords::Stroke, keywords::Fill, keywords::Painted,
              keywords::Visible, keywords::VisibleStroke, keywords::VisibleFill, keywords::VisiblePainted,
              keywords::BoundingBox, keywords::All>
  {
    using OneOf::OneOf;
  };
}
