#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief When an element can be the target of pointer events.
  /// @see https://svgwg.org/svg2-draft/interact.html#PointerEventsProperty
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
      {PointerEvents::None, KeywordId::None},
      {PointerEvents::Auto, KeywordId::Auto},
      {PointerEvents::Stroke, KeywordId::Stroke},
      {PointerEvents::Fill, KeywordId::Fill},
      {PointerEvents::Painted, KeywordId::Painted},
      {PointerEvents::Visible, KeywordId::Visible},
      {PointerEvents::VisibleStroke, KeywordId::VisibleStroke},
      {PointerEvents::VisibleFill, KeywordId::VisibleFill},
      {PointerEvents::VisiblePainted, KeywordId::VisiblePainted},
      {PointerEvents::BoundingBox, KeywordId::BoundingBox},
      {PointerEvents::All, KeywordId::All},
    });
  }

  KRYS_NODISCARD constexpr PointerEvents InitialPointerEvents() noexcept
  {
    return PointerEvents::Auto;
  }
}
