#pragma once

#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Web/Html/Elements/HTMLElement.hpp"

namespace krys::web::html
{
  enum class AllowStyleInvalidation : bool
  {
    No,
    Yes,
  };
}

namespace krys::web
{
  class HTMLFormElement;
  class HTMLSelectElement;

  /// @see https://html.spec.whatwg.org/multipage/form-elements.html#the-option-element
  class HTMLOptionElement : public HTMLElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(HTMLOptionElement);

  private:
    WeakPtr<HTMLSelectElement> _ownerSelect;
    WeakPtr<HTMLSlotElement> _contentsSlot;
    WeakPtr<Element> _labelElement;
    bool _disabled {false};
    bool _isSelected {false};
    bool _isDefault {false};

    /// @see https://html.spec.whatwg.org/multipage/form-elements.html#concept-option-dirtiness
    bool _dirtiness {false};

  public:
    explicit HTMLOptionElement(Document &document) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/form-elements.html#dom-option
    static ExceptionOr<Ref<HTMLOptionElement>>
      CreateForLegacyFactoryFunction(Document &document, DOMString text, Maybe<DOMString> value,
                                     bool defaultSelected, bool selected) noexcept;

#pragma region HTMLOptionElement - https://html.spec.whatwg.org/multipage/form-elements.html#htmloptionelement

    /// @see https://html.spec.whatwg.org/multipage/form-elements.html#concept-option-disabled
    KRYS_NODISCARD bool IsDisabledFormControl() const noexcept final;

    /// @see https://html.spec.whatwg.org/multipage/form-elements.html#dom-option-disabled
    KRYS_NODISCARD bool Disabled() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/form-elements.html#dom-option-disabled
    void Disabled(bool value) noexcept;

    /// @brief The form owner of the option's select, if it has one.
    /// @see https://html.spec.whatwg.org/multipage/form-elements.html#dom-option-form
    KRYS_NODISCARD HTMLFormElement *Form() const noexcept;

    /// @brief The form owner of the option's select, retargeted against the option.
    /// @see https://html.spec.whatwg.org/multipage/form-elements.html#dom-option-form
    KRYS_NODISCARD RefPtr<Element> FormForBindings() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/form-elements.html#dom-option-label
    KRYS_NODISCARD DOMString Label() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/form-elements.html#dom-option-label
    void Label(DOMString value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/form-elements.html#dom-option-defaultselected
    KRYS_NODISCARD bool DefaultSelected() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/form-elements.html#dom-option-defaultselected
    void DefaultSelected(bool value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/form-elements.html#dom-option-selected
    KRYS_NODISCARD bool Selected(
      html::AllowStyleInvalidation allowStyleInvalidation = html::AllowStyleInvalidation::Yes) const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/form-elements.html#dom-option-selected
    void Selected(bool value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/form-elements.html#dom-option-value
    KRYS_NODISCARD DOMString Value() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/form-elements.html#dom-option-value
    void Value(DOMString value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/form-elements.html#dom-option-text
    KRYS_NODISCARD DOMString Text() const noexcept;

    /// @see https://html.spec.whatwg.org/multipage/form-elements.html#dom-option-text
    void Text(DOMString value) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/form-elements.html#dom-option-index
    KRYS_NODISCARD int32 Index() const noexcept;

#pragma endregion

    /// @brief Whether the option has a `disabled` attribute (an optgroup's can disable it too).
    KRYS_NODISCARD bool OwnElementDisabled() const noexcept
    {
      return _disabled;
    }

    KRYS_NODISCARD bool MatchesDefaultPseudoClass() const noexcept final
    {
      return _isDefault;
    }

    KRYS_NODISCARD bool RendererIsNeeded(const css::ComputedStyle &style) noexcept final;

    void DefaultEventHandler(Event &event) noexcept final;

    /// @brief The select whose list of options this option is in, if any.
    KRYS_NODISCARD HTMLSelectElement *OwnerSelectElement() const noexcept;

    /// @brief The slot of the shadow tree that takes the option's children: none, when a label replaces them.
    /// @see https://html.spec.whatwg.org/multipage/rendering.html#the-select-element-2
    KRYS_NODISCARD HTMLSlotElement *SlotForHostChild() const noexcept;

    /// @brief The label, indented when the option is in an optgroup.
    KRYS_NODISCARD DOMString TextIndentedToRespectGroupLabel() const noexcept;

    /// @brief Sets the option's selectedness, without making it dirty or telling its select.
    void SetSelectedState(bool selected, html::AllowStyleInvalidation allowStyleInvalidation =
                                           html::AllowStyleInvalidation::Yes) noexcept;

    /// @brief The option's selectedness as it is, without the select first updating its list.
    KRYS_NODISCARD bool SelectedWithoutUpdate() const noexcept
    {
      return _isSelected;
    }

    /// @brief Resets the option's dirtiness, as its select's reset algorithm does.
    void ResetDirtiness() noexcept
    {
      _dirtiness = false;
    }

    /// @brief Makes the option dirty, as picking it or setting its select's selected index or value does.
    void MakeDirty() noexcept
    {
      _dirtiness = true;
    }

    bool AccessKeyAction(bool sendMouseEvents) noexcept final;

  protected:
#pragma region Extension Hooks

    void OnInsert() noexcept override;

    void OnPostConnection() noexcept override;

    /// @brief The option's children parsed steps: updates its select's selectedcontent elements, if it's
    /// selected.
    /// @see https://html.spec.whatwg.org/multipage/form-elements.html#the-option-element:html-element-children-parsed-steps
    void FinishParsingChildren() noexcept override;

    void OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept override;

    void OnMove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept override;

    void OnChildrenChanged() noexcept override;

    /// @brief Tells the datalists the option is in that their suggestions may have changed.
    void NotifyAncestorDataLists() noexcept;

    void DidAddUserAgentShadowRoot(web::ShadowRoot &root) noexcept override;

    void OnAttributeChanged(const DOMStringAtom &localName, Maybe<DOMStringView> oldValue,
                            Maybe<DOMStringView> value, const DOMStringAtom &namespaceURI) noexcept override;

#pragma endregion

  private:
    /// @brief Forgets the option's select if it's no longer its nearest ancestor select.
    /// @return The select it forgot, if any.
    RefPtr<HTMLSelectElement> UpdateOwnerSelect() noexcept;

    /// @brief The option's text: its descendant text, skipping scripts and images, as is or with its ASCII
    /// whitespace stripped and collapsed.
    /// @see https://html.spec.whatwg.org/#concept-option-text
    KRYS_NODISCARD DOMString CollectOptionInnerText() const noexcept;

    KRYS_NODISCARD DOMString CollectOptionInnerTextCollapsingWhitespace() const noexcept;

    /// @brief The option's label: its non-empty `label` attribute, or its text.
    /// @see https://html.spec.whatwg.org/multipage/form-elements.html#concept-option-label
    KRYS_NODISCARD DOMString OptionLabel() const noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::HTMLOptionElement)

  KRYS_NODISCARD static bool IsType(const krys::web::Node &target) noexcept
  {
    return target.IsHTMLElement() && Downcast<krys::web::HTMLElement>(target).IsHTMLOptionElement();
  }

  KRYS_NODISCARD static bool IsType(const krys::web::HTMLElement &target) noexcept
  {
    return target.IsHTMLOptionElement();
  }

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
