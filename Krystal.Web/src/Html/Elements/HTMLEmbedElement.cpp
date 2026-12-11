#include "Krystal.Web/Html/Elements/HTMLEmbedElement.hpp"
#include "Krystal.Web/Html/Attributes/ReflectAttribute.hpp"

namespace krys::web
{
  HTMLEmbedElement::HTMLEmbedElement(Document &document) noexcept
      : HTMLPlugInElement(document, html::HTMLElementInterface::Embed)
  {
  }

#pragma region HTMLEmbedElement

  USVString HTMLEmbedElement::Src() const noexcept
  {
    return html::ReflectUrl<USVString>(*this, u8"src");
  }

  void HTMLEmbedElement::Src(USVString value) noexcept
  {
    return html::ReflectUrl<USVString>(*this, u8"src", krys::move(value));
  }

  DOMString HTMLEmbedElement::Type() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"type").value_or(u8"");
  }

  void HTMLEmbedElement::Type(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"type", krys::move(value));
  }

  DOMString HTMLEmbedElement::Width() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"width").value_or(u8"");
  }

  void HTMLEmbedElement::Width(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"width", krys::move(value));
  }

  DOMString HTMLEmbedElement::Height() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"height").value_or(u8"");
  }

  void HTMLEmbedElement::Height(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"height", krys::move(value));
  }

#pragma endregion

#pragma region HTMLEmbedElement (Obsolete methods)

  DOMString HTMLEmbedElement::Align() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"align").value_or(u8"");
  }

  void HTMLEmbedElement::Align(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"align", krys::move(value));
  }

  DOMString HTMLEmbedElement::Name() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"name").value_or(u8"");
  }

  void HTMLEmbedElement::Name(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"name", krys::move(value));
  }

#pragma endregion
}
