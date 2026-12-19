#include "Krystal.Web/SVG/Elements/SVGFEPointLightElement.hpp"

namespace krys::web
{
  SVGFEPointLightElement::SVGFEPointLightElement(Document &document) noexcept
      : SVGFELightElement(document, svg::ElementInterface::FEPointLight)
  {
  }

  FilterLightSource SVGFEPointLightElement::Light() const noexcept
  {
    return PointLight {{X(), Y(), Z()}};
  }
}
