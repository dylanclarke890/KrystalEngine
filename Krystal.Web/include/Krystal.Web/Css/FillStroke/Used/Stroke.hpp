#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Maths/Geometry/GeometryForward.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::used
{
  /// @brief The width text is stroked with: `stroke-width` once `stroke-color` was set, and otherwise the
  /// legacy text stroke width of 0.
  // https://drafts.csswg.org/fill-stroke-3/#stroke-width
  KRYS_NODISCARD float StrokeWidth(const ComputedStyle &style, const SizeI &viewportSize) noexcept;

  /// @brief The property text is stroked with the colour of: `stroke-color` once set, and otherwise `color`
  /// (the legacy text stroke colour's initial `currentcolor`).
  KRYS_NODISCARD PropertyId StrokeColorProperty(const ComputedStyle &style) noexcept;

  /// @brief The colour text is stroked with.
  KRYS_NODISCARD Colour StrokeColor(const ComputedStyle &style) noexcept;
}
