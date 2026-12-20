#include "Krystal.Web/SVG/Elements/SVGStyleElement.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSStyleSheet.hpp"
#include "Krystal.Web/CSS/MediaQueries/MediaQueryParser.hpp"
#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Web/DOM/Events/EventDispatcher.hpp"
#include "Krystal.Web/DOM/Events/EventNames.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/HTML/Attributes/ReflectAttribute.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGStyleElement::SVGStyleElement(Document &document) noexcept
      : SVGElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::Style)
  {
  }

  SVGStyleElement::~SVGStyleElement() noexcept
  {
    _styleSheetOwner.ClearDocumentData(*this);
  }

#pragma region SVGStyleElement

  DOMString SVGStyleElement::Type() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"type").value_or(u8"");
  }

  void SVGStyleElement::Type(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"type", krys::move(value));
  }

  DOMString SVGStyleElement::Media() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"media").value_or(u8"");
  }

  void SVGStyleElement::Media(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"media", krys::move(value));
  }

  DOMString SVGStyleElement::Title() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"title").value_or(u8"");
  }

  void SVGStyleElement::Title(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"title", krys::move(value));
  }

  bool SVGStyleElement::Disabled() const noexcept
  {
    // 1. If this does not have an associated CSS style sheet, return false.
    // 2. If this's associated CSS style sheet's disabled flag is set, return true.
    // 3. Return false.
    auto *sheet = Sheet();
    return sheet && sheet->Disabled();
  }

  void SVGStyleElement::Disabled(bool value) noexcept
  {
    // 1. If this does not have an associated CSS style sheet, return.
    // 2. If the given value is true, set this's associated CSS style sheet's disabled flag. Otherwise, unset
    //    this's associated CSS style sheet's disabled flag.
    if (auto *sheet = Sheet())
    {
      sheet->SetDisabled(value);
    }
  }

#pragma endregion

  void SVGStyleElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                         Maybe<DOMStringView> value) noexcept
  {
    auto newValue = value ? DOMStringAtom(*value) : null;
    if (name == SVGNames::TitleAttr())
    {
      // A sheet in a shadow tree has no title, as it can't be an alternative style sheet.
      if (auto *sheet = Sheet(); sheet && !dom::TreeQueries::IsInShadowTree(*this))
      {
        sheet->SetTitle(newValue.ToString());
      }
    }
    else if (name == SVGNames::TypeAttr())
    {
      // The type decides whether there's a sheet at all, so it's made again.
      _styleSheetOwner.SetContentType(newValue);
      _styleSheetOwner.ChildrenChanged(*this);
      if (auto *scope = _styleSheetOwner.TreeScopeStyle())
      {
        scope->DidChangeStyleSheetContents();
      }
    }
    else if (name == SVGNames::MediaAttr())
    {
      _styleSheetOwner.SetMedia(newValue);
      if (auto *sheet = Sheet())
      {
        sheet->SetMediaQueries(
          css::mq::MediaQueryParser::Parse(newValue.View(), NodeDocument().CssParserContext()));
        if (auto *scope = _styleSheetOwner.TreeScopeStyle())
        {
          scope->DidChangeStyleSheetContents();
        }
      }
      else
      {
        _styleSheetOwner.ChildrenChanged(*this);
      }
    }
    SVGElement::AttributeChanged(name, oldValue, value);
  }

  void SVGStyleElement::OnInsert() noexcept
  {
    SVGElement::OnInsert();
    if (IsConnected())
    {
      _styleSheetOwner.InsertedIntoDocument(*this);
    }
  }

  void SVGStyleElement::OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept
  {
    SVGElement::OnRemove(isSubtreeRoot, oldAncestor);
    if (oldAncestor.IsConnected())
    {
      _styleSheetOwner.RemovedFromDocument(*this);
    }
  }

  void SVGStyleElement::OnChildrenChanged() noexcept
  {
    SVGElement::OnChildrenChanged();
    _styleSheetOwner.ChildrenChanged(*this);
  }

  void SVGStyleElement::FinishParsingChildren() noexcept
  {
    _styleSheetOwner.FinishParsingChildren(*this);
    SVGElement::FinishParsingChildren();
  }

  void SVGStyleElement::NotifyLoadedSheetAndAllCriticalSubresources(bool errorOccurred) noexcept
  {
    // As in Chrome: an `error` event when a critical subresource (an `@import`) failed to load, and no `load`
    // event otherwise.
    if (!errorOccurred)
    {
      return;
    }
    html::EventLoop::Current().QueueTask(html::TaskSource::Networking, NodeDocument(),
                                         [element = ShareRef(*this)]
                                         { dom::EventDispatcher::FireEvent(event_names::Error, *element); });
  }
}
