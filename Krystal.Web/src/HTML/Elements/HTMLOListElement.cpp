#include "Krystal.Web/HTML/Elements/HTMLOListElement.hpp"
#include "Krystal.Web/DOM/Types/LayoutMark.hpp"
#include "Krystal.Web/HTML/Attributes/ReflectAttribute.hpp"
#include "Krystal.Web/HTML/Microsyntaxes/Numbers.hpp"
#include "Krystal.Web/Rendering/GeneratedContent/RenderListItem.hpp"

namespace krys::web
{
  HTMLOListElement::HTMLOListElement(Document &document) noexcept
      : HTMLElement(document, html::HTMLElementInterface::OList)
  {
  }

#pragma region HTMLOListElement

  uint32 HTMLOListElement::ItemCount() const noexcept
  {
    if (!_itemCount)
    {
      _itemCount = RenderListItem::ItemCountForOrderedList(*this);
    }
    return *_itemCount;
  }

  bool HTMLOListElement::Reversed() const noexcept
  {
    return html::Reflect<bool>(*this, u8"reversed");
  }

  void HTMLOListElement::Reversed(bool value) noexcept
  {
    html::Reflect<bool>(*this, u8"reversed", krys::move(value));
  }

  int32 HTMLOListElement::Start() const noexcept
  {
    return html::Reflect<int32, html::ReflectDefault<int32>(1)>(*this, u8"start");
  }

  void HTMLOListElement::Start(int32 value) noexcept
  {
    html::Reflect<int32>(*this, u8"start", krys::move(value));
  }

  DOMString HTMLOListElement::Type() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"type").value_or(u8"");
  }

  void HTMLOListElement::Type(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"type", krys::move(value));
  }

#pragma endregion

#pragma region HTMLOListElement (Obsolete methods)

  bool HTMLOListElement::Compact() const noexcept
  {
    return html::Reflect<bool>(*this, u8"compact");
  }

  void HTMLOListElement::Compact(bool value) noexcept
  {
    html::Reflect<bool>(*this, u8"compact", krys::move(value));
  }

#pragma endregion

  void HTMLOListElement::OnAttributeChanged(const DOMStringAtom &localName, Maybe<DOMStringView> oldValue,
                                            Maybe<DOMStringView> value,
                                            const DOMStringAtom &namespaceURI) noexcept
  {
    if (namespaceURI == null)
    {
      if (localName == u8"start")
      {
        auto oldStart = StartValue();
        _start = null;
        if (value)
        {
          if (auto parsed = html::Numbers::ParseInteger(*value);
              parsed.Success() && parsed.Value >= std::numeric_limits<int32>::min()
              && parsed.Value <= std::numeric_limits<int32>::max())
          {
            _start = static_cast<int32>(parsed.Value);
          }
        }
        if (oldStart != StartValue())
        {
          RenderListItem::UpdateItemValuesForOrderedList(*this);
          MarkForLayout(dom::LayoutMark::NeedsBoxes);
        }
      }
      else if (localName == u8"reversed")
      {
        bool reversed = value.has_value();
        if (reversed != _isReversed)
        {
          _isReversed = reversed;
          RenderListItem::UpdateItemValuesForOrderedList(*this);
          MarkForLayout(dom::LayoutMark::NeedsBoxes);
        }
      }
    }

    HTMLElement::OnAttributeChanged(localName, oldValue, value, namespaceURI);
  }

  bool HTMLOListElement::HasPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                                            const DOMStringAtom &namespaceURI) const noexcept
  {
    if (namespaceURI == null && (localName == u8"type"))
    {
      return true;
    }
    return HTMLElement::HasPresentationalHintsForAttribute(localName, namespaceURI);
  }

  void HTMLOListElement::CollectPresentationalHintsForAttribute(const DOMStringAtom &localName,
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
      return;
    }
    HTMLElement::CollectPresentationalHintsForAttribute(localName, namespaceURI, value, style);
  }
}
