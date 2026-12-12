#include "Krystal.Web/Html/Elements/HTMLLIElement.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Web/Html/Attributes/ReflectAttribute.hpp"
#include "Krystal.Web/Html/Microsyntaxes/Numbers.hpp"
#include "string"

namespace krys::web
{
  HTMLLIElement::HTMLLIElement(Document &document) noexcept
      : HTMLElement(document, html::HTMLElementInterface::LI)
  {
  }

#pragma region HTMLLIElement

  int32 HTMLLIElement::Value() const noexcept
  {
    return html::Reflect<int32>(*this, u8"value");
  }

  void HTMLLIElement::Value(int32 value) noexcept
  {
    html::Reflect<int32>(*this, u8"value", krys::move(value));
  }

#pragma endregion

#pragma region HTMLLIElement (Obsolete methods)

  DOMString HTMLLIElement::Type() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"type").value_or(u8"");
  }

  void HTMLLIElement::Type(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"type", krys::move(value));
  }

#pragma endregion

  bool HTMLLIElement::HasPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                                         const DOMStringAtom &namespaceURI) const noexcept
  {
    if (namespaceURI == null && (localName == u8"type" || localName == u8"value"))
    {
      return true;
    }
    return HTMLElement::HasPresentationalHintsForAttribute(localName, namespaceURI);
  }

  void HTMLLIElement::CollectPresentationalHintsForAttribute(const DOMStringAtom &localName,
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
      if (value == u8"a")
      {
        AddPropertyToPresentationalHintStyle(style, css::PropertyId::ListStyleType,
                                             css::KeywordId::LowerAlpha);
      }
      else if (value == u8"A")
      {
        AddPropertyToPresentationalHintStyle(style, css::PropertyId::ListStyleType,
                                             css::KeywordId::UpperAlpha);
      }
      else if (value == u8"i")
      {
        AddPropertyToPresentationalHintStyle(style, css::PropertyId::ListStyleType,
                                             css::KeywordId::LowerRoman);
      }
      else if (value == u8"I")
      {
        AddPropertyToPresentationalHintStyle(style, css::PropertyId::ListStyleType,
                                             css::KeywordId::UpperRoman);
      }
      else if (value == u8"1")
      {
        AddPropertyToPresentationalHintStyle(style, css::PropertyId::ListStyleType, css::KeywordId::Decimal);
      }
      else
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
    if (localName == u8"value")
    {
      if (auto parsedValue = html::Numbers::ParseInteger(value);
          parsedValue.Success() && parsedValue.Value >= std::numeric_limits<int32>::min()
          && parsedValue.Value <= std::numeric_limits<int32>::max())
      {
        auto counter = CSSOMString(u8"list-item ");
        counter += CSSOMString(reinterpret_cast<const char8 *>(std::to_string(parsedValue.Value).c_str()));
        AddPropertyToPresentationalHintStyle(style, css::PropertyId::CounterSet, counter);
      }
      return;
    }
    HTMLElement::CollectPresentationalHintsForAttribute(localName, namespaceURI, value, style);
  }
}
