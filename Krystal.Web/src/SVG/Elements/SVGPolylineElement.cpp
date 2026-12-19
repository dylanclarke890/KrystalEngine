#include "Krystal.Web/SVG/Elements/SVGPolylineElement.hpp"

namespace krys::web
{
  SVGPolylineElement::SVGPolylineElement(Document &document) noexcept
      : SVGPolyElement(document, svg::ElementInterface::Polyline)
  {
  }
}
