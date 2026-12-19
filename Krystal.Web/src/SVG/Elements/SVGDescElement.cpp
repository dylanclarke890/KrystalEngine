#include "Krystal.Web/SVG/Elements/SVGDescElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"

namespace krys::web
{
  SVGDescElement::SVGDescElement(Document &document) noexcept
      : SVGElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::Desc)
  {
  }
}
