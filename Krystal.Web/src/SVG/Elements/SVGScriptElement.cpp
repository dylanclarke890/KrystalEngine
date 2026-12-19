#include "Krystal.Web/SVG/Elements/SVGScriptElement.hpp"

namespace krys::web
{
  SVGScriptElement::SVGScriptElement(Document &document) noexcept
      : SVGElement(document, svg::ElementInterface::Script)
  {
  }
}
