#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/Color/Computed/Opacity.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/FillRule.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeDasharray.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeDashoffset.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeLinecap.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeLinejoin.hpp"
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

  KRYS_NODISCARD inline Color InitialStrokeColor() noexcept
  {
    return keywords::Transparent {};
  }

  KRYS_NODISCARD constexpr Opacity InitialStrokeOpacity() noexcept
  {
    using namespace css::literals;
    return 1_css_number;
  }

  struct FillStrokeInheritedData
  {
    SVGPaint Fill {InitialFill()};
    Opacity FillOpacity {InitialFillOpacity()};
    computed::FillRule FillRule {InitialFillRule()};
    SVGPaint Stroke {InitialStroke()};
    Color StrokeColor {InitialStrokeColor()};
    StrokeDasharray StrokeDashArray {InitialStrokeDashArray()};
    StrokeDashoffset StrokeDashOffset {InitialStrokeDashOffset()};
    computed::StrokeLinecap StrokeLinecap {InitialStrokeLinecap()};
    computed::StrokeLinejoin StrokeLinejoin {InitialStrokeLinejoin()};
    StrokeMiterlimit StrokeMiterLimit {InitialStrokeMiterLimit()};
    Opacity StrokeOpacity {InitialStrokeOpacity()};
    computed::StrokeWidth StrokeWidth {InitialStrokeWidth()};

    KRYS_NODISCARD bool operator==(const FillStrokeInheritedData &) const noexcept = default;
  };
}
