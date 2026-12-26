#include "Krystal.Web/HTML/Elements/HTMLFormControlElement.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Resolution/Invalidation/PseudoClassChangeInvalidation.hpp"
#include "Krystal.Web/CSS/Resolution/PostResolutionCallbacks.hpp"
#include "Krystal.Web/DOM/Events/EventDispatcher.hpp"
#include "Krystal.Web/DOM/Events/EventNames.hpp"
#include "Krystal.Web/DOM/Events/ScopedEventQueue.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/HTML/Attributes/EnumeratedAttributes.hpp"
#include "Krystal.Web/HTML/Attributes/ReflectAttribute.hpp"
#include "Krystal.Web/HTML/CustomElements/CustomElementReactionQueue.hpp"
#include "Krystal.Web/HTML/Elements/HTMLButtonElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Interaction/PopoverData.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"

namespace krys::web
{
  template <>
  struct html::EnumeratedAttributeTraits<"popovertargetaction", HTMLFormControlElement>
  {
    using State = html::PopoverTargetActionAttributeState;
    static inline const html::KeywordStateMapping<State> StateMappings[] = {
      {u8"toggle", State::Toggle}, {u8"show", State::Show}, {u8"hide", State::Hide}};

    constexpr static State MissingValueDefault = State::Toggle;
    constexpr static State InvalidValueDefault = State::Toggle;
  };

  HTMLFormControlElement::HTMLFormControlElement(Document &document, html::HTMLElementInterface interface,
                                                 html::HTMLElementFlags flags) noexcept
      : HTMLElement(document, interface, flags, dom::NodeFlag::HasCustomStyleResolveCallbacks)
  {
  }

  void HTMLFormControlElement::DidAttachRenderers() noexcept
  {
    // The renderer takes the element's state once it's made.
    if (auto *renderer = Renderer())
    {
      renderer->UpdateFromElement();
    }
  }

  void HTMLFormControlElement::DidRecalcStyle(EnumSet<css::StyleChange>) noexcept
  {
    // The renderer takes the element's state after style resolution: doing so can change the selection,
    // which lays out.
    if (Renderer())
    {
      css::DeprecatedQueuePostResolutionCallback(
        [element = ShareRef(*this)]
        {
          if (auto *renderer = element->Renderer())
          {
            renderer->UpdateFromElement();
          }
        });
    }
  }

  HTMLFormControlElement::~HTMLFormControlElement() noexcept
  {
    ClearForm();
  }

  void HTMLFormControlElement::DispatchBlurEvent(EventTarget *relatedTarget) noexcept
  {
    HTMLElement::DispatchBlurEvent(relatedTarget);
    HideVisibleValidationMessage();
  }

  bool HTMLFormControlElement::FormNoValidate() const noexcept
  {
    return HasAttribute(u8"formnovalidate");
  }

  void HTMLFormControlElement::OnInsert() noexcept
  {
    HTMLElement::OnInsert();
    if (auto *parent = ParentNode())
    {
      html::ValidatedFormListedElement::InsertedIntoAncestor(IsConnected(), *parent);
    }
  }

  void HTMLFormControlElement::OnPostConnection() noexcept
  {
    HTMLElement::OnPostConnection();
    html::ValidatedFormListedElement::DidFinishInsertingNode();
  }

  void HTMLFormControlElement::OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept
  {
    HTMLElement::OnRemove(isSubtreeRoot, oldAncestor);
    html::ValidatedFormListedElement::RemovedFromAncestor(oldAncestor.IsConnected(), oldAncestor);
  }

  void HTMLFormControlElement::OnMove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept
  {
    HTMLElement::OnMove(isSubtreeRoot, oldAncestor);

    // A move is a removal and an insertion that keep the element connected.
    html::ValidatedFormListedElement::RemovedFromAncestor(false, oldAncestor);
    if (auto *parent = ParentNode())
    {
      html::ValidatedFormListedElement::InsertedIntoAncestor(IsConnected(), *parent);
    }
    if (IsConnected())
    {
      html::ValidatedFormListedElement::DidFinishInsertingNode();
    }
  }

  void HTMLFormControlElement::OnAdopt(Document &oldDocument) noexcept
  {
    HTMLElement::OnAdopt(oldDocument);
    html::ValidatedFormListedElement::DidMoveToNewDocument();
  }

  void HTMLFormControlElement::OnAttributeChanged(const DOMStringAtom &localName,
                                                  Maybe<DOMStringView> oldValue, Maybe<DOMStringView> value,
                                                  const DOMStringAtom &namespaceURI) noexcept
  {
    HTMLElement::OnAttributeChanged(localName, oldValue, value, namespaceURI);
    if (namespaceURI != null)
    {
      return;
    }

    if (localName == u8"required")
    {
      bool newRequired = value.has_value();
      if (_isRequired != newRequired)
      {
        css::PseudoClassChangeInvalidation requiredInvalidation(
          *this, {
                   {css::SelectorPseudoClass::Required, newRequired},
                   {css::SelectorPseudoClass::Optional, !newRequired},
                 });
        _isRequired = newRequired;
        RequiredStateChanged();
      }
    }
    else
    {
      html::ValidatedFormListedElement::ParseAttribute(localName, value);
    }
  }

  void HTMLFormControlElement::DisabledStateChanged() noexcept
  {
    html::ValidatedFormListedElement::DisabledStateChanged();
    if (auto *renderer = Renderer();
        renderer && css::computed::IsNativeAppearance(renderer->Style().UsedAppearance()))
    {
      ReportLayoutChange(dom::LayoutMark::NeedsRepaint);
    }
  }

  void HTMLFormControlElement::RequiredStateChanged() noexcept
  {
    UpdateValidity();
  }

  void HTMLFormControlElement::SetChangedSinceLastFormControlChangeEvent(bool changed) noexcept
  {
    _wasChangedSinceLastFormControlChangeEvent = changed;
  }

  void HTMLFormControlElement::DispatchChangeEvent() noexcept
  {
    dom::ScopedEventQueue::DispatchOrQueue(Event::Create(event_names::Change, true, false), ShareRef(*this));
  }

  void HTMLFormControlElement::DispatchCancelEvent() noexcept
  {
    auto event = Event::Create(event_names::Cancel, true, false);
    (void)dom::EventDispatcher::DispatchToTarget(*event, this);
  }

  void HTMLFormControlElement::DispatchFormControlChangeEvent() noexcept
  {
    DispatchChangeEvent();
    SetChangedSinceLastFormControlChangeEvent(false);
    SetInteractedWithSinceLastFormSubmitEvent(true);
  }

  void HTMLFormControlElement::DispatchFormControlInputEvent() noexcept
  {
    SetChangedSinceLastFormControlChangeEvent(true);
    dom::ScopedEventQueue::DispatchOrQueue(Event::Create(event_names::Input, true, false, true),
                                           ShareRef(*this));
  }

  Maybe<DOMString> HTMLFormControlElement::ResultForDialogSubmit() const noexcept
  {
    return GetAttribute(u8"value");
  }

  // https://html.spec.whatwg.org/multipage/popover.html#popover-target-element
  RefPtr<HTMLElement> HTMLFormControlElement::PopoverTargetElement() const noexcept
  {
    // 1. If node is not a button, then return null.
    if (auto *inputElement = DynamicDowncast<HTMLInputElement>(*this))
    {
      if (!inputElement->IsTextButton() && !inputElement->IsImageButton())
      {
        return nullptr;
      }
    }
    else if (!Is<HTMLButtonElement>(*this))
    {
      return nullptr;
    }

    // 2. If node is disabled, then return null.
    if (IsDisabledFormControl())
    {
      return nullptr;
    }

    // 3. If node has a form owner and node is a submit button, then return null.
    if (Form() && IsSubmitButton())
    {
      return nullptr;
    }

    // 4. Let popoverElement be node's resolved popovertarget target element.
    // 5. If popoverElement is null, then return null.
    // 6. If popoverElement's popover attribute is in the No Popover state, then return null.
    // 7. Return popoverElement.
    RefPtr<web::Element> element = ResolvedElementForAttribute(u8"popovertarget");
    auto *popover = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
    if (popover && popover->GetPopoverState() != html::PopoverState::None)
    {
      return ShareRefPtr(popover);
    }
    return nullptr;
  }

  RefPtr<web::Element> HTMLFormControlElement::PopoverTargetElementForBindings() const noexcept
  {
    // The getter steps are to return the result of running this's get the unresolved popovertarget target
    // element (a host, not what its reference target names).
    return ElementForAttributeInternal(u8"popovertarget");
  }

  void HTMLFormControlElement::PopoverTargetElementForBindings(web::Element *element) noexcept
  {
    html::CEReactionsScope ceReactions;
    SetElementAttribute(u8"popovertarget", element);
  }

  // https://html.spec.whatwg.org/multipage/popover.html#dom-popovertargetaction
  // The popoverTargetAction IDL attribute must reflect the popovertargetaction attribute, limited to only
  // known values.
  DOMString HTMLFormControlElement::PopoverTargetAction() const noexcept
  {
    return html::ReflectEnumerated<"popovertargetaction", HTMLFormControlElement>(*this);
  }

  void HTMLFormControlElement::PopoverTargetAction(DOMString value) noexcept
  {
    html::CEReactionsScope ceReactions;
    html::Reflect<DOMString>(*this, u8"popovertargetaction", krys::move(value));
  }

  // https://html.spec.whatwg.org/multipage/popover.html#popover-target-attribute-activation-behavior
  void HTMLFormControlElement::HandlePopoverTargetAction(EventTarget *eventTarget) noexcept
  {
    // 1. Let popover be node's popover target element.
    // 2. If popover is null, then return.
    RefPtr<HTMLElement> popover = PopoverTargetElement();
    if (!popover)
    {
      return;
    }
    krys_debug_assert(popover->GetPopoverData());

    // 3. If eventTarget is a shadow-including inclusive descendant of popover and popover is a
    //    shadow-including descendant of node, then return.
    if (auto *eventTargetNode = DynamicDowncast<Node>(eventTarget);
        eventTargetNode && dom::TreeQueries::IsShadowIncludingInclusiveDescendant(*eventTargetNode, *popover)
        && dom::TreeQueries::IsShadowIncludingDescendant(*popover, *this))
    {
      return;
    }

    auto action = html::EnumeratedAttribute<"popovertargetaction", HTMLFormControlElement>::ResolveState(
      GetAttribute(u8"popovertargetaction"));
    // 4. If node's popovertargetaction attribute is in the show state and popover's popover visibility state
    //    is showing, then return.
    if (action == html::PopoverTargetActionAttributeState::Show && popover->IsPopoverShowing())
    {
      return;
    }
    // 5. If node's popovertargetaction attribute is in the hide state and popover's popover visibility state
    //    is hidden, then return.
    if (action == html::PopoverTargetActionAttributeState::Hide && !popover->IsPopoverShowing())
    {
      return;
    }

    // 6. If popover's popover visibility state is showing, then run the hide popover algorithm given popover,
    //    true, true, false, and node.
    if (popover->IsPopoverShowing())
    {
      (void)popover->HidePopoverInternal(html::FocusPreviousElement::Yes, html::FireEvents::Yes, false, this);
    }
    // 7. Otherwise:
    // 7a. Let validity be the result of running check popover validity given popover, false, and null. If
    //     this throws an exception, catch it, and let validity be false.
    // 7b. If validity is true, then run show popover given popover, false, and node.
    // (Show popover checks the validity first, and doesn't throw.)
    else
    {
      (void)popover->ShowPopoverInternal(this, false);
    }
  }
}
