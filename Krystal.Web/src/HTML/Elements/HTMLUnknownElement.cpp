#include "Krystal.Web/HTML/Elements/HTMLUnknownElement.hpp"
#include "Krystal.Web/DOM/Nodes/Attr.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSlotElement.hpp"

namespace krys::web
{
  HTMLUnknownElement::HTMLUnknownElement(Document &document) noexcept
      : HTMLElement(document, html::HTMLElementInterface::Unknown, {}, dom::NodeFlag::IsUnknownElement)
  {
  }
}
