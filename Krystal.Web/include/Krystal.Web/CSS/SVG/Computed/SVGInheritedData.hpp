#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/SVG/Computed/ColorInterpolation.hpp"
#include "Krystal.Web/CSS/SVG/Computed/PaintOrder.hpp"
#include "Krystal.Web/CSS/SVG/Computed/ShapeRendering.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGMarkerResource.hpp"
#include "Krystal.Web/CSS/SVG/Computed/TextAnchor.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of SVG's inherited properties.
  struct SVGInheritedData
  {
    computed::ColorInterpolation ColorInterpolation {InitialColorInterpolation()};
    SVGMarkerResource MarkerStart {InitialMarkerStart()};
    SVGMarkerResource MarkerMid {InitialMarkerMid()};
    SVGMarkerResource MarkerEnd {InitialMarkerEnd()};
    computed::PaintOrder PaintOrder {InitialPaintOrder()};
    computed::ShapeRendering ShapeRendering {InitialShapeRendering()};
    computed::TextAnchor TextAnchor {InitialTextAnchor()};

    KRYS_NODISCARD bool operator==(const SVGInheritedData &) const noexcept = default;
  };
}
