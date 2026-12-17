#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Position/Computed/Overlay.hpp"
#include "Krystal.Web/CSS/Position/Computed/PositionType.hpp"

namespace krys::web
{
  class Element;
}

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether a positioned box takes its inline position from where it would be in flow: both of its
  /// inline-axis insets are `auto`.
  KRYS_NODISCARD bool HasStaticInlinePosition(const ComputedStyle &style, bool horizontal) noexcept;

  /// @brief Whether a positioned box takes its block position from where it would be in flow: both of its
  /// block-axis insets are `auto`.
  KRYS_NODISCARD bool HasStaticBlockPosition(const ComputedStyle &style, bool horizontal) noexcept;

  /// @brief The `overlay` of @p element, which only the user agent sets: `auto` while it's in the top layer
  /// and not about to leave it. Null is a pseudo-element.
  /// @see https://drafts.csswg.org/css-position-4/#overlay
  KRYS_NODISCARD Overlay OverlayForElement(const Element *element) noexcept;

  /// @brief What the position of a box in the top layer computes to: out of flow.
  /// @see https://drafts.csswg.org/css-position-4/#top-styling
  KRYS_NODISCARD constexpr PositionType PositionInTopLayer(PositionType position) noexcept
  {
    return IsOutOfFlow(position) ? position : PositionType::Absolute;
  }
}
