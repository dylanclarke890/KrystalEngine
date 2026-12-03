#include "Krystal.Web/Svg/Elements/SVGFESpotLightElement.hpp"

namespace krys::web
{
  SVGFESpotLightElement::SVGFESpotLightElement(Document &document) noexcept
      : SVGFELightElement(document, SVGElementInterface::FESpotLight)
  {
  }

  FilterLightSource SVGFESpotLightElement::Light() const noexcept
  {
    return SpotLight {
      {X(), Y(), Z()}, {PointsAtX(), PointsAtY(), PointsAtZ()}, SpecularExponent(), LimitingConeAngle()};
  }
}
