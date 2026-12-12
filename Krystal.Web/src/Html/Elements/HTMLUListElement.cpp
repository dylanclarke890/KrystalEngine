#include "Krystal.Web/Html/Elements/HTMLUListElement.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Web/Html/Attributes/ReflectAttribute.hpp"

namespace krys::web
{
  HTMLUListElement::HTMLUListElement(Document &document) noexcept
      : HTMLElement(document, html::HTMLElementInterface::UList)
  {
  }

#pragma region HTMLUListElement (Obsolete methods)

  bool HTMLUListElement::Compact() const noexcept
  {
    return html::Reflect<bool>(*this, u8"compact");
  }

  void HTMLUListElement::Compact(bool value) noexcept
  {
    html::Reflect<bool>(*this, u8"compact", krys::move(value));
  }

  DOMString HTMLUListElement::Type() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"type").value_or(u8"");
  }

  void HTMLUListElement::Type(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"type", krys::move(value));
  }

#pragma endregion

  bool HTMLUListElement::HasPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                                            const DOMStringAtom &namespaceURI) const noexcept
  {
    if (namespaceURI == null && (localName == u8"type"))
    {
      return true;
    }
    return HTMLElement::HasPresentationalHintsForAttribute(localName, namespaceURI);
  }

  void HTMLUListElement::CollectPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                                                const DOMStringAtom &namespaceURI,
                                                                DOMStringView value,
                                                                css::MutableStyleProperties &style) noexcept
  {
    if (namespaceURI != null)
    {
      HTMLElement::CollectPresentationalHintsForAttribute(localName, namespaceURI, value, style);
      return;
    }
    if (localName == u8"type")
    {
      {
        auto valueLowerCase = text::ToASCIILower(value);
        if (valueLowerCase == u8"disc")
        {
          AddPropertyToPresentationalHintStyle(style, css::PropertyId::ListStyleType, css::KeywordId::Disc);
        }
        else if (valueLowerCase == u8"circle")
        {
          AddPropertyToPresentationalHintStyle(style, css::PropertyId::ListStyleType, css::KeywordId::Circle);
        }
        else if (valueLowerCase == u8"square")
        {
          AddPropertyToPresentationalHintStyle(style, css::PropertyId::ListStyleType, css::KeywordId::Square);
        }
        else if (valueLowerCase == u8"none")
        {
          AddPropertyToPresentationalHintStyle(style, css::PropertyId::ListStyleType, css::KeywordId::None);
        }
      }
      return;
    }
    HTMLElement::CollectPresentationalHintsForAttribute(localName, namespaceURI, value, style);
  }
}
