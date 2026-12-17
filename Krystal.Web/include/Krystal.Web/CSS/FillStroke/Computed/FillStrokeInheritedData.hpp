#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Paint/StrokeStyle.hpp"
#include "Krystal.Paint/WindRule.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/Color/Computed/Opacity.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeDasharray.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeDashoffset.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeMiterlimit.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeWidth.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/SVGPaint.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD constexpr Opacity InitialFillOpacity() noexcept
  {
    using namespace css::literals;
    return 1_css_number;
  }

  KRYS_NODISCARD constexpr WindRule InitialFillRule() noexcept
  {
    return WindRule::NonZero;
  }

  KRYS_NODISCARD inline Color InitialStrokeColor() noexcept
  {
    return keywords::Transparent {};
  }

  KRYS_NODISCARD constexpr LineCap InitialCapStyle() noexcept
  {
    return LineCap::Butt;
  }

  KRYS_NODISCARD constexpr LineJoin InitialJoinStyle() noexcept
  {
    return LineJoin::Miter;
  }

  KRYS_NODISCARD constexpr Opacity InitialStrokeOpacity() noexcept
  {
    using namespace css::literals;
    return 1_css_number;
  }

  /// @brief The computed values of CSS Fill and Stroke's properties, all of which are inherited.
  struct FillStrokeInheritedData
  {
    SVGPaint Fill {InitialFill()};
    Opacity FillOpacity {InitialFillOpacity()};
    WindRule FillRule {InitialFillRule()};
    SVGPaint Stroke {InitialStroke()};
    Color StrokeColor {InitialStrokeColor()};
    StrokeDasharray StrokeDashArray {InitialStrokeDashArray()};
    StrokeDashoffset StrokeDashOffset {InitialStrokeDashOffset()};
    LineCap CapStyle {InitialCapStyle()};
    LineJoin JoinStyle {InitialJoinStyle()};
    StrokeMiterlimit StrokeMiterLimit {InitialStrokeMiterLimit()};
    Opacity StrokeOpacity {InitialStrokeOpacity()};
    computed::StrokeWidth StrokeWidth {InitialStrokeWidth()};

    KRYS_NODISCARD bool operator==(const FillStrokeInheritedData &) const noexcept = default;
  };
}
