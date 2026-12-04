#include "Krystal.Web/Svg/Elements/SVGFEDistantLightElement.hpp"

namespace krys::web
{
  SVGFEDistantLightElement::SVGFEDistantLightElement(Document &document) noexcept
      : SVGFELightElement(document, SVGElementInterface::FEDistantLight)
  {
  }

  FilterLightSource SVGFEDistantLightElement::Light() const noexcept
  {
    return DistantLight {Azimuth(), Elevation()};
  }
}
