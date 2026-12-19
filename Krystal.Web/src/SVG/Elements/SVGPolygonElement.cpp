#include "Krystal.Web/SVG/Elements/SVGPolygonElement.hpp"

namespace krys::web
{
  SVGPolygonElement::SVGPolygonElement(Document &document) noexcept
      : SVGPolyElement(document, svg::ElementInterface::Polygon)
  {
  }
}
