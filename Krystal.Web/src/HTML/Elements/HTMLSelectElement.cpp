#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Text/CharacterProperties.hpp"
#include "Krystal.Web/Accessibility/AXObjectCache.hpp"
#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/MenuListLayout.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Resolution/Invalidation/PseudoClassChangeInvalidation.hpp"
#include "Krystal.Web/CSS/Selectors/UserAgentParts.hpp"
#include "Krystal.Web/DOM/Collections/LiveHTMLCollection.hpp"
#include "Krystal.Web/DOM/Events/EventNames.hpp"
#include "Krystal.Web/DOM/Internals/Iterators/SubtreeRanges.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/DocumentFragment.hpp"
#include "Krystal.Web/DOM/Nodes/ElementFactory.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/DOM/Trees/SlotAlgorithms.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/HTML/Attributes/ReflectAttribute.hpp"
#include "Krystal.Web/HTML/Collections/HTMLOptionsCollection.hpp"
#include "Krystal.Web/HTML/CustomElements/CustomElementReactionQueue.hpp"
#include "Krystal.Web/HTML/Elements/HTMLButtonElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLDataListElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLDivElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFormElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLHRElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOptGroupElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOptionElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSlotElement.hpp"
#include "Krystal.Web/HTML/Forms/Autofill.hpp"
#include "Krystal.Web/HTML/Forms/DOMFormData.hpp"
#include "Krystal.Web/HTML/Forms/FormControlAlgorithms.hpp"
#include "Krystal.Web/HTML/Forms/SelectPopup.hpp"
#include "Krystal.Web/HTML/Interaction/PopoverData.hpp"
#include "Krystal.Web/HTML/Microsyntaxes/Numbers.hpp"
#include "Krystal.Web/HTML/Window.hpp"
#include "Krystal.Web/Input/Internals/EventHandler.hpp"
#include "Krystal.Web/Input/PointerEvents/MouseEvent.hpp"
#include "Krystal.Web/Input/UIEvents/KeyboardEvent.hpp"
#include "Krystal.Web/Page/Clients/WebClient.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Scrolling/ElementScroller.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/FormControls/RenderTheme.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Painting/Placement/ListBoxRows.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollAnimator.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderListBox.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderMenuList.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include <climits>

namespace krys::web
{
  namespace
  {
    /// @brief A select's selected options.
    class SelectedOptionsCollection final : public LiveHTMLCollection
    {
    private:
      HTMLSelectElement &_select;

    public:
      explicit SelectedOptionsCollection(HTMLSelectElement &select) noexcept
          : LiveHTMLCollection(select,
                               [&select](const web::Element &element)
                               {
                                 auto *option = DynamicDowncast<HTMLOptionElement>(element);
                                 return option && option->OwnerSelectElement() == &select
                                        && option->Selected();
                               }),
            _select(select)
      {
      }

    protected:
      void WillValidateIndexCache() const noexcept override
      {
        // Reading whether an option is selected can update what's selected, invalidating the cache.
        _select.UpdateListItemSelectedStates();
        LiveHTMLCollection::WillValidateIndexCache();
      }
    };

    // Upper limit agreed upon with representatives of Opera and Mozilla.
    constexpr uint32 MaxSelectItems = 100'000u;

    KRYS_NODISCARD uint32 LimitToOnlyHTMLNonNegative(Maybe<DOMStringView> value) noexcept
    {
      if (!value)
      {
        return 0u;
      }
      auto result = html::Numbers::ParseNonNegativeInteger(*value);
      if (!result.Success() || result.Value > static_cast<int64>(INT32_MAX))
      {
        return 0u;
      }
      return static_cast<uint32>(result.Value);
    }
  }

  HTMLSelectElement::HTMLSelectElement(Document &document) noexcept
      : HTMLFormControlElement(document, html::HTMLElementInterface::Select), _typeAhead(this)
  {
  }

  HTMLSelectElement::~HTMLSelectElement() noexcept = default;

  namespace
  {
    /// @brief The select popover: a press in it isn't a press on the select, which would close it.
    class SelectPopoverElement final : public HTMLDivElement
    {
      KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SelectPopoverElement);

    public:
      using HTMLDivElement::HTMLDivElement;

      void DefaultEventHandler(Event &event) noexcept final
      {
        if (event.Type() == event_names::MouseDown)
        {
          event.SetDefaultHandled();
          return;
        }
        HTMLDivElement::DefaultEventHandler(event);
      }
    };
  }

  Ref<HTMLSelectElement> HTMLSelectElement::Create(Document &document) noexcept
  {
    auto select = CreateRef<HTMLSelectElement>(document);
    select->EnsureUserAgentShadowRoot();
    return select;
  }

#pragma region HTMLSelectElement

  // https://html.spec.whatwg.org/multipage/form-control-infrastructure.html#dom-fe-autocomplete
  DOMString HTMLSelectElement::Autocomplete() const noexcept
  {
    // Return the element's IDL-exposed autofill value.
    return html::AutofillData::Create(*this).IDLExposedValue;
  }

  void HTMLSelectElement::Autocomplete(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"autocomplete", krys::move(value));
  }

  bool HTMLSelectElement::Disabled() const noexcept
  {
    return html::Reflect<bool>(*this, u8"disabled");
  }

  void HTMLSelectElement::Disabled(bool value) noexcept
  {
    html::Reflect<bool>(*this, u8"disabled", krys::move(value));
  }

  void HTMLSelectElement::Multiple(bool value) noexcept
  {
    html::Reflect<bool>(*this, u8"multiple", krys::move(value));
  }

  DOMString HTMLSelectElement::Name() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"name").value_or(u8"");
  }

  void HTMLSelectElement::Name(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"name", krys::move(value));
  }

  bool HTMLSelectElement::Required() const noexcept
  {
    return html::Reflect<bool>(*this, u8"required");
  }

  void HTMLSelectElement::Required(bool value) noexcept
  {
    html::Reflect<bool>(*this, u8"required", krys::move(value));
  }

  void HTMLSelectElement::Size(uint32 value) noexcept
  {
    html::Reflect<uint32>(*this, u8"size", krys::move(value));
  }

  Ref<HTMLOptionsCollection> HTMLSelectElement::Options() noexcept
  {
    if (auto *options = _options.get())
    {
      // Only ever an HTMLOptionsCollection.
      return ShareRef(static_cast<HTMLOptionsCollection &>(*options));
    }
    auto options = CreateRef<HTMLOptionsCollection>(*this);
    _options = CreateWeakPtr<HTMLCollection>(options.get());
    return options;
  }

  uint32 HTMLSelectElement::Length() const noexcept
  {
    uint32 options = 0;
    for (auto &item : ListItems())
    {
      if (Is<HTMLOptionElement>(*item))
      {
        ++options;
      }
    }
    return options;
  }

  ExceptionOr<void> HTMLSelectElement::AppendNewOptionElements(uint32 count) noexcept
  {
    // 1. Let fragment be the result of creating a document fragment given select's node document.
    auto fragment = CreateRef<DocumentFragment>(NodeDocument());

    // 2. Append count new option elements to fragment.
    for (uint32 i = 0; i < count; ++i)
    {
      auto result = fragment->AppendChild(
        *dom::ElementFactory::CreateHTMLElement<HTMLOptionElement>(NodeDocument(), u8"option"));
      if (result.HasException())
      {
        return result.ReleaseException();
      }
    }

    // 3. Append fragment to select.
    auto result = AppendChild(*fragment);
    if (result.HasException())
    {
      return result.ReleaseException();
    }
    return {};
  }

  ExceptionOr<void> HTMLSelectElement::Length(uint32 newLength) noexcept
  {
    // The options collection's length setter, which this acts like.
    html::CEReactionsScope ceReactions;

    // 1. Let current be the number of nodes represented by the collection.
    uint32 current = Length();

    // 2. If the given value is greater than current:
    if (newLength > current)
    {
      // 2a. If the given value is greater than 100,000, then return.
      if (newLength > MaxSelectItems)
      {
        return {};
      }

      // 2b. Let n be value − current.
      // 2c. Append new option elements to the select element on which this is rooted given n.
      return AppendNewOptionElements(newLength - current);
    }

    // 3. If the given value is less than current:
    // 3a. Let n be current − value.
    // 3b. Remove the last n nodes in the collection from their parent nodes.
    {
      // Removing children fires mutation events, which might mutate the DOM further, so we first copy out a
      // list of elements that we intend to remove then attempt to remove them one at a time.
      List<Ref<HTMLOptionElement>> itemsToRemove;
      uint32 optionIndex = 0;
      for (auto &item : ListItems())
      {
        auto *option = DynamicDowncast<HTMLOptionElement>(item.get());
        if (option && optionIndex++ >= newLength)
        {
          krys_debug_assert(item->ParentNode());
          itemsToRemove.push_back(ShareRef(*option));
        }
      }

      for (auto &item : itemsToRemove)
      {
        (void)item->Remove();
      }
    }
    return {};
  }

  HTMLOptionElement *HTMLSelectElement::Item(uint32 index) const noexcept
  {
    int32 listIndex = OptionToListIndex(static_cast<int32>(index));
    if (listIndex < 0)
    {
      return nullptr;
    }
    return &Downcast<HTMLOptionElement>(*ListItems()[static_cast<size_t>(listIndex)]);
  }

  HTMLOptionElement *HTMLSelectElement::NamedItem(DOMStringView name) const noexcept
  {
    if (name.empty())
    {
      return nullptr;
    }
    for (auto &item : ListItems())
    {
      if (auto *option = DynamicDowncast<HTMLOptionElement>(item.get()))
      {
        if (option->GetAttribute(u8"id") == name || option->GetAttribute(u8"name") == name)
        {
          return option;
        }
      }
    }
    return nullptr;
  }

  ExceptionOr<void> HTMLSelectElement::Add(const OptionOrOptGroupElement &element,
                                           const Maybe<HTMLElementOrInt> &before) noexcept
  {
    // The options collection's add(element, before), which this acts like.
    html::CEReactionsScope ceReactions;
    Ref<HTMLElement> toInsert = std::visit([](const auto &htmlElement) -> Ref<HTMLElement>
                                           { return ShareRef<HTMLElement>(*htmlElement); }, element);
    RefPtr<HTMLElement> beforeElement;
    if (before && std::holds_alternative<RefPtr<HTMLElement>>(*before))
    {
      beforeElement = std::get<RefPtr<HTMLElement>>(*before);
    }

    // 1. If element is an ancestor of the select element on which this is rooted, then throw a
    //    "HierarchyRequestError" DOMException.
    if (dom::TreeQueries::IsAncestor(*toInsert, *this))
    {
      return ExceptionCode::HierarchyRequestError;
    }

    // 2. If before is an element, but that element isn't a descendant of the select element on which this is
    //    rooted, then throw a "NotFoundError" DOMException.
    if (beforeElement && !dom::TreeQueries::IsDescendant(*beforeElement, *this))
    {
      return ExceptionCode::NotFoundError;
    }

    // 3. If element and before are the same element, then return.
    if (beforeElement.get() == toInsert.get())
    {
      return {};
    }

    // 4. Let reference be null.
    // 5. If before is a node, then set reference to before. Otherwise, if before is an integer and there is a
    //    beforeth node in this, then set reference to that node.
    RefPtr<HTMLElement> reference = beforeElement;
    if (before && std::holds_alternative<int32>(*before) && std::get<int32>(*before) >= 0)
    {
      reference = ShareRefPtr<HTMLElement>(Item(static_cast<uint32>(std::get<int32>(*before))));
    }

    // 6. Let parent be reference's parent node if reference is not null; otherwise the select element on
    //    which this is rooted.
    Ref<ContainerNode> parent =
      reference ? ShareRef(*reference->ParentNode()) : ShareRef<ContainerNode>(*this);

    // 7. Pre-insert element into parent node before reference.
    auto result = parent->InsertBefore(*toInsert, reference.get());
    if (result.HasException())
    {
      return result.ReleaseException();
    }
    return {};
  }

  void HTMLSelectElement::Remove(int32 optionIndex) noexcept
  {
    // To remove an option from the options collection given index:
    // https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#htmloptionscollection-remove-an-option
    html::CEReactionsScope ceReactions;

    // 1. If the number of nodes represented by collection is 0, then return.
    // 2. If index is not a number greater than or equal to 0 and less than the number of nodes represented by
    //    collection, then return.
    int32 listIndex = OptionToListIndex(optionIndex);
    if (listIndex < 0)
    {
      return;
    }

    // 3. Let element be the indexth element in collection.
    // 4. Remove element from its parent node.
    Ref<HTMLElement> item = ShareRef(*ListItems()[static_cast<size_t>(listIndex)]);
    (void)item->Remove();
  }

  ExceptionOr<void> HTMLSelectElement::SetItem(uint32 index, HTMLOptionElement *option) noexcept
  {
    // Setting a new or existing indexed property of the options collection.
    html::CEReactionsScope ceReactions;

    // 1. If value is null, then remove an option from collection given index and return.
    if (!option)
    {
      Remove(static_cast<int32>(index));
      return {};
    }

    // 2. Let length be the number of nodes represented by collection.
    uint32 length = Length();

    // 3. Let delta be index − length.
    int64 delta = static_cast<int64>(index) - static_cast<int64>(length);

    // 4. If delta is greater than 0, then append new option elements to the select element on which
    //    collection is rooted given delta.
    if (delta > 0)
    {
      // An index past the limit the length setter has does nothing, as in other browsers.
      if (index >= MaxSelectItems)
      {
        return {};
      }
      auto result = AppendNewOptionElements(static_cast<uint32>(delta));
      if (result.HasException())
      {
        return result;
      }
    }

    // 5. If delta is greater than or equal to 0, then append value to the select element on which collection
    //    is rooted. Otherwise, replace the indexth element in collection by value.
    if (delta >= 0)
    {
      auto result = AppendChild(*option);
      if (result.HasException())
      {
        return result.ReleaseException();
      }
      if (option->Selected())
      {
        OptionSelectionStateChanged(*option, true);
      }
    }
    else
    {
      Ref<HTMLOptionElement> item = ShareRef(*Item(index));
      auto result = item->ParentNode()->ReplaceChild(*option, *item);
      if (result.HasException())
      {
        return result.ReleaseException();
      }
    }

    return {};
  }

  Ref<HTMLCollection> HTMLSelectElement::SelectedOptions() noexcept
  {
    if (auto *selectedOptions = _selectedOptions.get())
    {
      return ShareRef(*selectedOptions);
    }
    Ref<LiveHTMLCollection> selectedOptions = CreateRef<SelectedOptionsCollection>(*this);
    _selectedOptions = CreateWeakPtr<HTMLCollection>(selectedOptions.get());
    return selectedOptions;
  }

  void HTMLSelectElement::RecalcListItems(bool updateSelectedStates,
                                          html::AllowStyleInvalidation allowStyleInvalidation) const noexcept
  {
    _listItems.clear();

    _shouldRecalcListItems = false;

    // https://html.spec.whatwg.org/multipage/form-elements.html#selectedness-setting-algorithm
    // (Steps 4 to 6, while finding the list of options; an option selected for being the first enabled one
    // is deselected by a later selected one.)
    RefPtr<HTMLOptionElement> foundSelected;
    auto handleOptionElement = [&](HTMLOptionElement &option)
    {
      _listItems.emplace_back(CreateWeakPtr(&option));
      if (updateSelectedStates && !_multiple)
      {
        if (option.SelectedWithoutUpdate())
        {
          if (foundSelected)
          {
            foundSelected->SetSelectedState(false, allowStyleInvalidation);
          }
          foundSelected = ShareRef(option);
        }
        else if (_size <= 1 && !foundSelected && !option.IsDisabledFormControl())
        {
          foundSelected = ShareRef(option);
          foundSelected->SetSelectedState(true, allowStyleInvalidation);
        }
      }
    };

    auto &select = const_cast<HTMLSelectElement &>(*this);
    for (auto *node = dom::TreeQueries::Next(select, &select); node;)
    {
      auto *descendant = DynamicDowncast<HTMLElement>(*node);
      if (!descendant)
      {
        node = dom::TreeQueries::Next(*node, &select);
        continue;
      }
      if (auto *option = DynamicDowncast<HTMLOptionElement>(*descendant))
      {
        handleOptionElement(*option);
        node = dom::TreeTraversal::NextSkippingChildren(*node, &select);
        continue;
      }
      if (Is<HTMLOptGroupElement>(*descendant))
      {
        _listItems.push_back(CreateWeakPtr(descendant));
        for (auto *optGroupNode = dom::TreeQueries::Next(*descendant, descendant); optGroupNode;)
        {
          auto *optGroupDescendant = DynamicDowncast<HTMLElement>(*optGroupNode);
          if (!optGroupDescendant)
          {
            optGroupNode = dom::TreeQueries::Next(*optGroupNode, descendant);
            continue;
          }
          if (auto *option = DynamicDowncast<HTMLOptionElement>(*optGroupDescendant))
          {
            handleOptionElement(*option);
            optGroupNode = dom::TreeTraversal::NextSkippingChildren(*optGroupNode, descendant);
            continue;
          }
          if (Is<HTMLOptGroupElement>(*optGroupDescendant) || Is<HTMLDataListElement>(*optGroupDescendant)
              || Is<HTMLSelectElement>(*optGroupDescendant) || Is<HTMLHRElement>(*optGroupDescendant))
          {
            optGroupNode = dom::TreeTraversal::NextSkippingChildren(*optGroupNode, descendant);
            continue;
          }
          optGroupNode = dom::TreeQueries::Next(*optGroupNode, descendant);
        }
        node = dom::TreeTraversal::NextSkippingChildren(*node, &select);
        continue;
      }
      if (Is<HTMLHRElement>(*descendant))
      {
        _listItems.push_back(CreateWeakPtr(descendant));
        node = dom::TreeTraversal::NextSkippingChildren(*node, &select);
        continue;
      }
      if (Is<HTMLDataListElement>(*descendant) || Is<HTMLSelectElement>(*descendant))
      {
        node = dom::TreeTraversal::NextSkippingChildren(*node, &select);
        continue;
      }
      node = dom::TreeQueries::Next(*node, &select);
    }
  }

  int32 HTMLSelectElement::SelectedIndex() const noexcept
  {
    int32 index = 0;

    // The first selected option's index.
    for (auto &element : ListItems())
    {
      if (auto *option = DynamicDowncast<HTMLOptionElement>(element.get()))
      {
        if (option->Selected())
        {
          return index;
        }
        ++index;
      }
    }

    return -1;
  }

  // https://html.spec.whatwg.org/multipage/form-elements.html#set-the-selected-index
  void HTMLSelectElement::SelectedIndex(int32 index) noexcept
  {
    // 1. Let firstMatchingOption be null.
    // 2. For each option of select's list of options:
    // 2a. Set option's selectedness to false.
    // 2b. If firstMatchingOption is null and option's index is equal to value, then set firstMatchingOption
    //     to option.
    // 3. If firstMatchingOption is not null, then set firstMatchingOption's selectedness to true and set
    //    firstMatchingOption's dirtiness to true.
    SelectOption(index, {SelectOptionFlag::DeselectOtherOptions, SelectOptionFlag::MakeOptionDirty});

    // 4. Update a select's descendant selectedcontent elements given select.
    html::FormControlAlgorithms::UpdateDescendantSelectedContents(*this);
  }

  DOMString HTMLSelectElement::Value() const noexcept
  {
    for (auto &item : ListItems())
    {
      if (auto *option = DynamicDowncast<HTMLOptionElement>(item.get()))
      {
        if (option->Selected())
        {
          return option->Value();
        }
      }
    }
    return {};
  }

  // https://html.spec.whatwg.org/multipage/form-elements.html#dom-select-value
  void HTMLSelectElement::Value(DOMStringView value) noexcept
  {
    // 1. Let firstMatchingOption be null.
    // 2. For each option of this's list of options:
    // 2a. Set option's selectedness to false.
    // 2b. If firstMatchingOption is null and option's value is equal to the given value, then set
    //     firstMatchingOption to option.
    // 3. If firstMatchingOption is not null, then set firstMatchingOption's selectedness to true and set
    //    firstMatchingOption's dirtiness to true.
    // 4. Update a select's descendant selectedcontent elements given this.
    // (Selecting the matching option's index, or none.)
    int32 optionIndex = 0;
    for (auto &item : ListItems())
    {
      if (auto *option = DynamicDowncast<HTMLOptionElement>(item.get()))
      {
        if (option->Value() == value)
        {
          SelectedIndex(optionIndex);
          return;
        }
        ++optionIndex;
      }
    }

    SelectedIndex(-1);
  }

  ExceptionOr<void> HTMLSelectElement::ShowPicker() noexcept
  {
    if (!NodeDocument().Frame())
    {
      return {};
    }

    if (!IsMutable())
    {
      return Exception(ExceptionCode::InvalidStateError,
                       u8"Select showPicker() cannot be used on immutable controls.");
    }

    auto *window = NodeDocument().Window();
    if (!window || !window->ConsumeTransientActivation())
    {
      return Exception(ExceptionCode::NotAllowedError, u8"Select showPicker() requires a user gesture.");
    }

    if (_contentsUseBaseAppearance)
    {
      OpenPicker(true);
    }
    else
    {
      ShowPopup();
    }
    return {};
  }

#pragma endregion

  // https://html.spec.whatwg.org/multipage/form-elements.html#focus-another-option
  void HTMLSelectElement::FocusOptionForKey(DOMStringView key) noexcept
  {
    List<HTMLOptionElement *> options;
    for (auto &item : ListItems())
    {
      if (auto *option = DynamicDowncast<HTMLOptionElement>(item.get());
          option && !option->IsDisabledFormControl() && RenderedStyleOf(*option))
      {
        options.push_back(option);
      }
    }
    if (options.empty())
    {
      return;
    }

    constexpr int32 pageStep = 10;
    int32 lastIndex = static_cast<int32>(options.size()) - 1;
    int32 current = -1;
    auto *focused = NodeDocument().FocusedElement();
    for (int32 index = 0; index <= lastIndex; ++index)
    {
      if (options[static_cast<size_t>(index)] == focused)
      {
        current = index;
        break;
      }
    }

    int32 next = current;
    if (key == u8"ArrowDown")
    {
      next = current + 1;
    }
    else if (key == u8"ArrowUp")
    {
      next = current < 0 ? lastIndex : current - 1;
    }
    else if (key == u8"Home")
    {
      next = 0;
    }
    else if (key == u8"End")
    {
      next = lastIndex;
    }
    else if (key == u8"PageDown")
    {
      next = current + pageStep;
    }
    else
    {
      next = current - pageStep;
    }
    options[static_cast<size_t>(std::clamp(next, 0, lastIndex))]->Focus();
  }

  void HTMLSelectElement::BaseAppearanceDefaultEventHandler(Event &event) noexcept
  {
    if (event.Type() == event_names::MouseDown)
    {
      auto *mouseEvent = DynamicDowncast<MouseEvent>(event);
      if (!mouseEvent || mouseEvent->Button() != 0)
      {
        return;
      }
      if (IsPickerOpen())
      {
        ClosePicker();
      }
      else
      {
        OpenPicker(false);
      }
      event.SetDefaultHandled();
      return;
    }

    if (event.Type() != event_names::KeyDown)
    {
      return;
    }
    auto *keyboardEvent = DynamicDowncast<KeyboardEvent>(event);
    if (!keyboardEvent)
    {
      return;
    }
    auto key = keyboardEvent->Key();
    bool isActivationKey = key == u8"Enter" || keyboardEvent->Key() == u8" ";
    bool isOptionKey = key == u8"ArrowDown" || key == u8"ArrowUp" || key == u8"Home" || key == u8"End"
                       || key == u8"PageDown" || key == u8"PageUp";

    if (!IsPickerOpen())
    {
      if (isActivationKey || key == u8"ArrowDown" || key == u8"ArrowUp")
      {
        OpenPicker(true);
        event.SetDefaultHandled();
      }
      return;
    }

    if (isOptionKey)
    {
      FocusOptionForKey(key);
      event.SetDefaultHandled();
    }
    else if (isActivationKey)
    {
      if (auto *option = DynamicDowncast<HTMLOptionElement>(NodeDocument().FocusedElement()))
      {
        PickOption(*option);
      }
      event.SetDefaultHandled();
    }
    else if (key == u8"Tab")
    {
      // The focus moves on, with the picker closed behind it.
      ClosePicker();
    }
  }

  HTMLSelectElement *HTMLSelectElement::FindOwnerSelect(ContainerNode *startNode,
                                                        ExcludeOptGroup excludeOptGroup) noexcept
  {
    if (!startNode)
    {
      return nullptr;
    }
    if (auto *select = DynamicDowncast<HTMLSelectElement>(*startNode))
    {
      return select;
    }
    if (Is<HTMLOptGroupElement>(*startNode))
    {
      if (excludeOptGroup == ExcludeOptGroup::Yes)
      {
        return nullptr;
      }
      return FindOwnerSelect(startNode->ParentNode(), ExcludeOptGroup::Yes);
    }
    if (Is<HTMLDataListElement>(*startNode) || Is<HTMLHRElement>(*startNode)
        || Is<HTMLOptionElement>(*startNode))
    {
      return nullptr;
    }
    return FindOwnerSelect(startNode->ParentNode(), excludeOptGroup);
  }

  bool HTMLSelectElement::UsesMenuList() const noexcept
  {
    if (RenderTheme::Singleton().DelegatesMenuListRendering())
    {
      return true;
    }

    return !_multiple && _size <= 1;
  }

  void HTMLSelectElement::SetOptionsChangedOnRenderer() noexcept
  {
    if (auto *renderMenuList = DynamicDowncast<RenderMenuList>(Renderer()))
    {
      renderMenuList->SetOptionsChanged(true);
    }
    else if (auto *renderListBox = DynamicDowncast<RenderListBox>(Renderer()))
    {
      renderListBox->SetOptionsChanged(true);
    }
  }

  void HTMLSelectElement::ShowPopup() noexcept
  {
    if (!layout::MenuListOf(this) || !RenderedStyleOf(*this))
    {
      return;
    }
    if (!_popup)
    {
      _popup = CreateUnique<html::SelectPopup>(*this);
    }
    _popup->Show();
  }

  void HTMLSelectElement::HidePopup() noexcept
  {
    if (_popup)
    {
      _popup->Hide();
    }
  }

  bool HTMLSelectElement::IsPopupVisible() const noexcept
  {
    return _popup && _popup->IsVisible();
  }

  void HTMLSelectElement::PopupItemsChanged() noexcept
  {
    if (_popup)
    {
      _popup->ItemsChanged();
    }
  }

  void HTMLSelectElement::DiscardPopup() noexcept
  {
    _popup = nullptr;
  }

  int32 HTMLSelectElement::VisibleRowCount() const noexcept
  {
    constexpr int32 defaultCount = 4;
    const auto *style = RenderedStyleOf(*this);
    if (style && style->FieldSizing() == css::computed::FieldSizing::Content)
    {
      return static_cast<int32>(ListItems().size());
    }
    return _size ? static_cast<int32>(_size) : defaultCount;
  }

  const List<WeakPtr<HTMLElement>> &HTMLSelectElement::ListItems() const noexcept
  {
    if (_shouldRecalcListItems)
    {
      RecalcListItems();
    }
    else
    {
#if KRYS_DEBUG
      auto items = _listItems;
      RecalcListItems(false);
      krys_debug_assert(
        std::ranges::equal(items, _listItems, [](auto &a, auto &b) { return a.get() == b.get(); }));
#endif
    }

    return _listItems;
  }

  void HTMLSelectElement::OptionSelectedByUser(int32 optionIndex, bool dispatchChangeEvent,
                                               bool allowMultipleSelection) noexcept
  {
    // A selection made for the user fires change as the user's own does.
    if (!UsesMenuList())
    {
      UpdateSelectedState(OptionToListIndex(optionIndex), allowMultipleSelection, false);
      UpdateValidity();
      // The selection is drawn in rows that stay as they are.
      MarkForLayout(dom::LayoutMark::NeedsRepaint);
      if (auto *renderer = Renderer())
      {
        renderer->UpdateFromElement();
      }
      if (dispatchChangeEvent)
      {
        ListBoxOnChange();
      }
      return;
    }

    // Bail out if this index is already the selected one, to avoid running unnecessary script when there is
    // no actual change. SelectOption doesn't behave this way, possibly because other callers need a change
    // event even in cases where the selected option is not changed.
    if (optionIndex == SelectedIndex())
    {
      return;
    }

    SelectOptionFlags flags {SelectOptionFlag::DeselectOtherOptions, SelectOptionFlag::UserDriven};
    if (dispatchChangeEvent)
    {
      flags.Add(SelectOptionFlag::DispatchChangeEvent);
    }
    SelectOption(optionIndex, flags);
  }

  void HTMLSelectElement::OptionElementChildrenChanged() noexcept
  {
    // A menu shows its option's text, and a list box is as wide as its widest.
    MarkForLayout(dom::LayoutMark::NeedsBoxes);
    SetOptionsChangedOnRenderer();
    InvalidateStyleForSubtree();
    UpdateValidity();
    CloneSelectedOptionIntoSelectButton();
  }

  HTMLSlotElement *HTMLSelectElement::SlotForHostChild(const Node &child) const noexcept
  {
    krys_debug_assert(child.ParentNode() == this);
    if (!UsesMenuList())
    {
      return _selectListBoxSlot.get();
    }
    if (Is<HTMLButtonElement>(child) && dom::TreeTraversal::FirstElementChild(*this) == &child)
    {
      return _selectButtonSlot.get();
    }
    return _selectPopoverSlot.get();
  }

  void HTMLSelectElement::ReassignSlots() noexcept
  {
    // Only for what the slots' names can't say. Inserting and removing other children assigns them already,
    // and reassigning during a removal would walk the composed tree through a slot that's still to hear of
    // it.
    auto *firstChild = dom::TreeTraversal::FirstElementChild(*this);
    auto *selectButton =
      UsesMenuList() && firstChild && Is<HTMLButtonElement>(*firstChild) ? firstChild : nullptr;
    if (selectButton == _selectButton.get() && UsesMenuList() == _slotsAreForMenuList)
    {
      return;
    }
    _selectButton = CreateWeakPtr(selectButton);
    _slotsAreForMenuList = UsesMenuList();
    if (auto *root = UserAgentShadowRoot())
    {
      dom::SlotAlgorithms::AssignSlottablesForTree(*root);
    }
  }

  bool HTMLSelectElement::SetContentsUseBaseAppearance(bool value) noexcept
  {
    if (_contentsUseBaseAppearance == value)
    {
      return false;
    }
    _contentsUseBaseAppearance = value;
    if (!value && IsPickerOpen())
    {
      (void)_selectPopover->HidePopoverInternal(html::FocusPreviousElement::No, html::FireEvents::No, false,
                                                nullptr);
    }
    return true;
  }

  bool HTMLSelectElement::IsPickerOpen() const noexcept
  {
    auto *selectPopover = _selectPopover.get();
    return selectPopover && selectPopover->IsPopoverShowing();
  }

  // https://html.spec.whatwg.org/multipage/form-elements.html#select-open-picker
  void HTMLSelectElement::OpenPicker(bool byKeyboard) noexcept
  {
    auto *selectPopover = _selectPopover.get();
    if (!selectPopover || IsPickerOpen())
    {
      return;
    }
    // 3. Run the show popover algorithm given select's select popover, false, and select.
    (void)selectPopover->ShowPopoverInternal(this, false);

    // The focus goes to the selected option, for the keys to move on from.
    if (!IsPickerOpen())
    {
      return;
    }
    (void)NodeDocument().UpdateLayout();
    auto *option = FirstSelectedOption();
    if (!option || option->IsDisabledFormControl())
    {
      for (auto &item : ListItems())
      {
        option = DynamicDowncast<HTMLOptionElement>(item.get());
        if (option && !option->IsDisabledFormControl())
        {
          break;
        }
        option = nullptr;
      }
    }
    if (option)
    {
      // As for any focus by the mouse, it isn't shown after a press.
      html::FocusOptions focusOptions;
      focusOptions.FocusVisible = byKeyboard;
      option->Focus(focusOptions);
    }
  }

  void HTMLSelectElement::ClosePicker() noexcept
  {
    if (!IsPickerOpen())
    {
      return;
    }
    (void)_selectPopover->HidePopoverInternal(html::FocusPreviousElement::No, html::FireEvents::Yes, false,
                                              nullptr);
    // The options are this element's children, so the popover doesn't see that the focus was inside it.
    auto *focused = NodeDocument().FocusedElement();
    if (focused && focused != this && Contains(focused))
    {
      Focus();
    }
  }

  // https://html.spec.whatwg.org/multipage/form-elements.html#concept-select-pick
  void HTMLSelectElement::PickOption(HTMLOptionElement &option) noexcept
  {
    // 1. If select has the multiple attribute or select is disabled, then return.
    if (_multiple || IsDisabledFormControl())
    {
      return;
    }
    // (Steps 2 and 3 are the callers'. Disabled options can't be picked.)
    if (!option.IsDisabledFormControl())
    {
      // 4. Set option's selectedness to true.
      // 5. Set option's dirtiness to true.
      // 6. Send select update notifications given select.
      OptionSelectedByUser(option.Index(), true);
    }
    // 7. If select is being rendered as a drop-down box with base appearance, then run the hide popover
    //    algorithm given select's select popover.
    ClosePicker();
  }

  void HTMLSelectElement::CloneSelectedOptionIntoSelectButton() noexcept
  {
    // 1. Let option be the first element of select's option list whose selectedness is set to true, if such
    //    an element exists; otherwise null.
    auto *option = FirstSelectedOption();
    // 2. Let text be the empty string.
    // 3. If option is not null, then set text to option's label.
    DOMString text = option ? DOMString(option->Label()) : DOMString();
    // 4. Set select's select fallback button text to text.
    if (auto *fallbackButtonText = _selectFallbackButtonText.get();
        fallbackButtonText && fallbackButtonText->TextContent().value_or(DOMString()) != text)
    {
      (void)fallbackButtonText->TextContent(krys::move(text));
    }
  }

  HTMLOptionElement *HTMLSelectElement::FirstSelectedOption() const noexcept
  {
    int32 index = SelectedIndex();
    return index >= 0 ? Item(static_cast<uint32>(index)) : nullptr;
  }

  void HTMLSelectElement::SetRecalcListItems() noexcept
  {
    _shouldRecalcListItems = true;
    // A change to the options drops the anchor of the user's range selection.
    _activeSelectionAnchorIndex = -1;
    // A menu shows its option's text, and a list box is as wide as its widest.
    MarkForLayout(dom::LayoutMark::NeedsBoxes);
    SetOptionsChangedOnRenderer();
    InvalidateStyleForSubtree();
    InvalidateSelectedItems();

    auto &document = NodeDocument();
    if (this == document.FocusedElement())
    {
      if (auto *frame = document.Frame())
      {
        frame->GetWebClient().FocusedSelectElementDidChangeOptions(*this);
      }
    }
  }

  void HTMLSelectElement::ResetSelectedness(bool hasChanged) noexcept
  {
    // 1. If the result of running the selectedness setting algorithm given select is true, then set
    //    hasChanged to true.
    // (Running it while finding the list of options again, and comparing the selected option.)
    RefPtr<HTMLOptionElement> previouslySelected = ShareRefPtr(FirstSelectedOption());
    SetRecalcListItems();
    UpdateListItemSelectedStates();
    UpdateValidity();
    if (FirstSelectedOption() != previouslySelected.get())
    {
      hasChanged = true;
    }

    // 2. If hasChanged is false, then return.
    if (!hasChanged)
    {
      return;
    }

    // 3. Update a select's descendant selectedcontent elements given select.
    html::FormControlAlgorithms::UpdateDescendantSelectedContents(*this);
  }

  void HTMLSelectElement::InvalidateSelectedItems() noexcept
  {
    if (auto *selectedOptions = _selectedOptions.get())
    {
      static_cast<LiveHTMLCollection *>(selectedOptions)->InvalidateCache();
    }
  }

  void HTMLSelectElement::UpdateListItemSelectedStates(
    html::AllowStyleInvalidation allowStyleInvalidation) noexcept
  {
    if (_shouldRecalcListItems)
    {
      RecalcListItems(true, allowStyleInvalidation);
    }
  }

  void HTMLSelectElement::OptionInserted(HTMLOptionElement &option) noexcept
  {
    if (Multiple())
    {
      return;
    }

    if (option.SelectedWithoutUpdate())
    {
      OptionSelectionStateChanged(option, true);
    }
    else
    {
      ScrollToSelection();
    }
  }

  void HTMLSelectElement::OptGroupInserted(HTMLOptGroupElement &optGroup) noexcept
  {
    if (Multiple())
    {
      return;
    }

    for (auto *child = optGroup.LastChild(); child; child = child->PreviousSibling())
    {
      if (auto *option = DynamicDowncast<HTMLOptionElement>(*child);
          option && option->SelectedWithoutUpdate())
      {
        OptionSelectionStateChanged(*option, true);
        return;
      }
    }
    ScrollToSelection();
  }

  void HTMLSelectElement::TypeAheadFind(KeyboardEvent &event) noexcept
  {
    int32 index = _typeAhead.HandleEvent(
      event, {html::TypeAhead::MatchMode::MatchPrefix, html::TypeAhead::MatchMode::CycleFirstChar});
    if (index < 0)
    {
      return;
    }
    SelectOption(ListToOptionIndex(index),
                 {SelectOptionFlag::DeselectOtherOptions, SelectOptionFlag::DispatchChangeEvent,
                  SelectOptionFlag::UserDriven});
    if (!UsesMenuList())
    {
      ListBoxOnChange();
    }
  }

  void HTMLSelectElement::AccessKeySetSelectedIndex(int32 index) noexcept
  {
    // The select is focused first.
    if (!Focused())
    {
      (void)AccessKeyAction(false);
    }

    // The option's selectedness toggles.
    auto &items = ListItems();
    int32 listIndex = OptionToListIndex(index);
    if (listIndex >= 0)
    {
      if (auto *option = DynamicDowncast<HTMLOptionElement>(items[static_cast<size_t>(listIndex)].get()))
      {
        if (option->Selected())
        {
          option->SetSelectedState(false);
        }
        else
        {
          SelectOption(index, {SelectOptionFlag::DispatchChangeEvent, SelectOptionFlag::UserDriven});
        }
      }
    }

    if (UsesMenuList())
    {
      DispatchChangeEventForMenuList();
    }
    else
    {
      ListBoxOnChange();
    }

    ScrollToSelection();
  }

  void HTMLSelectElement::DispatchChangeEventForMenuList() noexcept
  {
    krys_debug_assert(UsesMenuList());

    int32 selected = SelectedIndex();
    if (_lastOnChangeIndex != selected && _isProcessingUserDrivenChange)
    {
      _lastOnChangeIndex = selected;
      _isProcessingUserDrivenChange = false;
      DispatchFormControlInputEvent();
      DispatchFormControlChangeEvent();
    }
  }

  void HTMLSelectElement::ScrollToSelection() noexcept
  {
    if (UsesMenuList())
    {
      return;
    }

    if (auto *renderer = DynamicDowncast<RenderListBox>(Renderer()))
    {
      renderer->SelectionChanged();
    }
    if (auto *cache = NodeDocument().ExistingAXObjectCache())
    {
      cache->DeferSelectedChildrenChangedIfNeeded(*this);
    }
  }

  bool HTMLSelectElement::RevealListItem(int32 index, ScrollIsAnimated animated) noexcept
  {
    auto *view = NodeDocument().View();
    auto *scroller = view ? view->ScrollerOf(*this) : nullptr;
    auto rows = scroller ? painting::ListBoxRows::Of(*view->Placement(), *this) : null;
    if (!rows)
    {
      auto *listBox = DynamicDowncast<RenderListBox>(Renderer());
      return listBox && listBox->ScrollToRevealElementAtListIndex(index, animated);
    }
    // Judged by where a smooth scroll is going, so keys pressed in quick succession go on from there.
    const auto *animator = scroller->ExistingScrollAnimator();
    auto from = animator && scroller->GetScrollAnimationStatus() == ScrollAnimationStatus::Animating
                  ? RoundToInt(animator->DestinationOffset().Y())
                  : scroller->GetScrollPosition().Y();
    auto position = rows->PositionRevealing(index, from);
    if (!position)
    {
      return false;
    }
    scroller->ScrollToPosition(ScrollPosition(0, *position),
                               ScrollPositionChangeOptions::CreateProgrammaticWithOptions(animated));
    return true;
  }

  int32 HTMLSelectElement::ListIndexAt(PointF point) const noexcept
  {
    auto *view = NodeDocument().View();
    const auto *placement = view ? view->Placement() : nullptr;
    if (auto rows = placement ? painting::ListBoxRows::Of(*placement, *this) : null)
    {
      const auto &placed = placement->FragmentsOf(*this).front();
      auto local = placement->FromView(placed, point - ToSizeF(PointF(view->GetScrollPosition())));
      return local ? rows->IndexAt(LayoutPoint(RoundedPointI(*local - ToSizeF(placed.Rect.Location())))) : -1;
    }
    const auto *listBox = DynamicDowncast<RenderListBox>(Renderer());
    if (!listBox)
    {
      return -1;
    }
    auto local = RoundedPointI(listBox->AbsoluteToLocal(point, {MapCoordinatesMode::UseTransforms}));
    return listBox->ListIndexAtOffset(LayoutSize(local.X(), local.Y()));
  }

  void HTMLSelectElement::AutoscrollListBox() noexcept
  {
    auto *view = NodeDocument().View();
    auto mouse = view ? view->Frame().GetEventHandler().LastKnownMousePosition() : null;
    const auto *placement = mouse && view->ScrollerOf(*this) ? view->Placement() : nullptr;
    auto rows = placement ? painting::ListBoxRows::Of(*placement, *this) : null;
    if (!rows)
    {
      return;
    }
    auto point = PointF(FlooredPointI(view->WindowToContents(*mouse)));
    const auto &placed = placement->FragmentsOf(*this).front();
    auto local = placement->FromView(placed, point - ToSizeF(PointF(view->GetScrollPosition())));
    if (!local)
    {
      return;
    }
    // Past either end of the rows, the next one that way comes into view.
    auto fromTop = LayoutUnit(local->Y() - placed.Rect.Y());
    auto content = placed.Fragment->ContentBoxRect;
    auto next = fromTop < content.Y()      ? rows->FirstInView() - 1
                : fromTop > content.MaxY() ? rows->EndInView()
                                           : -1;
    auto index = RevealListItem(next, ScrollIsAnimated::No) ? next : ListIndexAt(point);
    if (index < 0 || IsDisabledFormControl())
    {
      return;
    }
    if (!_multiple)
    {
      SetActiveSelectionAnchorIndex(index);
    }
    SetActiveSelectionEndIndex(index);
    UpdateListBoxSelection(!_multiple);
  }

  bool HTMLSelectElement::CanSelectAll() const noexcept
  {
    return !UsesMenuList();
  }

  // Returns the first valid item `skip` items from `listIndex` in `direction` if there is one. Otherwise, it
  // returns the valid item closest to that boundary which is past `listIndex` if there is one. Otherwise, it
  // returns `listIndex`. Valid means that it is enabled and an option element.
  int32 HTMLSelectElement::NextValidIndex(int32 listIndex, SkipDirection direction, int32 skip) const noexcept
  {
    auto step = static_cast<int32>(direction);
    auto &listItems = ListItems();
    int32 lastGoodIndex = listIndex;
    auto size = static_cast<int32>(listItems.size());
    for (listIndex += step; listIndex >= 0 && listIndex < size; listIndex += step)
    {
      --skip;
      auto &listItem = *listItems[static_cast<size_t>(listIndex)];
      if (!listItem.IsDisabledFormControl() && Is<HTMLOptionElement>(listItem))
      {
        lastGoodIndex = listIndex;
        if (skip <= 0)
        {
          break;
        }
      }
    }
    return lastGoodIndex;
  }

  int32 HTMLSelectElement::NextSelectableListIndex(int32 startIndex) const noexcept
  {
    return NextValidIndex(startIndex, SkipDirection::Forwards, 1);
  }

  int32 HTMLSelectElement::PreviousSelectableListIndex(int32 startIndex) const noexcept
  {
    if (startIndex == -1)
    {
      startIndex = static_cast<int32>(ListItems().size());
    }
    return NextValidIndex(startIndex, SkipDirection::Backwards, 1);
  }

  int32 HTMLSelectElement::FirstSelectableListIndex() const noexcept
  {
    auto &items = ListItems();
    int32 index = NextValidIndex(static_cast<int32>(items.size()), SkipDirection::Backwards, INT_MAX);
    if (static_cast<size_t>(index) == items.size())
    {
      return -1;
    }
    return index;
  }

  int32 HTMLSelectElement::LastSelectableListIndex() const noexcept
  {
    return NextValidIndex(-1, SkipDirection::Forwards, INT_MAX);
  }

  // Returns the index of the next valid item one page away from `startIndex` in `direction`.
  int32 HTMLSelectElement::NextSelectableListIndexPageAway(int32 startIndex,
                                                           SkipDirection direction) const noexcept
  {
    auto &items = ListItems();

    // One row less than it shows, so one stays in view.
    int32 pageSize = layout::ListBoxOf(this) && RenderedStyleOf(*this) ? VisibleRowCount() - 1 : 0;

    // One page away, but not outside valid bounds. If there is a valid option item one page away, the index
    // is chosen. If there is no exact one page away valid option, returns startIndex or the most far index.
    int32 edgeIndex = direction == SkipDirection::Forwards ? 0 : static_cast<int32>(items.size()) - 1;
    int32 skipAmount =
      pageSize + (direction == SkipDirection::Forwards ? startIndex : edgeIndex - startIndex);
    return NextValidIndex(edgeIndex, direction, skipAmount);
  }

  void HTMLSelectElement::SelectAll() noexcept
  {
    krys_debug_assert(!UsesMenuList());
    if (!RenderedStyleOf(*this) || !_multiple)
    {
      return;
    }

    // Save the selection so it can be compared to the new SelectAll selection when dispatching change events.
    SaveLastSelection();

    _activeSelectionState = true;
    SetActiveSelectionAnchorIndex(NextSelectableListIndex(-1));
    SetActiveSelectionEndIndex(PreviousSelectableListIndex(-1));
    if (_activeSelectionAnchorIndex < 0)
    {
      return;
    }

    UpdateListBoxSelection(false);
    ListBoxOnChange();
    UpdateValidity();
  }

  int32 HTMLSelectElement::ListToOptionIndex(int32 listIndex) const noexcept
  {
    auto &items = ListItems();
    if (listIndex < 0 || listIndex >= static_cast<int32>(items.size())
        || !Is<HTMLOptionElement>(*items[static_cast<size_t>(listIndex)]))
    {
      return -1;
    }

    // Optgroups and hrs in the list don't count.
    int32 optionIndex = 0;
    for (int32 i = 0; i < listIndex; ++i)
    {
      if (Is<HTMLOptionElement>(*items[static_cast<size_t>(i)]))
      {
        ++optionIndex;
      }
    }

    return optionIndex;
  }

  void HTMLSelectElement::ListBoxOnChange() noexcept
  {
    krys_debug_assert(!UsesMenuList() || _multiple);

    auto &items = ListItems();

    // Without a saved selection to compare (or with a different number of items), change fires anyway.
    if (_lastOnChangeSelection.empty() || _lastOnChangeSelection.size() != items.size())
    {
      DispatchFormControlChangeEvent();
      return;
    }

    // Update _lastOnChangeSelection and fire DispatchFormControlChangeEvent.
    bool fireOnChange = false;
    for (size_t i = 0; i < items.size(); ++i)
    {
      auto *option = DynamicDowncast<HTMLOptionElement>(items[i].get());
      bool selected = option && option->Selected();
      if (selected != _lastOnChangeSelection[i])
      {
        fireOnChange = true;
      }
      _lastOnChangeSelection[i] = selected;
    }

    if (fireOnChange)
    {
      DispatchFormControlInputEvent();
      DispatchFormControlChangeEvent();
    }
  }

  void HTMLSelectElement::SelectOption(int32 optionIndex, SelectOptionFlags flags) noexcept
  {
    const auto previousIndex = SelectedIndex();
    bool shouldDeselect = !_multiple || flags.contains(SelectOptionFlag::DeselectOtherOptions);

    auto &items = ListItems();
    int32 listIndex = OptionToListIndex(optionIndex);

    RefPtr<HTMLElement> element;
    if (listIndex >= 0)
    {
      element = ShareRefPtr(items[static_cast<size_t>(listIndex)].get());
    }

    if (shouldDeselect)
    {
      DeselectItemsWithoutValidation(element.get());
    }

    if (auto *option = DynamicDowncast<HTMLOptionElement>(element.get()))
    {
      if (_activeSelectionAnchorIndex < 0 || shouldDeselect)
      {
        SetActiveSelectionAnchorIndex(listIndex);
      }
      if (_activeSelectionEndIndex < 0 || shouldDeselect)
      {
        SetActiveSelectionEndIndex(listIndex);
      }
      option->SetSelectedState(true);
      if (flags.ContainsAny({SelectOptionFlag::MakeOptionDirty, SelectOptionFlag::UserDriven}))
      {
        option->MakeDirty();
      }
    }

    // Picking an option sends select update notifications, which update the selectedcontent elements.
    if (flags.contains(SelectOptionFlag::UserDriven))
    {
      html::FormControlAlgorithms::UpdateDescendantSelectedContents(*this);
    }

    InvalidateSelectedItems();
    UpdateValidity();

    // The renderer shows the new selection (a menu list's text).
    MarkForLayout(UsesMenuList() ? dom::LayoutMark::NeedsBoxes : dom::LayoutMark::NeedsRepaint);
    if (auto *renderer = Renderer())
    {
      renderer->UpdateFromElement();
    }

    ScrollToSelection();

    if (UsesMenuList())
    {
      _isProcessingUserDrivenChange = flags.contains(SelectOptionFlag::UserDriven);
      if (flags.contains(SelectOptionFlag::DispatchChangeEvent))
      {
        DispatchChangeEventForMenuList();
      }
      if (auto *renderListBox = DynamicDowncast<RenderListBox>(Renderer()))
      {
        renderListBox->SelectionChanged();
      }
      auto *cache = NodeDocument().ExistingAXObjectCache();
      if (cache && SelectedIndex() != previousIndex)
      {
        cache->OnMenuListSelectionChanged(*this);
      }
    }
  }

  int32 HTMLSelectElement::OptionToListIndex(int32 optionIndex) const noexcept
  {
    auto &items = ListItems();
    auto listSize = static_cast<int32>(items.size());
    if (optionIndex < 0 || optionIndex >= listSize)
    {
      return -1;
    }

    int32 optionIndex2 = -1;
    for (int32 listIndex = 0; listIndex < listSize; ++listIndex)
    {
      if (Is<HTMLOptionElement>(*items[static_cast<size_t>(listIndex)]))
      {
        ++optionIndex2;
        if (optionIndex2 == optionIndex)
        {
          return listIndex;
        }
      }
    }

    return -1;
  }

  int32 HTMLSelectElement::ActiveSelectionStartListIndex() const noexcept
  {
    if (_activeSelectionAnchorIndex >= 0)
    {
      return _activeSelectionAnchorIndex;
    }
    return OptionToListIndex(SelectedIndex());
  }

  int32 HTMLSelectElement::ActiveSelectionEndListIndex() const noexcept
  {
    if (_activeSelectionEndIndex >= 0)
    {
      return _activeSelectionEndIndex;
    }
    return LastSelectedListIndex();
  }

  void HTMLSelectElement::SaveLastSelection() noexcept
  {
    if (UsesMenuList())
    {
      _lastOnChangeIndex = SelectedIndex();
      return;
    }

    _lastOnChangeSelection.clear();
    for (auto &element : ListItems())
    {
      auto *option = DynamicDowncast<HTMLOptionElement>(element.get());
      _lastOnChangeSelection.push_back(option && option->Selected());
    }
  }

  void HTMLSelectElement::SetActiveSelectionAnchorIndex(int32 index) noexcept
  {
    _activeSelectionAnchorIndex = index;

    // Cache the selection state so we can restore the old selection as the new selection pivots around this
    // anchor index.
    _cachedStateForActiveSelection.clear();
    for (auto &element : ListItems())
    {
      auto *option = DynamicDowncast<HTMLOptionElement>(element.get());
      _cachedStateForActiveSelection.push_back(option && option->Selected());
    }
  }

  void HTMLSelectElement::SetActiveSelectionEndIndex(int32 index) noexcept
  {
    _activeSelectionEndIndex = index;
  }

  void HTMLSelectElement::UpdateListBoxSelection(bool deselectOtherOptions) noexcept
  {
    krys_debug_assert(Renderer());
    krys_debug_assert(ListItems().empty() || _activeSelectionAnchorIndex >= 0);

    auto start = static_cast<uint32>(std::min(_activeSelectionAnchorIndex, _activeSelectionEndIndex));
    auto end = static_cast<uint32>(std::max(_activeSelectionAnchorIndex, _activeSelectionEndIndex));

    auto &items = ListItems();
    for (uint32 i = 0; i < items.size(); ++i)
    {
      auto *element = DynamicDowncast<HTMLOptionElement>(items[i].get());
      if (!element || element->IsDisabledFormControl())
      {
        continue;
      }

      if (i >= start && i <= end)
      {
        element->SetSelectedState(_activeSelectionState);
      }
      else if (deselectOtherOptions || i >= _cachedStateForActiveSelection.size())
      {
        element->SetSelectedState(false);
      }
      else
      {
        element->SetSelectedState(_cachedStateForActiveSelection[i]);
      }
    }

    InvalidateSelectedItems();
    ScrollToSelection();
    UpdateValidity();
  }

  void HTMLSelectElement::OptionSelectionStateChanged(HTMLOptionElement &option,
                                                      bool optionIsSelected) noexcept
  {
    krys_debug_assert(option.OwnerSelectElement() == this);
    if (optionIsSelected)
    {
      SelectOption(option.Index());
    }
    else if (!UsesMenuList())
    {
      SelectOption(-1);
    }
    else
    {
      SelectOption(NextSelectableListIndex(-1));
    }
  }

  DOMString HTMLSelectElement::FormControlType() const noexcept
  {
    return _multiple ? u8"select-multiple" : u8"select-one";
  }

  // https://html.spec.whatwg.org/multipage/form-elements.html#placeholder-label-option
  bool HTMLSelectElement::HasPlaceholderLabelOption() const noexcept
  {
    // The select element has no placeholder label option if it has an attribute "multiple" specified or a
    // display size of non-1.
    //
    // The condition "Size() > 1" is used rather than "Size() != 1" because Size() is 0 when the size
    // attribute is absent or invalid, in which case the display size is the default: 1 for non-multiple
    // select elements and 4 for multiple ones.
    if (Multiple() || Size() > 1)
    {
      return false;
    }

    // The first option element in the list of options, if its value is the empty string and it has no
    // ancestor optgroup in between itself and the select element.
    auto *option = Item(0);
    if (!option || !option->Value().empty())
    {
      return false;
    }
    for (auto *ancestor = option->ParentNode(); ancestor && ancestor != this;
         ancestor = ancestor->ParentNode())
    {
      if (Is<HTMLOptGroupElement>(*ancestor))
      {
        return false;
      }
    }
    return true;
  }

  bool HTMLSelectElement::ValueMissing() const noexcept
  {
    if (!WillValidate())
    {
      return false;
    }

    if (!IsRequired())
    {
      return false;
    }

    int32 firstSelectionIndex = SelectedIndex();

    // If a non-placeholder label option is selected (firstSelectionIndex > 0), it's not value-missing.
    return firstSelectionIndex < 0 || (!firstSelectionIndex && HasPlaceholderLabelOption());
  }

  void HTMLSelectElement::DeselectItemsWithoutValidation(HTMLElement *elementToExclude) noexcept
  {
    for (auto &element : ListItems())
    {
      if (element.get() == elementToExclude)
      {
        continue;
      }
      if (auto *option = DynamicDowncast<HTMLOptionElement>(element.get()))
      {
        option->SetSelectedState(false);
      }
    }
    InvalidateSelectedItems();
  }

  void HTMLSelectElement::ParseMultipleAttribute(bool present) noexcept
  {
    bool oldUsesMenuList = UsesMenuList();
    bool oldMultiple = _multiple;
    int32 oldSelectedIndex = SelectedIndex();
    _multiple = present;
    UpdateValidity();
    if (oldUsesMenuList != UsesMenuList())
    {
      InvalidateStyleAndRenderersForSubtree();
    }
    // https://html.spec.whatwg.org/#reset-a-select's-selectedness
    if (oldMultiple != _multiple)
    {
      // 1. If the multiple attribute was removed, then set the selectedness of all but the first option
      //    element with its selectedness set to true in select's list of options to false.
      if (oldSelectedIndex >= 0)
      {
        SelectOption(oldSelectedIndex, {SelectOptionFlag::DeselectOtherOptions});
      }
      // 2. Reset a select's selectedness given select and true.
      ResetSelectedness(true);
    }
  }

  bool HTMLSelectElement::AppendFormData(html::DOMFormData &formData) noexcept
  {
    auto name = Name();
    if (name.empty())
    {
      return false;
    }

    bool successful = false;
    for (auto &element : ListItems())
    {
      auto *option = DynamicDowncast<HTMLOptionElement>(element.get());
      if (option && option->Selected() && !option->IsDisabledFormControl())
      {
        formData.Append(name, option->Value());
        successful = true;
      }
    }

    // It's possible that this is a menu list with multiple options and nothing will be submitted
    // (!successful). We won't send an unselected non-disabled option as fallback. This behavior matches other
    // browsers.
    return successful;
  }

  // https://html.spec.whatwg.org/multipage/form-elements.html#the-select-element:concept-form-reset-control
  void HTMLSelectElement::Reset() noexcept
  {
    // 1. Set selectElement's user validity to false.
    // (SetInteractedWithSinceLastFormSubmitEvent below.)
    RefPtr<HTMLOptionElement> firstOption;
    RefPtr<HTMLOptionElement> selectedOption;

    // 2. For each optionElement of selectElement's list of options:
    for (auto &element : ListItems())
    {
      auto *option = DynamicDowncast<HTMLOptionElement>(element.get());
      if (!option)
      {
        continue;
      }

      // 2b. Set optionElement's dirtiness to false.
      option->ResetDirtiness();

      // 2a. If optionElement has a selected attribute, then set optionElement's selectedness to true;
      //     otherwise set it to false.
      // 3. Run the selectedness setting algorithm given selectElement.
      // (Both at once, keeping the last selected option and the first enabled one.)
      if (option->HasAttribute(u8"selected"))
      {
        if (selectedOption && !_multiple)
        {
          selectedOption->SetSelectedState(false);
        }
        option->SetSelectedState(true);
        selectedOption = ShareRef(*option);
      }
      else
      {
        option->SetSelectedState(false);
      }

      if (!firstOption && !option->IsDisabledFormControl())
      {
        firstOption = ShareRef(*option);
      }
    }

    if (!selectedOption && firstOption && !_multiple && _size <= 1)
    {
      firstOption->SetSelectedState(true);
    }

    // 4. Update a select's descendant selectedcontent elements given selectElement.
    html::FormControlAlgorithms::UpdateDescendantSelectedContents(*this);
    SetInteractedWithSinceLastFormSubmitEvent(false);
    InvalidateSelectedItems();
    // A menu shows its option's text, and a list box is as wide as its widest.
    MarkForLayout(dom::LayoutMark::NeedsBoxes);
    SetOptionsChangedOnRenderer();
    InvalidateStyleForSubtree();
    UpdateValidity();
  }

  RenderPtr<RenderElement> HTMLSelectElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    if (UsesMenuList())
    {
      if (style.UsedAppearance() == css::computed::Appearance::BaseSelect)
      {
        return HTMLFormControlElement::CreateElementRenderer(krys::move(style));
      }
      return CreateRenderer<RenderMenuList>(*this, krys::move(style));
    }
    return CreateRenderer<RenderListBox>(*this, krys::move(style));
  }

  bool HTMLSelectElement::ChildShouldCreateRenderer(const Node &child) const noexcept
  {
    if (!HTMLFormControlElement::ChildShouldCreateRenderer(child))
    {
      return false;
    }
    if (!UsesMenuList())
    {
      return Is<HTMLOptionElement>(child) || Is<HTMLOptGroupElement>(child)
             || &child == _selectListBoxSlot.get();
    }
    return _contentsUseBaseAppearance;
  }

  void HTMLSelectElement::DidRecalcStyle(EnumSet<css::StyleChange> styleChange) noexcept
  {
    // Even though the options didn't necessarily change, we will call SetOptionsChangedOnRenderer for its
    // side effect of recomputing the width of the element. We need to do that if the style change included a
    // change in zoom level.
    SetOptionsChangedOnRenderer();
    HTMLFormControlElement::DidRecalcStyle(styleChange);
  }

  bool HTMLSelectElement::PlatformHandleKeydownEvent(KeyboardEvent &event) noexcept
  {
    if (!RenderTheme::Singleton().PopsMenuByArrowKeys())
    {
      return false;
    }

    if (!NodeDocument().GetSettings().SpatialNavigationEnabled)
    {
      if (event.Key() == u8"ArrowDown" || event.Key() == u8"ArrowUp")
      {
        Focus();
        NodeDocument().UpdateStyleIfNeeded();
        // Calling Focus() may cause us to lose our renderer. Return true so that our caller doesn't process
        // the event further, but don't set the event as handled.
        if (!UsesMenuList() || !RenderedStyleOf(*this))
        {
          return true;
        }

        // Save the selection so it can be compared to the new selection when dispatching change events
        // during SelectOption, which gets called from the menu list when the user makes a selection from the
        // menu.
        SaveLastSelection();
        ShowPopup();
        event.SetDefaultHandled();
      }
      return true;
    }

    return false;
  }

  void HTMLSelectElement::MenuListDefaultEventHandler(Event &event) noexcept
  {
    if (event.Type() == event_names::KeyDown)
    {
      auto *keyboardEvent = DynamicDowncast<KeyboardEvent>(event);
      if (!keyboardEvent)
      {
        return;
      }

      if (PlatformHandleKeydownEvent(*keyboardEvent))
      {
        return;
      }

      // When using spatial navigation, we want to be able to navigate away from the select element when the
      // user hits any of the arrow keys, instead of changing the selection.
      if (NodeDocument().GetSettings().SpatialNavigationEnabled)
      {
        if (!_activeSelectionState)
        {
          return;
        }
      }

      auto key = keyboardEvent->Key();
      bool handled = true;
      auto &listItems = ListItems();
      int32 listIndex = OptionToListIndex(SelectedIndex());

      // When using caret browsing, we want to be able to move the focus out of the select element when user
      // hits a left or right arrow key.
      if (NodeDocument().GetSettings().CaretBrowsingEnabled)
      {
        if (key == u8"ArrowLeft" || key == u8"ArrowRight")
        {
          return;
        }
      }

      if (key == u8"ArrowDown" || key == u8"ArrowRight")
      {
        listIndex = NextValidIndex(listIndex, SkipDirection::Forwards, 1);
      }
      else if (key == u8"ArrowUp" || key == u8"ArrowLeft")
      {
        listIndex = NextValidIndex(listIndex, SkipDirection::Backwards, 1);
      }
      else if (key == u8"PageDown")
      {
        listIndex = NextValidIndex(listIndex, SkipDirection::Forwards, 3);
      }
      else if (key == u8"PageUp")
      {
        listIndex = NextValidIndex(listIndex, SkipDirection::Backwards, 3);
      }
      else if (key == u8"Home")
      {
        listIndex = NextValidIndex(-1, SkipDirection::Forwards, 1);
      }
      else if (key == u8"End")
      {
        listIndex = NextValidIndex(static_cast<int32>(listItems.size()), SkipDirection::Backwards, 1);
      }
      else
      {
        handled = false;
      }

      if (handled && static_cast<size_t>(listIndex) < listItems.size())
      {
        SelectOption(ListToOptionIndex(listIndex),
                     {SelectOptionFlag::DeselectOtherOptions, SelectOptionFlag::DispatchChangeEvent,
                      SelectOptionFlag::UserDriven});
      }

      if (handled)
      {
        keyboardEvent->SetDefaultHandled();
      }
    }

    // Use key press event here since sending simulated mouse events on key down blocks the proper sending of
    // the key press event.
    if (event.Type() == event_names::KeyPress)
    {
      auto *keyboardEvent = DynamicDowncast<KeyboardEvent>(event);
      if (!keyboardEvent)
      {
        return;
      }

      int32 keyCode = keyboardEvent->KeyCode();
      bool handled = false;

      if (keyCode == ' ' && NodeDocument().GetSettings().SpatialNavigationEnabled)
      {
        // With spatial navigation, space switches the arrow keys between changing the selection and
        // navigating.
        _activeSelectionState = !_activeSelectionState;
        keyboardEvent->SetDefaultHandled();
        return;
      }

      if (RenderTheme::Singleton().PopsMenuBySpaceOrReturn())
      {
        if (keyCode == ' ' || keyCode == '\r')
        {
          Focus();
          NodeDocument().UpdateStyleIfNeeded();

          // Focusing may have removed the renderer, or made it a list box.
          if (!UsesMenuList() || !RenderedStyleOf(*this))
          {
            return;
          }

          // Save the selection so it can be compared to the new selection when dispatching change events
          // during SelectOption, which gets called from the menu list when the user makes a selection from
          // the menu.
          SaveLastSelection();
          ShowPopup();
          handled = true;
        }
      }
      else if (RenderTheme::Singleton().PopsMenuByArrowKeys())
      {
        if (keyCode == ' ')
        {
          Focus();
          NodeDocument().UpdateStyleIfNeeded();

          // Focusing may have removed the renderer, or made it a list box.
          if (!UsesMenuList() || !RenderedStyleOf(*this))
          {
            return;
          }

          // Save the selection so it can be compared to the new selection when dispatching change events
          // during SelectOption, which gets called from the menu list when the user makes a selection from
          // the menu.
          SaveLastSelection();
          ShowPopup();
          handled = true;
        }
        else if (keyCode == '\r')
        {
          if (RefPtr<HTMLFormElement> form = ShareRefPtr(Form()))
          {
            form->SubmitImplicitly(*keyboardEvent, false);
          }
          DispatchChangeEventForMenuList();
          handled = true;
        }
      }

      if (handled)
      {
        keyboardEvent->SetDefaultHandled();
      }
    }

    if (auto *mouseEvent = DynamicDowncast<MouseEvent>(event);
        mouseEvent && event.Type() == event_names::MouseDown && mouseEvent->Button() == 0)
    {
      Focus();
      NodeDocument().UpdateStyleIfNeeded();

      if (UsesMenuList() && RenderedStyleOf(*this))
      {
        // Save the selection so it can be compared to the new selection when we call onChange during
        // SelectOption, which gets called from the menu list when the user makes a selection from the menu.
        SaveLastSelection();
        ShowPopup();
      }
      event.SetDefaultHandled();
    }

    if (event.Type() == event_names::Blur && !Focused())
    {
      if (IsPopupVisible())
      {
        HidePopup();
      }
    }
  }

  void HTMLSelectElement::UpdateSelectedState(int32 listIndex, bool multi, bool shift) noexcept
  {
    auto &items = ListItems();
    auto listSize = static_cast<int32>(items.size());
    if (listIndex < 0 || listIndex >= listSize)
    {
      return;
    }

    Ref<HTMLElement> clickedElement = ShareRef(*items[static_cast<size_t>(listIndex)]);
    if (Is<HTMLOptGroupElement>(*clickedElement))
    {
      return;
    }

    // Save the selection so it can be compared to the new selection when dispatching change events during
    // mouseup, or after autoscroll finishes.
    SaveLastSelection();

    _activeSelectionState = true;

    bool shiftSelect = _multiple && shift;
    bool multiSelect = _multiple && multi && !shift;

    if (auto *option = DynamicDowncast<HTMLOptionElement>(*clickedElement))
    {
      // Keep track of whether an active selection (like during drag selection), should select or deselect.
      if (option->Selected() && multiSelect)
      {
        _activeSelectionState = false;
      }
      if (!_activeSelectionState)
      {
        option->SetSelectedState(false);
      }
    }

    // If we're not in any special multiple selection mode, then deselect all other items, excluding the
    // clicked option. If no option was clicked, then this will deselect all items in the list.
    if (!shiftSelect && !multiSelect)
    {
      DeselectItemsWithoutValidation(clickedElement.get());
    }

    // If the anchor hasn't been set, and we're doing a single selection or a shift selection, then initialize
    // the anchor to the first selected index.
    if (_activeSelectionAnchorIndex < 0 && !multiSelect)
    {
      SetActiveSelectionAnchorIndex(SelectedIndex());
    }

    if (auto *option = DynamicDowncast<HTMLOptionElement>(*clickedElement);
        option && !option->IsDisabledFormControl())
    {
      option->SetSelectedState(true);
      option->MakeDirty();
    }

    // If there was no SelectedIndex() for the previous initialization, or if we're doing a single selection,
    // or a multiple selection (using cmd or ctrl), then initialize the anchor index to the listIndex that
    // just got clicked.
    if (_activeSelectionAnchorIndex < 0 || !shiftSelect)
    {
      SetActiveSelectionAnchorIndex(listIndex);
    }

    InvalidateSelectedItems();
    SetActiveSelectionEndIndex(listIndex);
    UpdateListBoxSelection(!multiSelect);

    // Picking an option sends select update notifications, which update the selectedcontent elements.
    html::FormControlAlgorithms::UpdateDescendantSelectedContents(*this);
  }

  void HTMLSelectElement::ListBoxDefaultEventHandler(Event &event) noexcept
  {
    KRYS_MAYBE_UNUSED auto &listItems = ListItems();

    auto *mouseEvent = DynamicDowncast<MouseEvent>(event);
    if (event.Type() == event_names::MouseDown && mouseEvent && mouseEvent->Button() == 0)
    {
      Focus();
      NodeDocument().UpdateStyleIfNeeded();

      // Calling Focus() may remove or change our renderer, in which case we don't want to handle the event
      // further.
      if (!layout::ListBoxOf(this) || !RenderedStyleOf(*this))
      {
        return;
      }

      auto absoluteLocation = mouseEvent->AbsoluteLocation();
      int32 listIndex = ListIndexAt(
        PointF(static_cast<float>(absoluteLocation.X()), static_cast<float>(absoluteLocation.Y())));
      if (listIndex >= 0)
      {
        if (!IsDisabledFormControl())
        {
          UpdateSelectedState(listIndex, mouseEvent->CtrlKey(), mouseEvent->ShiftKey());
        }
        if (auto *frame = NodeDocument().Frame())
        {
          frame->GetEventHandler().SetMouseDownMayStartAutoscroll();
        }

        mouseEvent->SetDefaultHandled();
      }
    }
    else if (event.Type() == event_names::MouseMove && mouseEvent)
    {
      auto *view = NodeDocument().View();
      const auto *scroller = view ? view->ScrollerOf(*this) : nullptr;
      const auto *renderListBox = scroller ? nullptr : DynamicDowncast<RenderListBox>(Renderer());
      if (scroller ? scroller->CanAutoscroll()
                   : renderListBox && renderListBox->CanBeScrolledAndHasScrollableArea())
      {
        return;
      }

      if (mouseEvent->Button() != 0 || !mouseEvent->ButtonDown())
      {
        return;
      }

      auto absoluteLocation = mouseEvent->AbsoluteLocation();
      int32 listIndex = ListIndexAt(
        PointF(static_cast<float>(absoluteLocation.X()), static_cast<float>(absoluteLocation.Y())));
      if (listIndex >= 0)
      {
        if (!IsDisabledFormControl())
        {
          if (_multiple)
          {
            // Shift extends a selection only if there is one.
            if (_activeSelectionAnchorIndex < 0)
            {
              return;
            }

            SetActiveSelectionEndIndex(listIndex);
            UpdateListBoxSelection(false);
          }
          else
          {
            SetActiveSelectionAnchorIndex(listIndex);
            SetActiveSelectionEndIndex(listIndex);
            UpdateListBoxSelection(true);
          }
        }
        mouseEvent->SetDefaultHandled();
      }
    }
    else if (event.Type() == event_names::MouseUp && mouseEvent && mouseEvent->Button() == 0
             && NodeDocument().Frame()
             && NodeDocument().Frame()->GetEventHandler().AutoscrollTarget() != this)
    {
      // The press or drag ended outside the options.
      if (_lastOnChangeSelection.empty())
      {
        return;
      }
      // This makes sure we fire DispatchFormControlChangeEvent for a single click. For drag selection,
      // onChange will fire when the autoscroll timer stops.
      ListBoxOnChange();
    }
    else if (event.Type() == event_names::KeyDown)
    {
      auto *keyboardEvent = DynamicDowncast<KeyboardEvent>(event);
      if (!keyboardEvent)
      {
        return;
      }

      const auto *style = RenderedStyleOf(*this);
      bool isHorizontalWritingMode = !style || style->GetWritingMode().IsHorizontal();
      bool isBlockFlipped = style && style->GetWritingMode().IsBlockFlipped();

      DOMStringView nextKey = isHorizontalWritingMode ? u8"ArrowDown" : u8"ArrowRight";
      DOMStringView previousKey = isHorizontalWritingMode ? u8"ArrowUp" : u8"ArrowLeft";
      if (isBlockFlipped)
      {
        std::swap(nextKey, previousKey);
      }

      auto key = keyboardEvent->Key();

      bool handled = false;
      int32 endIndex = 0;
      if (_activeSelectionEndIndex < 0)
      {
        // The range's end starts at the last selected item.
        if (key == nextKey || key == u8"PageDown")
        {
          int32 startIndex = LastSelectedListIndex();
          handled = true;
          if (key == nextKey)
          {
            endIndex = NextSelectableListIndex(startIndex);
          }
          else
          {
            endIndex = NextSelectableListIndexPageAway(startIndex, SkipDirection::Forwards);
          }
        }
        else if (key == previousKey || key == u8"PageUp")
        {
          int32 startIndex = OptionToListIndex(SelectedIndex());
          handled = true;
          if (key == previousKey)
          {
            endIndex = PreviousSelectableListIndex(startIndex);
          }
          else
          {
            endIndex = NextSelectableListIndexPageAway(startIndex, SkipDirection::Backwards);
          }
        }
      }
      else
      {
        // Otherwise it moves from where it is.
        if (key == nextKey)
        {
          endIndex = NextSelectableListIndex(_activeSelectionEndIndex);
          handled = true;
        }
        else if (key == previousKey)
        {
          endIndex = PreviousSelectableListIndex(_activeSelectionEndIndex);
          handled = true;
        }
        else if (key == u8"PageDown")
        {
          endIndex = NextSelectableListIndexPageAway(_activeSelectionEndIndex, SkipDirection::Forwards);
          handled = true;
        }
        else if (key == u8"PageUp")
        {
          endIndex = NextSelectableListIndexPageAway(_activeSelectionEndIndex, SkipDirection::Backwards);
          handled = true;
        }
      }
      if (key == u8"Home")
      {
        endIndex = FirstSelectableListIndex();
        handled = true;
      }
      else if (key == u8"End")
      {
        endIndex = LastSelectableListIndex();
        handled = true;
      }

      if (NodeDocument().GetSettings().SpatialNavigationEnabled)
      {
        // At an edge, the arrow key navigates out of the list box.
        if (key == u8"ArrowLeft" || key == u8"ArrowRight"
            || ((key == u8"ArrowDown" || key == u8"ArrowUp") && endIndex == _activeSelectionEndIndex))
        {
          return;
        }
      }

      if (endIndex >= 0 && handled)
      {
        // Save the selection so it can be compared to the new selection when dispatching change events
        // immediately after making the new selection.
        SaveLastSelection();

        krys_debug_assert(listItems.empty() || static_cast<size_t>(endIndex) < listItems.size());
        SetActiveSelectionEndIndex(endIndex);

        _allowsNonContiguousSelection =
          _multiple && (NodeDocument().GetSettings().SpatialNavigationEnabled || keyboardEvent->CtrlKey());
        bool selectNewItem = keyboardEvent->ShiftKey() || !_allowsNonContiguousSelection;

        if (selectNewItem)
        {
          _activeSelectionState = true;
        }
        // If the anchor is uninitialized, or if we're going to deselect all other options, then set the
        // anchor index equal to the end index.
        bool deselectOthers = !_multiple || (!keyboardEvent->ShiftKey() && selectNewItem);
        if (_activeSelectionAnchorIndex < 0 || deselectOthers)
        {
          if (deselectOthers)
          {
            DeselectItemsWithoutValidation();
          }
          SetActiveSelectionAnchorIndex(_activeSelectionEndIndex);
        }

        auto *frame = NodeDocument().Frame();
        (void)RevealListItem(endIndex, frame ? frame->GetEventHandler().KeyboardScrollIsAnimated()
                                             : ScrollIsAnimated::No);
        if (selectNewItem)
        {
          UpdateListBoxSelection(deselectOthers);
          ListBoxOnChange();
        }
        else
        {
          ScrollToSelection();
        }

        keyboardEvent->SetDefaultHandled();
      }
    }
    else if (event.Type() == event_names::KeyPress)
    {
      auto *keyboardEvent = DynamicDowncast<KeyboardEvent>(event);
      if (!keyboardEvent)
      {
        return;
      }

      int32 keyCode = keyboardEvent->KeyCode();
      if (keyCode == '\r')
      {
        if (RefPtr<HTMLFormElement> form = ShareRefPtr(Form()))
        {
          form->SubmitImplicitly(*keyboardEvent, false);
        }
        keyboardEvent->SetDefaultHandled();
      }
      else if (_multiple && keyCode == ' ' && _allowsNonContiguousSelection)
      {
        // Space toggles whether moving changes the selection.
        _activeSelectionState = !_activeSelectionState;
        krys_debug_assert(_activeSelectionEndIndex >= 0);
        krys_debug_assert(_activeSelectionEndIndex < static_cast<int32>(listItems.size()));
        krys_debug_assert(Is<HTMLOptionElement>(*listItems[static_cast<size_t>(_activeSelectionEndIndex)]));
        UpdateSelectedState(_activeSelectionEndIndex, true, false);
        ListBoxOnChange();
        keyboardEvent->SetDefaultHandled();
      }
    }
  }

  void HTMLSelectElement::DefaultEventHandler(Event &event) noexcept
  {
    if (!RenderedStyleOf(*this))
    {
      return;
    }

    if (IsDisabledFormControl())
    {
      HTMLFormControlElement::DefaultEventHandler(event);
      return;
    }

    if (_contentsUseBaseAppearance)
    {
      BaseAppearanceDefaultEventHandler(event);
    }
    else if (UsesMenuList())
    {
      MenuListDefaultEventHandler(event);
    }
    else
    {
      ListBoxDefaultEventHandler(event);
    }
    if (event.DefaultHandled())
    {
      return;
    }

    if (event.Type() == event_names::KeyPress)
    {
      if (auto *keyboardEvent = DynamicDowncast<KeyboardEvent>(event))
      {
        if (!keyboardEvent->CtrlKey() && !keyboardEvent->AltKey() && !keyboardEvent->MetaKey()
            && text::IsPrintable(static_cast<char32>(keyboardEvent->CharCode())))
        {
          TypeAheadFind(*keyboardEvent);
          event.SetDefaultHandled();
          return;
        }
      }
    }
    HTMLFormControlElement::DefaultEventHandler(event);
  }

  void HTMLSelectElement::DispatchFocusEvent(EventTarget *relatedTarget,
                                             const html::FocusOptions &options) noexcept
  {
    // Save the selection so it can be compared to the new selection when dispatching change events during
    // blur event dispatch.
    if (UsesMenuList())
    {
      SaveLastSelection();
    }
    HTMLFormControlElement::DispatchFocusEvent(relatedTarget, options);
  }

  void HTMLSelectElement::DispatchBlurEvent(EventTarget *relatedTarget) noexcept
  {
    // We only need to fire change events here for menu lists, because we fire change events for list boxes
    // whenever the selection change is actually made. This matches other browsers' behavior.
    if (UsesMenuList())
    {
      DispatchChangeEventForMenuList();
    }
    HTMLFormControlElement::DispatchBlurEvent(relatedTarget);
  }

  void HTMLSelectElement::OnChildrenChanged() noexcept
  {
    ReassignSlots();
    SetRecalcListItems();
    UpdateValidity();
    _lastOnChangeSelection.clear();

    HTMLFormControlElement::OnChildrenChanged();
  }

  void HTMLSelectElement::OnAttributeChanged(const DOMStringAtom &localName, Maybe<DOMStringView> oldValue,
                                             Maybe<DOMStringView> value,
                                             const DOMStringAtom &namespaceURI) noexcept
  {
    HTMLFormControlElement::OnAttributeChanged(localName, oldValue, value, namespaceURI);
    if (namespaceURI != null)
    {
      return;
    }
    if (localName == u8"size" || localName == u8"multiple")
    {
      ReassignSlots();
    }

    if (localName == u8"size")
    {
      uint32 oldSize = _size;
      uint32 size = LimitToOnlyHTMLNonNegative(value);

      // The items' selectedness is settled before the size changes how the select draws.
      if (oldSize != size)
      {
        UpdateListItemSelectedStates();
      }

      _size = size;
      UpdateValidity();
      if (_size != oldSize)
      {
        InvalidateStyleAndRenderersForSubtree();

        // Whenever a select element's size attribute is set, changed, or removed, reset a select's
        // selectedness given the select element and false.
        ResetSelectedness(false);
      }
    }
    else if (localName == u8"multiple")
    {
      ParseMultipleAttribute(value.has_value());
    }
  }

  void HTMLSelectElement::DisabledStateChanged() noexcept
  {
    HTMLFormControlElement::DisabledStateChanged();
  }

  void HTMLSelectElement::WillChangeDisabledState(
    bool newDisabled, List<UniquePtr<css::PseudoClassChangeInvalidation>> &invalidations) noexcept
  {
    // The options and optgroups are actually disabled while the select is, unless they're disabled anyway.
    // https://html.spec.whatwg.org/multipage/semantics-other.html#concept-element-disabled
    for (auto &weakItem : ListItems())
    {
      auto *item = weakItem.get();
      if (!item || !(Is<HTMLOptionElement>(*item) || Is<HTMLOptGroupElement>(*item))
          || item->IsDisabledFormControl())
      {
        continue;
      }
      invalidations.push_back(CreateUnique<css::PseudoClassChangeInvalidation>(
        *item, std::initializer_list<Pair<css::SelectorPseudoClass, bool>> {
                 {css::SelectorPseudoClass::Disabled, newDisabled},
                 {css::SelectorPseudoClass::Enabled, !newDisabled},
               }));
    }
  }

  // https://html.spec.whatwg.org/multipage/rendering.html#the-select-element-2
  void HTMLSelectElement::DidAddUserAgentShadowRoot(web::ShadowRoot &root) noexcept
  {
    auto &document = NodeDocument();

    auto selectButtonSlot = dom::ElementFactory::CreateHTMLElement<HTMLSlotElement>(document, u8"slot");
    _selectButtonSlot = CreateWeakPtr(selectButtonSlot.get());
    auto fallbackButtonText = dom::ElementFactory::CreateHTMLElement<HTMLDivElement>(document, u8"div");
    _selectFallbackButtonText = CreateWeakPtr<web::Element>(fallbackButtonText.get());
    (void)selectButtonSlot->AppendChild(*fallbackButtonText);
    (void)root.AppendChild(*selectButtonSlot);

    auto selectPopover = CreateRef<SelectPopoverElement>(document);
    selectPopover->SetUserAgentPart(css::user_agent_parts::InternalSelectPicker());
    // As an auto popover but without the attribute, whose styles would reach the options of a native select.
    selectPopover->EnsurePopoverData().SetPopoverState(html::PopoverState::Auto);
    _selectPopover = CreateWeakPtr<HTMLElement>(selectPopover.get());
    auto selectPopoverSlot = dom::ElementFactory::CreateHTMLElement<HTMLSlotElement>(document, u8"slot");
    _selectPopoverSlot = CreateWeakPtr(selectPopoverSlot.get());
    (void)selectPopover->AppendChild(*selectPopoverSlot);
    (void)root.AppendChild(*selectPopover);

    auto selectListBoxSlot = dom::ElementFactory::CreateHTMLElement<HTMLSlotElement>(document, u8"slot");
    _selectListBoxSlot = CreateWeakPtr(selectListBoxSlot.get());
    (void)root.AppendChild(*selectListBoxSlot);
  }

#pragma region TypeAheadDataSource

  int32 HTMLSelectElement::LastSelectedListIndex() const noexcept
  {
    auto &items = ListItems();
    for (size_t i = items.size(); i;)
    {
      auto *element = DynamicDowncast<HTMLOptionElement>(items[--i].get());
      if (element && element->Selected())
      {
        return static_cast<int32>(i);
      }
    }
    return -1;
  }

  int32 HTMLSelectElement::IndexOfSelectedOption() const noexcept
  {
    return OptionToListIndex(SelectedIndex());
  }

  int32 HTMLSelectElement::OptionCount() const noexcept
  {
    return static_cast<int32>(ListItems().size());
  }

  DOMString HTMLSelectElement::OptionAtIndex(int32 index) const noexcept
  {
    auto *option = DynamicDowncast<HTMLOptionElement>(ListItems()[static_cast<size_t>(index)].get());
    if (!option || option->IsDisabledFormControl())
    {
      return {};
    }
    return option->TextIndentedToRespectGroupLabel();
  }

#pragma endregion
}
