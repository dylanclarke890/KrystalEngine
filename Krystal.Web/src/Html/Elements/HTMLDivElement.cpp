#include "Krystal.Web/Html/Elements/HTMLDivElement.hpp"
#include "Krystal.Web/Html/Attributes/ReflectAttribute.hpp"
#include "Krystal.Web/Infra/StringAlgorithms.hpp"

namespace krys::web
{
  HTMLDivElement::HTMLDivElement(Document &document) noexcept
      : HTMLElement(document, html::HTMLElementInterface::Div, u8"div", {}, dom::NodeFlags {})
  {
  }

#pragma region HTMLDivElement (Obsolete methods)

  DOMString HTMLDivElement::Align() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"align").value_or(u8"");
  }

  void HTMLDivElement::Align(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"align", krys::move(value));
  }

#pragma endregion

  HTMLDivElement::HTMLDivElement(Document &document, dom::NodeFlags nodeFlags) noexcept
      : HTMLElement(document, html::HTMLElementInterface::Div, u8"div", {}, nodeFlags)
  {
  }

  void HTMLDivElement::CollectPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                                              const DOMStringAtom &namespaceURI,
                                                              DOMStringView value,
                                                              css::MutableStyleProperties &style) noexcept
  {
    if (namespaceURI != null)
    {
      HTMLElement::CollectPresentationalHintsForAttribute(localName, namespaceURI, value, style);
      return;
    }
    if (localName == u8"align")
    {
      if (infra::StringAlgorithms::ASCIICaseInsensitiveMatch(value, u8"middle")
          || infra::StringAlgorithms::ASCIICaseInsensitiveMatch(value, u8"center"))
      {
        AddPropertyToPresentationalHintStyle(style, css::PropertyId::TextAlign,
                                             css::KeywordId::InternalCenter);
      }
      else if (infra::StringAlgorithms::ASCIICaseInsensitiveMatch(value, u8"left"))
      {
        AddPropertyToPresentationalHintStyle(style, css::PropertyId::TextAlign, css::KeywordId::InternalLeft);
      }
      else if (infra::StringAlgorithms::ASCIICaseInsensitiveMatch(value, u8"right"))
      {
        AddPropertyToPresentationalHintStyle(style, css::PropertyId::TextAlign,
                                             css::KeywordId::InternalRight);
      }
      else
      {
        AddPropertyToPresentationalHintStyle(style, css::PropertyId::TextAlign, value);
      }
      return;
    }
    HTMLElement::CollectPresentationalHintsForAttribute(localName, namespaceURI, value, style);
  }
}
