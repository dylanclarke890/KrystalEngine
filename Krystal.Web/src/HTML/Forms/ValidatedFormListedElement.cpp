/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 1999 Antti Koivisto (koivisto@kde.org)
 *           (C) 2001 Dirk Mueller (mueller@kde.org)
 * Copyright (C) 2004-2023 Apple Inc. All rights reserved.
 *           (C) 2006 Alexey Proskuryakov (ap@nypop.com)
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/HTML/Forms/ValidatedFormListedElement.hpp"
#include "Krystal.Web/Accessibility/AXObjectCache.hpp"
#include "Krystal.Web/CSS/Resolution/Invalidation/PseudoClassChangeInvalidation.hpp"
#include "Krystal.Web/DOM/Events/EventDispatcher.hpp"
#include "Krystal.Web/DOM/Events/EventNames.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/HTML/Elements/HTMLDataListElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFieldSetElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFormElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLLegendElement.hpp"
#include "Krystal.Web/HTML/Interaction/Focus/FocusAlgorithms.hpp"
#include "Krystal.Web/Page/Clients/WebClient.hpp"
#include "Krystal.Web/Page/Frame.hpp"

namespace krys::web::html
{
  namespace
  {
    using PseudoClass = css::SelectorPseudoClass;

    void AddInvalidElementToAncestorFromInsertionPoint(const HTMLElement &element,
                                                       ContainerNode *insertionPoint) noexcept
    {
      auto *insertionPointElement = DynamicDowncast<web::Element>(insertionPoint);
      for (auto *ancestor = insertionPointElement; ancestor; ancestor = ancestor->ParentElement())
      {
        if (auto *fieldset = DynamicDowncast<HTMLFieldSetElement>(*ancestor))
        {
          fieldset->AddInvalidDescendant(element);
        }
      }
    }

    void RemoveInvalidElementToAncestorFromInsertionPoint(const HTMLElement &element,
                                                          ContainerNode *insertionPoint) noexcept
    {
      auto *insertionPointElement = DynamicDowncast<web::Element>(insertionPoint);
      for (auto *ancestor = insertionPointElement; ancestor; ancestor = ancestor->ParentElement())
      {
        if (auto *fieldset = DynamicDowncast<HTMLFieldSetElement>(*ancestor))
        {
          fieldset->RemoveInvalidDescendant(element);
        }
      }
    }
  }

  ValidatedFormListedElement::~ValidatedFormListedElement() noexcept = default;

  bool ValidatedFormListedElement::WillValidate() const noexcept
  {
    if (!_willValidateInitialized || _isInsideDataList == TriState::Indeterminate)
    {
      _willValidateInitialized = true;
      bool newWillValidate = ComputeWillValidate();
      if (_willValidate != newWillValidate)
      {
        _willValidate = newWillValidate;
      }
    }
    else
    {
      // If this fails, UpdateWillValidateAndValidity() isn't called when something that changes
      // ComputeWillValidate()'s result changes.
      krys_debug_assert(_willValidate == ComputeWillValidate());
    }
    return _willValidate;
  }

  bool ValidatedFormListedElement::ComputeWillValidate() const noexcept
  {
    if (_isInsideDataList == TriState::Indeterminate)
    {
      bool isInsideDataList = false;
      for (auto *ancestor = AsHTMLElement().ParentElement(); ancestor; ancestor = ancestor->ParentElement())
      {
        if (Is<HTMLDataListElement>(*ancestor))
        {
          isInsideDataList = true;
          break;
        }
      }
      _isInsideDataList = isInsideDataList ? TriState::True : TriState::False;
    }
    // readonly bars constraint validation for *all* <input> elements, regardless of the <input> type, for
    // compatibility.
    return _isInsideDataList == TriState::False && !IsDisabled()
           && !(_hasReadOnlyAttribute && ReadOnlyBarsFromConstraintValidation());
  }

  namespace
  {
    KRYS_NODISCARD WebClient *ValidationWebClientOf(const HTMLElement &element) noexcept
    {
      auto *frame = element.NodeDocument().Frame();
      return frame ? &frame->GetWebClient() : nullptr;
    }
  }

  void ValidatedFormListedElement::UpdateVisibleValidationMessage(HTMLElement &validationAnchor) noexcept
  {
    auto &element = AsHTMLElement();
    auto *webClient = ValidationWebClientOf(element);
    if (!webClient)
    {
      return;
    }

    // The message is hidden as soon as the user starts typing, even if a constraint is still violated.
    if (IsShowingValidationMessage())
    {
      HideVisibleValidationMessage();
      return;
    }

    DOMString message;
    if (RenderedStyleOf(element) && WillValidate())
    {
      message = ValidationMessage();
      auto first = message.find_first_not_of(u8" \t\n\f\r");
      auto last = message.find_last_not_of(u8" \t\n\f\r");
      message = first == DOMString::npos ? DOMString() : message.substr(first, last - first + 1);
    }
    if (message.empty())
    {
      HideVisibleValidationMessage();
      return;
    }

    _validationMessageAnchor = CreateWeakPtr(&validationAnchor);
    webClient->ShowValidationMessage(validationAnchor, message);
  }

  void ValidatedFormListedElement::HideVisibleValidationMessage() noexcept
  {
    auto *anchor = _validationMessageAnchor.get();
    auto *webClient = ValidationWebClientOf(AsHTMLElement());
    if (anchor && webClient)
    {
      webClient->HideValidationMessage(*anchor);
    }
  }

  // https://html.spec.whatwg.org/multipage/form-control-infrastructure.html#check-validity-steps
  bool ValidatedFormListedElement::CheckValidity(List<Ref<HTMLElement>> *unhandledInvalidControls) noexcept
  {
    // 1. If element is a candidate for constraint validation and does not satisfy its constraints:
    // 2. Return true.
    if (!WillValidate() || IsValidFormControlElement())
    {
      return true;
    }

    // An event handler can deref this object.
    auto &element = AsHTMLElement();
    Ref<HTMLElement> protectedThis = ShareRef(element);
    Ref<Document> originalDocument = ShareRef(element.NodeDocument());
    // 1a. Fire an event named invalid at element, with the cancelable attribute initialized to true (though
    //     canceling has no effect).
    auto type = DOMStringAtom(event_names::Invalid);
    bool notCanceled = dom::EventDispatcher::FireEvent<Event>(type, element, EventInit {.Cancelable = true});

    // (For the report validity steps and statically validating a form, an element whose event isn't canceled
    // is unhandled.)
    if (notCanceled && unhandledInvalidControls && element.IsConnected()
        && originalDocument.get() == &element.NodeDocument())
    {
      unhandledInvalidControls->push_back(protectedThis);
    }

    // 1b. Return false.
    return false;
  }

  // https://html.spec.whatwg.org/multipage/form-control-infrastructure.html#report-validity-steps
  bool ValidatedFormListedElement::ReportValidity() noexcept
  {
    // 1. If element is a candidate for constraint validation and does not satisfy its constraints:
    // 1a. Let report be the result of firing an event named invalid at element, with the cancelable attribute
    //     initialized to true.
    // 2. Return true.
    List<Ref<HTMLElement>> elements;
    if (CheckValidity(&elements))
    {
      return true;
    }

    // 1c. Return false.
    if (elements.empty())
    {
      return false;
    }

    // 1b. If report is true, then report the problems with the constraints of this element to the user.

    // Lay out now, as whether the anchor is focusable depends on its renderer.
    (void)AsHTMLElement().NodeDocument().UpdateLayoutIgnorePendingStylesheets();

    if (auto *validationAnchor = FocusableValidationAnchorElement())
    {
      FocusAndShowValidationMessage(*validationAnchor);
    }
    else
    {
      ReportNonFocusableControlError();
    }

    return false;
  }

  HTMLElement *ValidatedFormListedElement::FocusableValidationAnchorElement() noexcept
  {
    if (auto *validationAnchor = ValidationAnchorElement())
    {
      if (validationAnchor->IsConnected() && FocusAlgorithms::IsFocusableArea(*validationAnchor))
      {
        return validationAnchor;
      }
    }
    return nullptr;
  }

  void ValidatedFormListedElement::FocusAndShowValidationMessage(HTMLElement &validationAnchor) noexcept
  {
    Ref<HTMLElement> protectedThis = ShareRef(AsHTMLElement());
    bool wasFocusingWithValidationMessage = std::exchange(_isFocusingWithValidationMessage, true);

    // Calling focus() will scroll the element into view.
    validationAnchor.Focus();

    // The message is shown where the scrolled anchor now is; the host places it as it draws.
    UpdateVisibleValidationMessage(validationAnchor);

    _isFocusingWithValidationMessage = wasFocusingWithValidationMessage;
  }

  void ValidatedFormListedElement::ReportNonFocusableControlError() noexcept
  {
  }

  bool ValidatedFormListedElement::IsShowingValidationMessage() const noexcept
  {
    auto *anchor = _validationMessageAnchor.get();
    auto *webClient = ValidationWebClientOf(AsHTMLElement());
    return anchor && webClient && webClient->IsValidationMessageVisible(*anchor);
  }

  bool ValidatedFormListedElement::IsFocusingWithValidationMessage() const noexcept
  {
    return _isFocusingWithValidationMessage;
  }

  void ValidatedFormListedElement::SetDisabledByAncestorFieldset(bool isDisabled) noexcept
  {
    krys_debug_assert(ComputeIsDisabledByFieldsetAncestor() == isDisabled);
    SetDisabledInternal(_disabled, isDisabled);
  }

  void ValidatedFormListedElement::SetDisabledInternal(bool disabled,
                                                       bool disabledByAncestorFieldset) noexcept
  {
    bool newDisabledState = disabled || disabledByAncestorFieldset;
    bool changingDisabledState = newDisabledState != IsDisabled();

    Maybe<css::PseudoClassChangeInvalidation> styleInvalidation;
    // Disabled controls are barred from constraint validation, which :in-range and :out-of-range need.
    Maybe<css::PseudoClassChangeInvalidation> inRangeInvalidation;
    Maybe<css::PseudoClassChangeInvalidation> outOfRangeInvalidation;
    List<UniquePtr<css::PseudoClassChangeInvalidation>> descendantStyleInvalidations;
    if (changingDisabledState)
    {
      styleInvalidation.emplace(AsHTMLElement(), std::initializer_list<Pair<PseudoClass, bool>> {
                                                   {PseudoClass::Disabled, newDisabledState},
                                                   {PseudoClass::Enabled, !newDisabledState},
                                                 });
      inRangeInvalidation.emplace(AsHTMLElement(), PseudoClass::InRange,
                                  css::PseudoClassChangeInvalidation::AnyValue);
      outOfRangeInvalidation.emplace(AsHTMLElement(), PseudoClass::OutOfRange,
                                     css::PseudoClassChangeInvalidation::AnyValue);
      WillChangeDisabledState(newDisabledState, descendantStyleInvalidations);
    }

    _disabled = disabled;
    _disabledByAncestorFieldset = disabledByAncestorFieldset;

    if (changingDisabledState)
    {
      DisabledStateChanged();
    }
  }

  void ValidatedFormListedElement::UpdateValidity() noexcept
  {
    if (_delayedUpdateValidityCount)
    {
      return;
    }

    bool willValidate = WillValidate();
    bool newIsValid = ComputeValidity();

    if (newIsValid != _isValid)
    {
      auto &element = AsHTMLElement();
      css::PseudoClassChangeInvalidation styleInvalidation(
        element, {
                   {PseudoClass::Valid, newIsValid},
                   {PseudoClass::Invalid, !newIsValid},
                   {PseudoClass::UserValid, _wasInteractedWithSinceLastFormSubmitEvent && newIsValid},
                   {PseudoClass::UserInvalid, _wasInteractedWithSinceLastFormSubmitEvent && !newIsValid},
                 });

      _isValid = newIsValid;

      if (willValidate)
      {
        if (!newIsValid)
        {
          if (!BelongsToFormThatIsBeingDestroyed())
          {
            AddInvalidElementToAncestorFromInsertionPoint(element, element.ParentNode());
          }
          if (auto *form = Form())
          {
            form->AddInvalidFormControl(element);
          }
        }
        else
        {
          if (!BelongsToFormThatIsBeingDestroyed())
          {
            RemoveInvalidElementToAncestorFromInsertionPoint(element, element.ParentNode());
          }
          if (auto *form = Form())
          {
            form->RemoveInvalidFormControlIfNeeded(element);
          }
        }
      }

      if (auto *cache = element.NodeDocument().ExistingAXObjectCache())
      {
        cache->OnValidityChange(element);
      }
    }

    // Updates only if this control already has a validation message.
    if (IsShowingValidationMessage())
    {
      // Calls UpdateVisibleValidationMessage() even if _isValid didn't change, as the validation message can.
      if (auto *validationAnchor = FocusableValidationAnchorElement())
      {
        UpdateVisibleValidationMessage(*validationAnchor);
      }
    }
  }

  void ValidatedFormListedElement::ParseAttribute(const DOMStringAtom &localName,
                                                  Maybe<DOMStringView> value) noexcept
  {
    if (localName == u8"disabled" && AsHTMLElement().CanBeActuallyDisabled())
    {
      ParseDisabledAttribute(value);
    }
    else if (localName == u8"readonly" && ReadOnlyBarsFromConstraintValidation())
    {
      ParseReadOnlyAttribute(value);
    }
    else
    {
      FormListedElement::ParseAttribute(localName, value);
    }
  }

  void ValidatedFormListedElement::ParseDisabledAttribute(Maybe<DOMStringView> value) noexcept
  {
    krys_debug_assert(AsHTMLElement().CanBeActuallyDisabled());
    bool newDisabled = value.has_value();
    SetDisabledInternal(newDisabled, _disabledByAncestorFieldset);
  }

  void ValidatedFormListedElement::ParseReadOnlyAttribute(Maybe<DOMStringView> value) noexcept
  {
    krys_debug_assert(ReadOnlyBarsFromConstraintValidation());
    bool newHasReadOnlyAttribute = value.has_value();
    if (_hasReadOnlyAttribute != newHasReadOnlyAttribute)
    {
      bool newMatchesReadWrite = SupportsReadOnly() && !newHasReadOnlyAttribute;
      css::PseudoClassChangeInvalidation readWriteInvalidation(
        AsHTMLElement(), {
                           {PseudoClass::ReadWrite, newMatchesReadWrite},
                           {PseudoClass::ReadOnly, !newMatchesReadWrite},
                         });
      // Read-only controls are barred from constraint validation, which :in-range and :out-of-range need.
      css::PseudoClassChangeInvalidation inRangeInvalidation(AsHTMLElement(), PseudoClass::InRange,
                                                             css::PseudoClassChangeInvalidation::AnyValue);
      css::PseudoClassChangeInvalidation outOfRangeInvalidation(AsHTMLElement(), PseudoClass::OutOfRange,
                                                                css::PseudoClassChangeInvalidation::AnyValue);
      _hasReadOnlyAttribute = newHasReadOnlyAttribute;
      ReadOnlyStateChanged();
    }
  }

  void ValidatedFormListedElement::InsertedIntoAncestor(bool connectedToDocument,
                                                        ContainerNode &parentOfInsertedTree) noexcept
  {
    _isInsideDataList = TriState::Indeterminate;
    UpdateWillValidateAndValidity();
    SyncWithFieldsetAncestors(&parentOfInsertedTree);

    FormListedElement::ElementInsertedIntoAncestor(AsHTMLElement(), connectedToDocument);
    if (!connectedToDocument)
    {
      ResetFormOwner();
    }
    // An element inserted into a document waits for DidFinishInsertingNode to reset its form, as the
    // element a form attribute names may not be in the tree yet.
  }

  void ValidatedFormListedElement::SetDataListAncestorState(TriState isInsideDataList) noexcept
  {
    _isInsideDataList = isInsideDataList;
  }

  void ValidatedFormListedElement::SyncWithFieldsetAncestors(ContainerNode *insertionPoint) noexcept
  {
    auto &element = AsHTMLElement();
    if (MatchesInvalidPseudoClass())
    {
      AddInvalidElementToAncestorFromInsertionPoint(element, insertionPoint);
    }
    // FIXME: Only when the document has a disabled fieldset (Document::hasDisabledFieldsetElement), which
    // saves walking the ancestors.
    SetDisabledInternal(_disabled, ComputeIsDisabledByFieldsetAncestor());
  }

  void ValidatedFormListedElement::RemovedFromAncestor(bool disconnectedFromDocument,
                                                       ContainerNode &oldParentOfRemovedTree) noexcept
  {
    auto &element = AsHTMLElement();
    bool wasMatchingInvalidPseudoClass = MatchesInvalidPseudoClass();

    HideVisibleValidationMessage();

    if (_disabledByAncestorFieldset)
    {
      SetDisabledInternal(_disabled, ComputeIsDisabledByFieldsetAncestor());
    }

    bool wasInsideDataList = _isInsideDataList == TriState::True;
    if (wasInsideDataList)
    {
      _isInsideDataList = TriState::Indeterminate;
    }

    FormListedElement::ElementRemovedFromAncestor(element, disconnectedFromDocument);

    if (wasMatchingInvalidPseudoClass)
    {
      RemoveInvalidElementToAncestorFromInsertionPoint(element, &oldParentOfRemovedTree);
    }

    if (wasInsideDataList)
    {
      UpdateWillValidateAndValidity();
    }
  }

  bool ValidatedFormListedElement::ComputeIsDisabledByFieldsetAncestor() const noexcept
  {
    const web::Element *previousAncestor = nullptr;
    for (auto *ancestor = AsHTMLElement().ParentElement(); ancestor; ancestor = ancestor->ParentElement())
    {
      if (auto *fieldset = DynamicDowncast<HTMLFieldSetElement>(*ancestor);
          fieldset && ancestor->HasAttribute(u8"disabled"))
      {
        bool isInFirstLegend = previousAncestor && Is<HTMLLegendElement>(*previousAncestor)
                               && previousAncestor == fieldset->Legend();
        return !isInFirstLegend;
      }
      previousAncestor = ancestor;
    }
    return false;
  }

  void ValidatedFormListedElement::WillChangeForm() noexcept
  {
    if (auto *form = Form())
    {
      form->RemoveInvalidFormControlIfNeeded(AsHTMLElement());
    }
    FormListedElement::WillChangeForm();
  }

  void ValidatedFormListedElement::DidChangeForm() noexcept
  {
    FormListedElement::DidChangeForm();
    if (auto *form = Form())
    {
      if (_willValidateInitialized && _willValidate && !IsValidFormControlElement())
      {
        form->AddInvalidFormControl(AsHTMLElement());
      }
    }
  }

  void ValidatedFormListedElement::FormWillBeDestroyed() noexcept
  {
    _belongsToFormThatIsBeingDestroyed = true;
    FormListedElement::FormWillBeDestroyed();
    _belongsToFormThatIsBeingDestroyed = false;
  }

  void ValidatedFormListedElement::DisabledStateChanged() noexcept
  {
    UpdateWillValidateAndValidity();
  }

  void ValidatedFormListedElement::ReadOnlyStateChanged() noexcept
  {
    UpdateWillValidateAndValidity();
  }

  void ValidatedFormListedElement::UpdateWillValidateAndValidity() noexcept
  {
    // WillValidate is recomputed at once, as its changes can change style.
    bool newWillValidate = ComputeWillValidate();
    if (_willValidateInitialized && _willValidate == newWillValidate)
    {
      return;
    }

    bool wasValid = _isValid;

    _willValidateInitialized = true;
    _willValidate = newWillValidate;

    UpdateValidity();

    if (!_willValidate && !wasValid)
    {
      auto &element = AsHTMLElement();
      RemoveInvalidElementToAncestorFromInsertionPoint(element, element.ParentNode());
      if (auto *form = Form())
      {
        form->RemoveInvalidFormControlIfNeeded(element);
      }
    }

    if (!_willValidate)
    {
      HideVisibleValidationMessage();
    }
  }

  void ValidatedFormListedElement::DidFinishInsertingNode() noexcept
  {
    ResetFormOwner();
  }

  void ValidatedFormListedElement::SetCustomValidationMessage(DOMStringView message) noexcept
  {
    FormListedElement::SetCustomValidationMessage(message);
    UpdateValidity();
  }

  void ValidatedFormListedElement::EndDelayingUpdateValidity() noexcept
  {
    krys_debug_assert(_delayedUpdateValidityCount);
    if (!--_delayedUpdateValidityCount)
    {
      UpdateValidity();
    }
  }

  bool ValidatedFormListedElement::ShouldAutocomplete() const noexcept
  {
    if (!Form())
    {
      return true;
    }
    return Form()->ShouldAutocomplete();
  }

  bool ValidatedFormListedElement::MatchesValidPseudoClass() const noexcept
  {
    return WillValidate() && IsValidFormControlElement();
  }

  bool ValidatedFormListedElement::MatchesInvalidPseudoClass() const noexcept
  {
    return WillValidate() && !IsValidFormControlElement();
  }

  bool ValidatedFormListedElement::MatchesUserInvalidPseudoClass() const noexcept
  {
    return _wasInteractedWithSinceLastFormSubmitEvent && MatchesInvalidPseudoClass();
  }

  bool ValidatedFormListedElement::MatchesUserValidPseudoClass() const noexcept
  {
    return _wasInteractedWithSinceLastFormSubmitEvent && MatchesValidPseudoClass();
  }

  void ValidatedFormListedElement::SetInteractedWithSinceLastFormSubmitEvent(bool interactedWith) noexcept
  {
    if (_wasInteractedWithSinceLastFormSubmitEvent == interactedWith)
    {
      return;
    }

    css::PseudoClassChangeInvalidation styleInvalidation(
      AsHTMLElement(), {
                         {PseudoClass::UserValid, interactedWith && MatchesValidPseudoClass()},
                         {PseudoClass::UserInvalid, interactedWith && MatchesInvalidPseudoClass()},
                       });

    _wasInteractedWithSinceLastFormSubmitEvent = interactedWith;
  }

  DelayedUpdateValidityScope::DelayedUpdateValidityScope(ValidatedFormListedElement &element) noexcept
      : _element(element), _protectedElement(ShareRef(element.AsHTMLElement()))
  {
    _element.StartDelayingUpdateValidity();
  }

  DelayedUpdateValidityScope::~DelayedUpdateValidityScope() noexcept
  {
    _element.EndDelayingUpdateValidity();
  }
}
