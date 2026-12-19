#include "Krystal.Web/SVG/Elements/SVGFESpotLightElement.hpp"

namespace krys::web
{
  SVGFESpotLightElement::SVGFESpotLightElement(Document &document) noexcept
      : SVGFELightElement(document, svg::ElementInterface::FESpotLight)
  {
  }

  FilterLightSource SVGFESpotLightElement::Light() const noexcept
  {
    return SpotLight {
      {X(), Y(), Z()}, {PointsAtX(), PointsAtY(), PointsAtZ()}, SpecularExponent(), LimitingConeAngle()};
  }
}
