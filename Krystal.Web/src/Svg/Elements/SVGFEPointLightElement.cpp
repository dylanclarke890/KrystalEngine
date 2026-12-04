#include "Krystal.Web/Svg/Elements/SVGFEPointLightElement.hpp"

namespace krys::web
{
  SVGFEPointLightElement::SVGFEPointLightElement(Document &document) noexcept
      : SVGFELightElement(document, SVGElementInterface::FEPointLight)
  {
  }

  FilterLightSource SVGFEPointLightElement::Light() const noexcept
  {
    return PointLight {{X(), Y(), Z()}};
  }
}
