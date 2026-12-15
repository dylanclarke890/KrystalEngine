#include "Krystal.Web/HTML/Elements/HTMLSpanElement.hpp"

namespace krys::web
{
  HTMLSpanElement::HTMLSpanElement(Document &document) noexcept
      : HTMLElement(document, html::HTMLElementInterface::Span)
  {
  }
}
