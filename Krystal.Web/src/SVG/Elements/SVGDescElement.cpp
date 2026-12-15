#include "Krystal.Web/SVG/Elements/SVGDescElement.hpp"
#include "Krystal.Web/SVG/Properties/SVGPropertyOwnerRegistry.hpp"

namespace krys::web
{
  SVGDescElement::SVGDescElement(Document &document) noexcept
      : SVGElement(document, CreateUnique<PropertyRegistry>(*this), SVGElementInterface::Desc)
  {
  }
}
