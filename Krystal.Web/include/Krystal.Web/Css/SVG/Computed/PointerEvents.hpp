#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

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

  consteval auto EnumKeywords(PointerEvents) noexcept
  {
    return KeywordTable<PointerEvents>({
      {PointerEvents::None, ValueId::None},
      {PointerEvents::Auto, ValueId::Auto},
      {PointerEvents::Stroke, ValueId::Stroke},
      {PointerEvents::Fill, ValueId::Fill},
      {PointerEvents::Painted, ValueId::Painted},
      {PointerEvents::Visible, ValueId::Visible},
      {PointerEvents::VisibleStroke, ValueId::VisibleStroke},
      {PointerEvents::VisibleFill, ValueId::VisibleFill},
      {PointerEvents::VisiblePainted, ValueId::VisiblePainted},
      {PointerEvents::BoundingBox, ValueId::BoundingBox},
      {PointerEvents::All, ValueId::All},
    });
  }
}
