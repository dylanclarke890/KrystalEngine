#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/Color/Computed/Opacity.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGCenterCoordinateComponent.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGCoordinateComponent.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGPathData.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGRadius.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGRadiusComponent.hpp"
#include "Krystal.Web/CSS/SVG/Computed/VectorEffect.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD inline Color InitialStopColor() noexcept
  {
    return keywords::Black {};
  }

  KRYS_NODISCARD constexpr Opacity InitialStopOpacity() noexcept
  {
    using namespace css::literals;
    return 1_css_number;
  }

  /// @brief The computed values of SVG's properties that aren't inherited.
  struct SVGNonInheritedData
  {
    SVGCoordinateComponent X {InitialX()};
    SVGCoordinateComponent Y {InitialY()};
    SVGCenterCoordinateComponent Cx {InitialCx()};
    SVGCenterCoordinateComponent Cy {InitialCy()};
    SVGRadius R {InitialR()};
    SVGRadiusComponent Rx {InitialRx()};
    SVGRadiusComponent Ry {InitialRy()};
    SVGPathData D {InitialD()};
    Color StopColor {InitialStopColor()};
    Opacity StopOpacity {InitialStopOpacity()};
    computed::VectorEffect VectorEffect {InitialVectorEffect()};

    KRYS_NODISCARD bool operator==(const SVGNonInheritedData &) const noexcept = default;
  };
}
