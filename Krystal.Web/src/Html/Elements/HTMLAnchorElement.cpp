#include "Krystal.Web/Html/Elements/HTMLAnchorElement.hpp"
#include "Krystal.Web/Css/Modules/Selectors/SelectorCheckerTestFunctions.hpp"
#include "Krystal.Web/Dom/Collections/DOMTokenList.hpp"
#include "Krystal.Web/Dom/Events/EventNames.hpp"
#include "Krystal.Web/Dom/Nodes/Algorithms/ElementAlgorithms.hpp"
#include "Krystal.Web/Dom/Nodes/Algorithms/NodeAlgorithms.hpp"
#include "Krystal.Web/Dom/Nodes/Algorithms/TextAlgorithms.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Html/Attributes/ReflectAttribute.hpp"
#include "Krystal.Web/Html/CustomElements/CustomElementReactionQueue.hpp"
#include "Krystal.Web/Html/Elements/Algorithms/HyperlinkAlgorithms.hpp"
#include "Krystal.Web/Html/Mixins/HyperlinkElementUtils.hpp"
#include "Krystal.Web/Input/PointerEvents/MouseEvent.hpp"
#include "Krystal.Web/Page/Settings.hpp"

#include "Krystal.Core/Strings/ASCII.hpp"

namespace krys::web
{
  HTMLAnchorElement::HTMLAnchorElement(Document &document) noexcept
      : HTMLElement(document, html::HTMLElementInterface::Anchor)
  {
    _eventTargetFlags.Add(dom::EventTargetFlag::HasActivationBehavior);
  }

  HTMLAnchorElement::~HTMLAnchorElement() noexcept = default;

#pragma region HTMLAnchorElement

  DOMString HTMLAnchorElement::Download() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"download").value_or(u8"");
  }

  void HTMLAnchorElement::Download(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"download", krys::move(value));
  }

  USVString HTMLAnchorElement::Ping() const noexcept
  {
    return html::Reflect<USVString>(*this, u8"ping");
  }

  void HTMLAnchorElement::Ping(USVString value) noexcept
  {
    return html::Reflect<USVString>(*this, u8"ping", krys::move(value));
  }

  DOMString HTMLAnchorElement::Rel() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"rel").value_or(u8"");
  }

  void HTMLAnchorElement::Rel(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"rel", krys::move(value));
  }

  DOMTokenList &HTMLAnchorElement::RelList() noexcept
  {
    if (!_relList)
    {
      _relList = DOMTokenList::Create(*this, u8"rel",
                                      [](Document &, DOMStringView token)
                                      {
                                        return text::IsASCIICaselessEqual(token, u8"noreferrer")
                                               || text::IsASCIICaselessEqual(token, u8"noopener")
                                               || text::IsASCIICaselessEqual(token, u8"opener");
                                      });
    }

    return *_relList;
  }

  DOMString HTMLAnchorElement::Text() const noexcept
  {
    return dom::TextAlgorithms::DescendantTextContent(*this);
  }

  ExceptionOr<void> HTMLAnchorElement::Text(DOMString value) noexcept
  {
    html::CEReactionsScope ceReactions;
    return dom::NodeAlgorithms::StringReplaceAll(krys::move(value), *this);
  }

  DOMString HTMLAnchorElement::ReferrerPolicy() const noexcept
  {
    return html::ReflectEnumerated<"referrerpolicy">(*this);
  }

  void HTMLAnchorElement::ReferrerPolicy(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"referrerpolicy", krys::move(value));
  }

#pragma endregion

#pragma region HTMLAnchorElement (Obsolete methods)

  DOMString HTMLAnchorElement::Coords() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"coords").value_or(u8"");
  }

  void HTMLAnchorElement::Coords(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"coords", krys::move(value));
  }

  DOMString HTMLAnchorElement::Charset() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"charset").value_or(u8"");
  }

  void HTMLAnchorElement::Charset(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"charset", krys::move(value));
  }

  DOMString HTMLAnchorElement::Name() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"name").value_or(u8"");
  }

  void HTMLAnchorElement::Name(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"name", krys::move(value));
  }

  DOMString HTMLAnchorElement::Rev() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"rev").value_or(u8"");
  }

  void HTMLAnchorElement::Rev(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"rev", krys::move(value));
  }

  DOMString HTMLAnchorElement::Shape() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"shape").value_or(u8"");
  }

  void HTMLAnchorElement::Shape(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"shape", krys::move(value));
  }

#pragma endregion

#pragma region HyperlinkElementUtils Mixin

  USVString HTMLAnchorElement::Origin() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::Origin(*this);
  }

  USVString HTMLAnchorElement::Protocol() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::Protocol(*this);
  }

  void HTMLAnchorElement::Protocol(DOMStringView value) noexcept
  {
    html::mixins::HyperlinkElementUtils::Protocol(*this, value);
  }

  USVString HTMLAnchorElement::Username() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::Username(*this);
  }

  void HTMLAnchorElement::Username(DOMStringView user) noexcept
  {
    html::mixins::HyperlinkElementUtils::Username(*this, user);
  }

  USVString HTMLAnchorElement::Password() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::Password(*this);
  }

  void HTMLAnchorElement::Password(DOMStringView password) noexcept
  {
    html::mixins::HyperlinkElementUtils::Password(*this, password);
  }

  USVString HTMLAnchorElement::Host() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::Host(*this);
  }

  void HTMLAnchorElement::Host(DOMStringView value) noexcept
  {
    html::mixins::HyperlinkElementUtils::Host(*this, value);
  }

  USVString HTMLAnchorElement::Hostname() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::Hostname(*this);
  }

  void HTMLAnchorElement::Hostname(DOMStringView host) noexcept
  {
    html::mixins::HyperlinkElementUtils::Hostname(*this, host);
  }

  USVString HTMLAnchorElement::Port() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::Port(*this);
  }

  void HTMLAnchorElement::Port(DOMStringView value) noexcept
  {
    html::mixins::HyperlinkElementUtils::Port(*this, value);
  }

  USVString HTMLAnchorElement::Pathname() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::Pathname(*this);
  }

  void HTMLAnchorElement::Pathname(DOMStringView value) noexcept
  {
    html::mixins::HyperlinkElementUtils::Pathname(*this, value);
  }

  USVString HTMLAnchorElement::Search() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::Search(*this);
  }

  void HTMLAnchorElement::Search(DOMStringView value) noexcept
  {
    html::mixins::HyperlinkElementUtils::Search(*this, value);
  }

  USVString HTMLAnchorElement::Hash() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::Hash(*this);
  }

  void HTMLAnchorElement::Hash(DOMStringView value) noexcept
  {
    html::mixins::HyperlinkElementUtils::Hash(*this, value);
  }

  DOMString HTMLAnchorElement::HrefLang() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::HrefLang(*this);
  }

  void HTMLAnchorElement::HrefLang(DOMString value) noexcept
  {
    html::mixins::HyperlinkElementUtils::HrefLang(*this, krys::move(value));
  }

  DOMString HTMLAnchorElement::Type() const noexcept
  {
    return html::mixins::HyperlinkElementUtils::Type(*this);
  }

  void HTMLAnchorElement::Type(DOMString value) noexcept
  {
    html::mixins::HyperlinkElementUtils::Type(*this, krys::move(value));
  }

#pragma endregion

#pragma region HTMLHyperlinkElementUtils Mixin

  USVString HTMLAnchorElement::Href() const noexcept
  {
    return html::ReflectUrl<USVString>(*this, u8"href");
  }

  void HTMLAnchorElement::Href(USVString value) noexcept
  {
    html::ReflectUrl<USVString>(*this, u8"href", krys::move(value));
  }

  USVString HTMLAnchorElement::ToString() const noexcept
  {
    return Href();
  }

  DOMString HTMLAnchorElement::Target() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"target").value_or(u8"");
  }

  void HTMLAnchorElement::Target(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"target", krys::move(value));
  }

#pragma endregion

  bool HTMLAnchorElement::CanStartSelection() const noexcept
  {
    if (!css::IsLink(*this))
    {
      return HTMLElement::CanStartSelection();
    }
    return HasEditableStyle();
  }

  namespace
  {
    KRYS_NODISCARD bool IsShiftKeyDown(const Event &event) noexcept
    {
      const auto *mouseEvent = DynamicDowncast<MouseEvent>(event);
      return mouseEvent && mouseEvent->ShiftKey();
    }
  }

  void HTMLAnchorElement::ActivationBehavior(Event &event) noexcept
  {
    if (!TreatLinkAsLive(IsShiftKeyDown(event)))
    {
      return;
    }
    html::HyperlinkAlgorithms::ActivationBehavior(*this, event);
  }

  void HTMLAnchorElement::DefaultEventHandler(Event &event) noexcept
  {
    if (css::IsLink(*this))
    {
      // The shift key at the press is kept for the drag it may start; a drag comes after the mouse leaves, so
      // it's cleared when the mouse comes over the link again.
      if (event.Type() == event_names::MouseDown)
      {
        _wasShiftKeyDownOnMouseDown = IsShiftKeyDown(event);
      }
      else if (event.Type() == event_names::MouseOver)
      {
        _wasShiftKeyDownOnMouseDown = false;
      }

      if (Focused() && html::HyperlinkAlgorithms::IsEnterKeyKeydownEvent(event) && TreatLinkAsLive(false))
      {
        event.SetDefaultHandled();
        (void)DispatchSimulatedClick(&event);
        return;
      }

      // A click is followed as the activation behaviour; other buttons' clicks (the middle button opening the
      // link elsewhere) are followed here, and the host decides from the button.
      if (event.Type() == event_names::AuxClick && MouseEvent::CanTriggerActivationBehavior(event)
          && TreatLinkAsLive(IsShiftKeyDown(event)))
      {
        html::HyperlinkAlgorithms::FollowTheHyperlink(*this, event);
        return;
      }
    }

    HTMLElement::DefaultEventHandler(event);
  }

  bool HTMLAnchorElement::TreatLinkAsLive(bool shiftKey) const noexcept
  {
    return !HasEditableStyle()
           || IsEditableLinkLive(NodeDocument().GetSettings().EditableLinkBehavior, shiftKey);
  }

  bool HTMLAnchorElement::IsLiveLink() const noexcept
  {
    return css::IsLink(*this) && TreatLinkAsLive(_wasShiftKeyDownOnMouseDown);
  }

  bool HTMLAnchorElement::IsInteractiveContent() const noexcept
  {
    return css::IsLink(*this);
  }

  void HTMLAnchorElement::OnAttributeChanged(const DOMStringAtom &localName, Maybe<DOMStringView> oldValue,
                                             Maybe<DOMStringView> value,
                                             const DOMStringAtom &namespaceURI) noexcept
  {
    HTMLElement::OnAttributeChanged(localName, oldValue, value, namespaceURI);
    if (namespaceURI == null && localName == u8"rel" && _relList)
    {
      _relList->AssociatedAttributeValueChanged();
    }
  }
}
