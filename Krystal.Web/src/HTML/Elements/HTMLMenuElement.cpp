#include "Krystal.Web/HTML/Elements/HTMLMenuElement.hpp"
#include "Krystal.Web/HTML/Attributes/ReflectAttribute.hpp"

namespace krys::web
{
  HTMLMenuElement::HTMLMenuElement(Document &document) noexcept
      : HTMLElement(document, html::HTMLElementInterface::Menu)
  {
  }

#pragma region HTMLMenuElement (Obsolete methods)

  bool HTMLMenuElement::Compact() const noexcept
  {
    return html::Reflect<bool>(*this, u8"compact");
  }

  void HTMLMenuElement::Compact(bool value) noexcept
  {
    html::Reflect<bool>(*this, u8"compact", krys::move(value));
  }

#pragma endregion
}
