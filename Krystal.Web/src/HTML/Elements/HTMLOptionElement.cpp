#include "Krystal.Web/HTML/Elements/HTMLOptionElement.hpp"
#include "Krystal.Web/Accessibility/AXObjectCache.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Resolution/Invalidation/PseudoClassChangeInvalidation.hpp"
#include "Krystal.Web/DOM/Events/EventNames.hpp"
#include "Krystal.Web/DOM/Internals/Iterators/SubtreeRanges.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/ElementFactory.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/DOM/Trees/SlotAlgorithms.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/HTML/Attributes/ReflectAttribute.hpp"
#include "Krystal.Web/HTML/CustomElements/CustomElementReactionQueue.hpp"
#include "Krystal.Web/HTML/Elements/HTMLDataListElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFormElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLHRElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOptGroupElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSlotElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSpanElement.hpp"
#include "Krystal.Web/HTML/Forms/FormControlAlgorithms.hpp"
#include "Krystal.Web/Infra/Namespaces.hpp"
#include "Krystal.Web/Infra/StringAlgorithms.hpp"
#include "Krystal.Web/Input/PointerEvents/MouseEvent.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"

namespace krys::web
{
  namespace
  {
    KRYS_NODISCARD bool IsScriptElement(const Node &node) noexcept
    {
      auto *element = DynamicDowncast<Element>(node);
      return element && element->LocalName().View() == u8"script"
             && (element->NamespaceURI().View() == infra::namespaces::HTML
                 || element->NamespaceURI().View() == infra::namespaces::SVG);
    }
  }

  HTMLOptionElement::HTMLOptionElement(Document &document) noexcept
      : HTMLElement(document, html::HTMLElementInterface::Option)
  {
  }

  ExceptionOr<Ref<HTMLOptionElement>> HTMLOptionElement::CreateForLegacyFactoryFunction(
    Document &document, DOMString text, Maybe<DOMString> value, bool defaultSelected, bool selected) noexcept
  {
    auto element = dom::ElementFactory::CreateHTMLElement<HTMLOptionElement>(document, u8"option");

    if (!text.empty())
    {
      auto appendResult = element->AppendChild(*CreateRef<web::Text>(document, krys::move(text)));
      if (appendResult.HasException())
      {
        return appendResult.ReleaseException();
      }
    }

    if (value)
    {
      (void)element->SetAttribute(u8"value", krys::move(*value));
    }
    if (defaultSelected)
    {
      (void)element->SetAttribute(u8"selected", DOMString());
    }

    // 6. If selected is true, then set option's selectedness to true; otherwise set its selectedness to false
    //    (even if defaultSelected is true).
    element->SetSelectedState(selected);

    return element;
  }

#pragma region HTMLOptionElement

  bool HTMLOptionElement::IsDisabledFormControl() const noexcept
  {
    if (OwnElementDisabled())
    {
      return true;
    }

    for (auto *ancestor = ParentElement(); ancestor; ancestor = ancestor->ParentElement())
    {
      if (auto *optGroup = DynamicDowncast<HTMLOptGroupElement>(*ancestor))
      {
        return optGroup->IsDisabledFormControl();
      }
      if (Is<HTMLDataListElement>(*ancestor) || Is<HTMLSelectElement>(*ancestor)
          || Is<HTMLOptionElement>(*ancestor) || Is<HTMLHRElement>(*ancestor))
      {
        return false;
      }
    }
    return false;
  }

  bool HTMLOptionElement::Disabled() const noexcept
  {
    return html::Reflect<bool>(*this, u8"disabled");
  }

  void HTMLOptionElement::Disabled(bool value) noexcept
  {
    html::Reflect<bool>(*this, u8"disabled", krys::move(value));
  }

  HTMLFormElement *HTMLOptionElement::Form() const noexcept
  {
    if (auto *select = OwnerSelectElement())
    {
      return select->Form();
    }
    return nullptr;
  }

  RefPtr<Element> HTMLOptionElement::FormForBindings() const noexcept
  {
    return RetargetForBindings(Form());
  }

  // https://html.spec.whatwg.org/multipage/form-elements.html#dom-option-label
  DOMString HTMLOptionElement::Label() const noexcept
  {
    // 1. Let attribute be this's label attribute.
    // 2. If attribute is null, then return the result of getting an option element's label given this and
    //    false.
    // 3. Return attribute's value.
    if (auto label = GetAttribute(u8"label"))
    {
      return DOMString(*label);
    }
    return OptionLabel();
  }

  void HTMLOptionElement::Label(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"label", krys::move(value));
  }

  bool HTMLOptionElement::DefaultSelected() const noexcept
  {
    return html::Reflect<bool>(*this, u8"selected");
  }

  void HTMLOptionElement::DefaultSelected(bool value) noexcept
  {
    html::Reflect<bool>(*this, u8"selected", krys::move(value));
  }

  bool HTMLOptionElement::Selected(html::AllowStyleInvalidation allowStyleInvalidation) const noexcept
  {
    if (auto *select = OwnerSelectElement())
    {
      select->UpdateListItemSelectedStates(allowStyleInvalidation);
    }
    return _isSelected;
  }

  // https://html.spec.whatwg.org/multipage/form-elements.html#dom-option-selected
  void HTMLOptionElement::Selected(bool value) noexcept
  {
    // 2. Set this's dirtiness to true.
    _dirtiness = true;
    if (_isSelected == value)
    {
      return;
    }

    // 1. Set this's selectedness to the given value.
    SetSelectedState(value);

    // 3. Let select be this's cached nearest ancestor select element.
    // 4. If select is null, then return.
    // 5. Reset a select's selectedness given select and true.
    // (The select's selection follows this option, and as hasChanged is true, its selectedcontent elements
    // are updated.)

    if (RefPtr<HTMLSelectElement> select = ShareRefPtr(OwnerSelectElement()))
    {
      select->OptionSelectionStateChanged(*this, value);
      html::FormControlAlgorithms::UpdateDescendantSelectedContents(*select);
    }
  }

  DOMString HTMLOptionElement::Value() const noexcept
  {
    if (auto value = GetAttribute(u8"value"))
    {
      return DOMString(*value);
    }
    return CollectOptionInnerTextCollapsingWhitespace();
  }

  void HTMLOptionElement::Value(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"value", krys::move(value));
  }

  DOMString HTMLOptionElement::Text() const noexcept
  {
    return CollectOptionInnerTextCollapsingWhitespace();
  }

  void HTMLOptionElement::Text(DOMString value) noexcept
  {
    html::CEReactionsScope ceReactions;
    Ref<HTMLOptionElement> protectedThis = ShareRef(*this);

    // Changing the text causes a recalc of a select's items, which will reset the selected index to the first
    // item if the select is single selection with a menu list. We attempt to preserve the selected item.
    RefPtr<HTMLSelectElement> select = ShareRefPtr(OwnerSelectElement());
    bool selectIsMenuList = select && select->UsesMenuList();
    int32 oldSelectedIndex = selectIsMenuList ? select->SelectedIndex() : -1;
    (void)TextContent(krys::move(value));

    if (selectIsMenuList && select->SelectedIndex() != oldSelectedIndex)
    {
      select->SelectedIndex(oldSelectedIndex);
    }
  }

  int32 HTMLOptionElement::Index() const noexcept
  {
    // Counted afresh each time, rather than cached.
    auto *selectElement = OwnerSelectElement();
    if (!selectElement)
    {
      return 0;
    }

    int32 optionIndex = 0;
    for (auto &item : selectElement->ListItems())
    {
      if (!Is<HTMLOptionElement>(*item))
      {
        continue;
      }
      if (item.get() == this)
      {
        return optionIndex;
      }
      ++optionIndex;
    }

    return 0;
  }

#pragma endregion

  bool HTMLOptionElement::RendererIsNeeded(const css::ComputedStyle &style) noexcept
  {
    auto *select = OwnerSelectElement();
    return select && select->ContentsUseBaseAppearance() && HTMLElement::RendererIsNeeded(style);
  }

  void HTMLOptionElement::DefaultEventHandler(Event &event) noexcept
  {
    auto *select = OwnerSelectElement();
    if (select && select->ContentsUseBaseAppearance() && event.Type() == event_names::MouseUp)
    {
      // https://html.spec.whatwg.org/multipage/form-elements.html#concept-select-pick
      // 3. If event is a MouseEvent and event's button attribute is not 0, then return.
      if (auto *mouseEvent = DynamicDowncast<MouseEvent>(event); mouseEvent && mouseEvent->Button() == 0)
      {
        select->PickOption(*this);
        event.SetDefaultHandled();
        return;
      }
    }
    HTMLElement::DefaultEventHandler(event);
  }

  HTMLSelectElement *HTMLOptionElement::OwnerSelectElement() const noexcept
  {
    return _ownerSelect.get();
  }

  HTMLSlotElement *HTMLOptionElement::SlotForHostChild() const noexcept
  {
    return GetAttribute(u8"label").value_or(DOMString()).empty() ? _contentsSlot.get() : nullptr;
  }

  DOMString HTMLOptionElement::TextIndentedToRespectGroupLabel() const noexcept
  {
    for (auto *ancestor = ParentElement(); ancestor; ancestor = ancestor->ParentElement())
    {
      if (Is<HTMLOptGroupElement>(*ancestor))
      {
        return u8"    " + OptionLabel();
      }
      if (Is<HTMLDataListElement>(*ancestor) || Is<HTMLSelectElement>(*ancestor)
          || Is<HTMLOptionElement>(*ancestor) || Is<HTMLHRElement>(*ancestor))
      {
        return OptionLabel();
      }
    }
    return OptionLabel();
  }

  void HTMLOptionElement::SetSelectedState(bool selected,
                                           html::AllowStyleInvalidation allowStyleInvalidation) noexcept
  {
    if (_isSelected == selected)
    {
      return;
    }

    Maybe<css::PseudoClassChangeInvalidation> checkedInvalidation;
    if (allowStyleInvalidation == html::AllowStyleInvalidation::Yes)
    {
      checkedInvalidation.emplace(*this, css::SelectorPseudoClass::Checked, selected);
    }

    _isSelected = selected;

    if (auto *select = _ownerSelect.get())
    {
      select->InvalidateSelectedItems();
    }
    if (auto *cache = NodeDocument().ExistingAXObjectCache())
    {
      cache->OnSelectedOptionChanged(*this);
    }
  }

  bool HTMLOptionElement::AccessKeyAction(bool) noexcept
  {
    if (RefPtr<HTMLSelectElement> select = ShareRefPtr(OwnerSelectElement()))
    {
      select->AccessKeySetSelectedIndex(Index());
      return true;
    }
    return false;
  }

#pragma region Extension Hooks

  // https://html.spec.whatwg.org/multipage/form-elements.html#the-option-element:html-element-insertion-steps
  void HTMLOptionElement::OnInsert() noexcept
  {
    HTMLElement::OnInsert();

    // 1. Let selects be the result of update an option's nearest ancestor select given insertedOption.
    if (!_ownerSelect)
    {
      if (RefPtr<HTMLSelectElement> select = ShareRefPtr(
            HTMLSelectElement::FindOwnerSelect(ParentNode(), HTMLSelectElement::ExcludeOptGroup::No)))
      {
        _ownerSelect = select;
        select->InvalidateLiveCollectionCaches();
        select->SetRecalcListItems();
        select->OptionInserted(*this);
      }
    }

    // 2. If insertedOption is not connected, then return.
    // 3. For each select of selects: queue an update of a select's descendant selectedcontent elements given
    //    select.
    // (Its select is the one that changed, if any did.)
    if (RefPtr<HTMLSelectElement> select = ShareRefPtr(OwnerSelectElement()); select && IsConnected())
    {
      html::FormControlAlgorithms::QueueUpdateDescendantSelectedContents(*select);
    }
  }

  // https://html.spec.whatwg.org/multipage/form-elements.html#the-option-element:html-element-post-connection-steps
  void HTMLOptionElement::OnPostConnection() noexcept
  {
    HTMLElement::OnPostConnection();

    // 1. Let select be insertedOption's cached nearest ancestor select element.
    RefPtr<HTMLSelectElement> select = ShareRefPtr(OwnerSelectElement());

    // 2. If select is null or select's pending selectedcontent update is false, then return.
    if (!select || !select->PendingSelectedContentUpdate())
    {
      return;
    }

    // 3. Update a select's descendant selectedcontent elements given select.
    html::FormControlAlgorithms::UpdateDescendantSelectedContents(*select);
  }

  void HTMLOptionElement::FinishParsingChildren() noexcept
  {
    HTMLElement::FinishParsingChildren();

    // 1. Let select be option's cached nearest ancestor select element.
    RefPtr<HTMLSelectElement> select = ShareRefPtr(OwnerSelectElement());

    // 2. If select is null or option's selectedness is false, then return.
    if (!select || !Selected())
    {
      return;
    }

    // 3. Update a select's descendant selectedcontent elements given select.
    html::FormControlAlgorithms::UpdateDescendantSelectedContents(*select);
  }

  // https://html.spec.whatwg.org/multipage/form-elements.html#the-option-element:html-element-removing-steps
  void HTMLOptionElement::OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept
  {
    HTMLElement::OnRemove(isSubtreeRoot, oldAncestor);

    // 1. Let selects be the result of update an option's nearest ancestor select given removedNode.
    // 2. For each select of selects: queue an update of a select's descendant selectedcontent elements given
    //    select.
    if (RefPtr<HTMLSelectElement> oldSelect = UpdateOwnerSelect())
    {
      html::FormControlAlgorithms::QueueUpdateDescendantSelectedContents(*oldSelect);
    }
  }

  // https://html.spec.whatwg.org/multipage/form-elements.html#the-option-element:html-element-moving-steps
  void HTMLOptionElement::OnMove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept
  {
    HTMLElement::OnMove(isSubtreeRoot, oldAncestor);

    // 1. Let selects be the result of update an option's nearest ancestor select given movedNode.
    // 2. For each select of selects: queue an update of a select's descendant selectedcontent elements given
    //    select.
    // (OnInsert finds the new select and queues its update.)
    if (RefPtr<HTMLSelectElement> oldSelect = UpdateOwnerSelect())
    {
      html::FormControlAlgorithms::QueueUpdateDescendantSelectedContents(*oldSelect);
      OnInsert();
    }
  }

  // https://html.spec.whatwg.org/#update-an-option's-nearest-ancestor-select
  RefPtr<HTMLSelectElement> HTMLOptionElement::UpdateOwnerSelect() noexcept
  {
    // (The new select is set by OnInsert, which runs the selectedness setting algorithm by finding the list
    // of options again.)
    if (!_ownerSelect)
    {
      return nullptr;
    }

    // 4. If oldSelect is newSelect, then return « ».
    if (auto *select =
          HTMLSelectElement::FindOwnerSelect(ParentNode(), HTMLSelectElement::ExcludeOptGroup::No))
    {
      if (select == _ownerSelect.get())
      {
        return nullptr;
      }
    }

    // 6b. Let hasChanged be the result of running the selectedness setting algorithm given select.
    RefPtr<HTMLSelectElement> select = ShareRefPtr(_ownerSelect.get());
    _ownerSelect = nullptr;
    select->InvalidateLiveCollectionCaches();
    select->SetRecalcListItems();
    return select;
  }

  void HTMLOptionElement::OnChildrenChanged() noexcept
  {
    NotifyAncestorDataLists();

    if (RefPtr<HTMLSelectElement> select = ShareRefPtr(OwnerSelectElement()))
    {
      select->OptionElementChildrenChanged();
    }

    HTMLElement::OnChildrenChanged();
  }

  void HTMLOptionElement::NotifyAncestorDataLists() noexcept
  {
    List<Ref<HTMLDataListElement>> dataLists;
    for (auto *ancestor = ParentElement(); ancestor; ancestor = ancestor->ParentElement())
    {
      if (auto *dataList = DynamicDowncast<HTMLDataListElement>(*ancestor))
      {
        dataLists.push_back(ShareRef(*dataList));
      }
    }
    for (auto &dataList : dataLists)
    {
      dataList->OptionElementChildrenChanged();
    }
  }

  // https://html.spec.whatwg.org/multipage/rendering.html#the-select-element-2
  // An option without a label renders as if its contents slot took its children, so only one with a label
  // makes the tree, which stays if the label goes.
  void HTMLOptionElement::DidAddUserAgentShadowRoot(web::ShadowRoot &root) noexcept
  {
    auto &document = NodeDocument();
    auto contentsSlot = dom::ElementFactory::CreateHTMLElement<HTMLSlotElement>(document, u8"slot");
    _contentsSlot = CreateWeakPtr(contentsSlot.get());
    auto labelElement = dom::ElementFactory::CreateHTMLElement<HTMLSpanElement>(document, u8"span");
    _labelElement = CreateWeakPtr<Element>(labelElement.get());
    (void)contentsSlot->AppendChild(*labelElement);
    (void)root.AppendChild(*contentsSlot);
  }

  void HTMLOptionElement::OnAttributeChanged(const DOMStringAtom &localName, Maybe<DOMStringView> oldValue,
                                             Maybe<DOMStringView> value,
                                             const DOMStringAtom &namespaceURI) noexcept
  {
    HTMLElement::OnAttributeChanged(localName, oldValue, value, namespaceURI);
    if (namespaceURI != null)
    {
      return;
    }

    if (localName == u8"disabled")
    {
      bool newDisabled = value.has_value();
      if (_disabled != newDisabled)
      {
        css::PseudoClassChangeInvalidation disabledInvalidation(
          *this, {{css::SelectorPseudoClass::Disabled, newDisabled},
                  {css::SelectorPseudoClass::Enabled, !newDisabled}});
        _disabled = newDisabled;
        if (auto *renderer = Renderer();
            renderer && css::computed::IsNativeAppearance(renderer->Style().UsedAppearance()))
        {
          ReportLayoutChange(dom::LayoutMark::NeedsRepaint);
        }

        // https://html.spec.whatwg.org/multipage/form-elements.html#concept-option-disabled
        // 1. Let select be the option element's cached nearest ancestor select element.
        // 2. If select is null, then return.
        // 3. Reset a select's selectedness given select and false.
        if (RefPtr<HTMLSelectElement> select = ShareRefPtr(OwnerSelectElement()))
        {
          select->ResetSelectedness(false);
        }
      }
    }
    else if (localName == u8"selected")
    {
      css::PseudoClassChangeInvalidation defaultInvalidation(*this, css::SelectorPseudoClass::Default,
                                                             value.has_value());
      _isDefault = value.has_value();

      // https://html.spec.whatwg.org/multipage/form-elements.html#concept-option-selectedness
      // 1. Let hasChanged be false.
      // 2. If option's dirtiness is false:
      // 2a. If the selected attribute was added and option's selectedness is false, then set option's
      //     selectedness to true and set hasChanged to true.
      // 2b. If the selected attribute was removed and option's selectedness is true, then set option's
      //     selectedness to false and set hasChanged to true.
      // 3. Let select be option's cached nearest ancestor select element.
      // 4. If select is null, then return.
      // 5. Reset a select's selectedness given select and hasChanged.
      // (Only when it changed: the selectedness setting algorithm changes nothing otherwise.)
      if (oldValue.has_value() != value.has_value() && !_dirtiness && _isSelected != value.has_value())
      {
        SetSelectedState(value.has_value());
        if (RefPtr<HTMLSelectElement> select = ShareRefPtr(OwnerSelectElement()))
        {
          select->OptionSelectionStateChanged(*this, value.has_value());
          html::FormControlAlgorithms::UpdateDescendantSelectedContents(*select);
        }
      }
    }
    else if (localName == u8"label")
    {
      if (value && !value->empty())
      {
        EnsureUserAgentShadowRoot();
      }
      if (auto *root = UserAgentShadowRoot())
      {
        (void)_labelElement->TextContent(DOMString(value.value_or(DOMStringView())));
        dom::SlotAlgorithms::AssignSlottablesForTree(*root);
      }
      if (RefPtr<HTMLSelectElement> select = ShareRefPtr(OwnerSelectElement()))
      {
        select->OptionElementChildrenChanged();
      }
    }
    else if (localName == u8"value")
    {
      NotifyAncestorDataLists();
    }
  }

#pragma endregion

  // https://html.spec.whatwg.org/multipage/form-elements.html#get-html-aware-text-content
  DOMString HTMLOptionElement::CollectOptionInnerText() const noexcept
  {
    // 1. Let text be the empty string.
    DOMString text;

    // 2. For each descendant descendant of element in tree order:
    // 2a. If descendant is a script or SVG script element, then continue skipping all descendants of
    //     descendant.
    // (2c, the img alt step, is only for includeAltText, which no caller passes.)
    // 2d. If descendant is an img element, then continue skipping all descendants of descendant.
    // (img elements have no children.)
    for (auto *node = FirstChild(); node; node = IsScriptElement(*node)
                                                   ? dom::TreeTraversal::NextSkippingChildren(*node, this)
                                                   : dom::TreeQueries::Next(*node, this))
    {
      // 2b. If descendant is a Text node, then set text to the concatenation of text and descendant's data.
      if (auto *textNode = DynamicDowncast<web::Text>(*node))
      {
        text += textNode->Data();
      }
    }
    return text;
  }

  DOMString HTMLOptionElement::CollectOptionInnerTextCollapsingWhitespace() const noexcept
  {
    // 3. Return the result of strip and collapse ASCII whitespace given text.
    return infra::StringAlgorithms::StripAndCollapseASCIIWhitespace(CollectOptionInnerText());
  }

  // https://html.spec.whatwg.org/multipage/form-elements.html#concept-option-label
  DOMString HTMLOptionElement::OptionLabel() const noexcept
  {
    // 1. If option has a label attribute whose value is not the empty string, then return that value.
    if (auto label = GetAttribute(u8"label"); label && !label->empty())
    {
      return DOMString(*label);
    }

    // 2. Return the result of get HTML-aware text content given option and includeAltText.
    return CollectOptionInnerTextCollapsingWhitespace();
  }
}
