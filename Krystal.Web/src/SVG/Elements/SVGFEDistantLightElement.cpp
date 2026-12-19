#include "Krystal.Web/SVG/Elements/SVGFEDistantLightElement.hpp"

namespace krys::web
{
  SVGFEDistantLightElement::SVGFEDistantLightElement(Document &document) noexcept
      : SVGFELightElement(document, svg::ElementInterface::FEDistantLight)
  {
  }

  FilterLightSource SVGFEDistantLightElement::Light() const noexcept
  {
    return DistantLight {Azimuth(), Elevation()};
  }
}
