#include "Krystal.Web/SVG/Elements/SVGMetadataElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"

namespace krys::web
{
  SVGMetadataElement::SVGMetadataElement(Document &document) noexcept
      : SVGElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::Metadata)
  {
  }
}
