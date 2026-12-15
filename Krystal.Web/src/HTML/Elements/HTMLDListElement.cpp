#include "Krystal.Web/HTML/Elements/HTMLDListElement.hpp"
#include "Krystal.Web/HTML/Attributes/ReflectAttribute.hpp"

namespace krys::web
{
  HTMLDListElement::HTMLDListElement(Document &document) noexcept
      : HTMLElement(document, html::HTMLElementInterface::DList)
  {
  }

#pragma region HTMLDListElement (Obsolete methods)

  bool HTMLDListElement::Compact() const noexcept
  {
    return html::Reflect<bool>(*this, u8"compact");
  }

  void HTMLDListElement::Compact(bool value) noexcept
  {
    html::Reflect<bool>(*this, u8"compact", krys::move(value));
  }

#pragma endregion
}
