#include "Krystal.Web/SVG/Elements/SVGTitleElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"

namespace krys::web
{
  SVGTitleElement::SVGTitleElement(Document &document) noexcept
      : SVGElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::Title)
  {
  }
}
