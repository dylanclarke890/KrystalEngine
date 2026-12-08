#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief When an element can be the target of pointer events.
  // <'pointer-events'> = auto | bounding-box | visiblePainted | visibleFill | visibleStroke | visible |
  // painted
  //   | fill | stroke | all | none
  // https://svgwg.org/svg2-draft/interact.html#PointerEventsProperty
  enum class PointerEvents : uint8
  {
    None,
    Auto,
    Stroke,
    Fill,
    Painted,
    Visible,
    VisibleStroke,
    VisibleFill,
    VisiblePainted,
    BoundingBox,
    All,
  };

  consteval PointerEvents MaxEnumValue(PointerEvents) noexcept
  {
    return PointerEvents::All;
  }
}

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::PointerEvents
#define KRYS_MAPPING_FOR_EACH(CASE)                                                                          \
  CASE(None)                                                                                                 \
  CASE(Stroke)                                                                                               \
  CASE(Fill)                                                                                                 \
  CASE(Painted)                                                                                              \
  CASE(Visible)                                                                                              \
  CASE(VisibleStroke) CASE(VisibleFill) CASE(VisiblePainted) CASE(BoundingBox) CASE(Auto) CASE(All)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}
