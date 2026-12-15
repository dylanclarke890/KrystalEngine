#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief css-ui-4's `auto | none`, and the values SVG 2 adds for its graphics.
  /// @grammar <'pointer-events'> = auto | none
  /// @see https://drafts.csswg.org/css-ui-4/#propdef-pointer-events
  /// @grammar <'pointer-events'> = auto | bounding-box | visiblePainted | visibleFill | visibleStroke | visible | painted | fill | stroke | all | none
  /// @see https://svgwg.org/svg2-draft/interact.html#PointerEventsProperty
  // FIXME: Support css-ui-4's interactivity, interest-delay (with its -start and -end longhands), window-drag
  // and nav-up, nav-right, nav-down and nav-left.
  struct PointerEvents
      : OneOf<keywords::None, keywords::Auto, keywords::Stroke, keywords::Fill, keywords::Painted,
              keywords::Visible, keywords::VisibleStroke, keywords::VisibleFill, keywords::VisiblePainted,
              keywords::BoundingBox, keywords::All>
  {
    using OneOf::OneOf;
  };
}
