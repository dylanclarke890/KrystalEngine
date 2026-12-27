#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Web/Accessibility/AXObjectCache.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/Inheritance.hpp"
#include "Krystal.Web/CSS/Resolution/Invalidation/PseudoClassChangeInvalidation.hpp"
#include "Krystal.Web/CSS/Selectors/UserAgentParts.hpp"
#include "Krystal.Web/DOM/Events/EventDispatcher.hpp"
#include "Krystal.Web/DOM/Events/EventNames.hpp"
#include "Krystal.Web/DOM/Events/ScopedEventQueue.hpp"
#include "Krystal.Web/DOM/Internals/IdTargetObserver.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/DOM/Types/LayoutMark.hpp"
#include "Krystal.Web/Editing/BeforeTextInsertedEvent.hpp"
#include "Krystal.Web/Editing/Editor.hpp"
#include "Krystal.Web/HTML/Attributes/ReflectAttribute.hpp"
#include "Krystal.Web/HTML/Elements/HTMLDataListElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFormElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOptionElement.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include "Krystal.Web/HTML/Forms/Autofill.hpp"
#include "Krystal.Web/HTML/Forms/InputTypes/FileInputType.hpp"
#include "Krystal.Web/HTML/Forms/InputTypes/RadioInputType.hpp"
#include "Krystal.Web/HTML/Forms/InputTypes/TextInputType.hpp"
#include "Krystal.Web/HTML/Forms/RadioButtonGroups.hpp"
#include "Krystal.Web/HTML/Forms/ShadowControlParts/TextControlInnerElements.hpp"
#include "Krystal.Web/HTML/Images/HTMLImageLoader.hpp"
#include "Krystal.Web/HTML/Microsyntaxes/Numbers.hpp"
#include "Krystal.Web/HTML/Microsyntaxes/ParserIdioms.hpp"
#include "Krystal.Web/HTML/Window.hpp"
#include "Krystal.Web/Input/PointerEvents/MouseEvent.hpp"
#include "Krystal.Web/Input/UIEvents/KeyboardEvent.hpp"
#include "Krystal.Web/Platform/LocalizedStrings.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web
{
  namespace
  {
    /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#limited-to-only-non-negative-numbers-greater-than-zero
    KRYS_NODISCARD uint32 LimitToOnlyHTMLNonNegativeNumbersGreaterThanZero(Maybe<DOMStringView> value,
                                                                           uint32 defaultValue) noexcept
    {
      if (!value)
      {
        return defaultValue;
      }
      auto result = html::Numbers::ParseNonNegativeInteger(*value);
      if (!result.Success() || result.Value == 0 || result.Value > 2'147'483'647)
      {
        return defaultValue;
      }
      return static_cast<uint32>(result.Value);
    }
  }

  /// @brief Tells its input when the element its `list` attribute names changes, in a task, as the change
  /// may be in the middle of a tree mutation.
  class html::ListAttributeTargetObserver final : private dom::IdTargetObserver
  {
  private:
    WeakPtr<HTMLInputElement> _element;

  public:
    ListAttributeTargetObserver(DOMStringAtom id, HTMLInputElement &element) noexcept
        : IdTargetObserver(element.TreeScope().IdTargetObserverRegistry(), krys::move(id)),
          _element(CreateWeakPtr(&element))
    {
    }

  private:
    void IdTargetChanged(web::Element &) noexcept override
    {
      auto *element = _element.get();
      if (!element)
      {
        return;
      }
      html::EventLoop::Current().QueueTask(html::TaskSource::DOMManipulation, element->NodeDocument(),
                                           [weakElement = _element]
                                           {
                                             if (RefPtr<HTMLInputElement> element =
                                                   ShareRefPtr(weakElement.get()))
                                             {
                                               element->DataListMayHaveChanged();
                                             }
                                           });
    }
  };

  HTMLInputElement::HTMLInputElement(Document &document) noexcept
      : HTMLTextFormControlElement(document, html::HTMLElementInterface::Input),
        _inputType(CreateRef<html::TextInputType>(*this))
  {
    // Activation follows the type: see UpdateEventTargetFlags().
    _eventTargetFlags.Add(dom::EventTargetFlag::HasLegacyPreActivationBehavior);
    _eventTargetFlags.Add(dom::EventTargetFlag::HasLegacyCanceledActivationBehavior);
  }

  HTMLInputElement::~HTMLInputElement() noexcept
  {
    // The input type must not keep a pointer to this element once it's gone.
    _inputType->DetachFromElement();
  }

#pragma region HTMLInputElement

  DOMString HTMLInputElement::Accept() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"accept").value_or(u8"");
  }

  void HTMLInputElement::Accept(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"accept", krys::move(value));
  }

  bool HTMLInputElement::Alpha() const noexcept
  {
    return html::Reflect<bool>(*this, u8"alpha");
  }

  void HTMLInputElement::Alpha(bool value) noexcept
  {
    html::Reflect<bool>(*this, u8"alpha", krys::move(value));
  }

  DOMString HTMLInputElement::Alt() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"alt").value_or(u8"");
  }

  void HTMLInputElement::Alt(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"alt", krys::move(value));
  }

  // https://html.spec.whatwg.org/multipage/form-control-infrastructure.html#dom-fe-autocomplete
  DOMString HTMLInputElement::Autocomplete() const noexcept
  {
    // Return the element's IDL-exposed autofill value.
    return html::AutofillData::Create(*this).IDLExposedValue;
  }

  void HTMLInputElement::Autocomplete(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"autocomplete", krys::move(value));
  }

  bool HTMLInputElement::DefaultChecked() const noexcept
  {
    return html::Reflect<bool>(*this, u8"checked");
  }

  void HTMLInputElement::DefaultChecked(bool value) noexcept
  {
    html::Reflect<bool>(*this, u8"checked", krys::move(value));
  }

  void HTMLInputElement::SetChecked(bool isChecked, html::WasSetByJavaScript wasCheckedByJavaScript) noexcept
  {
    _dirtyCheckednessFlag = true;
    if (Checked() == isChecked)
    {
      return;
    }

    _inputType->WillUpdateCheckedness(isChecked, wasCheckedByJavaScript);

    css::PseudoClassChangeInvalidation checkedInvalidation(*this, css::SelectorPseudoClass::Checked,
                                                           isChecked);

    _isChecked = isChecked;

    if (auto *buttons = RadioButtonGroups())
    {
      buttons->UpdateCheckedState(*this);
    }
    if (auto *renderer = Renderer();
        renderer && css::computed::IsNativeAppearance(renderer->Style().UsedAppearance()))
    {
      ReportLayoutChange(dom::LayoutMark::NeedsRepaint);
    }
    UpdateValidity();
    // (The render tree doesn't say, as there's no renderer for checkboxes.)
    if (auto *cache = NodeDocument().ExistingAXObjectCache(); cache && Renderer())
    {
      cache->CheckedStateChanged(*this);
    }
  }

  DOMString HTMLInputElement::ColourSpace() const noexcept
  {
    auto value = GetAttribute(u8"colorspace");
    if (value && text::IsASCIICaselessEqual(DOMStringView(*value), u8"display-p3"))
    {
      return u8"display-p3";
    }
    return u8"limited-srgb";
  }

  void HTMLInputElement::ColourSpace(DOMString value) noexcept
  {
    (void)SetAttribute(u8"colorspace", krys::move(value));
  }

  DOMString HTMLInputElement::DirName() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"dirname").value_or(u8"");
  }

  void HTMLInputElement::DirName(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"dirname", krys::move(value));
  }

  bool HTMLInputElement::Disabled() const noexcept
  {
    return html::Reflect<bool>(*this, u8"disabled");
  }

  void HTMLInputElement::Disabled(bool value) noexcept
  {
    html::Reflect<bool>(*this, u8"disabled", krys::move(value));
  }

  FileList *HTMLInputElement::Files() const noexcept
  {
    if (_inputType->IsFileUpload())
    {
      return &static_cast<html::FileInputType &>(*_inputType).Files();
    }
    return nullptr;
  }

  void HTMLInputElement::SetFiles(RefPtr<FileList> files,
                                  html::WasSetByJavaScript wasSetByJavaScript) noexcept
  {
    if (_inputType->IsFileUpload())
    {
      static_cast<html::FileInputType &>(*_inputType).SetFiles(krys::move(files), wasSetByJavaScript);
    }
  }

  USVString HTMLInputElement::FormAction() const noexcept
  {
    // https://html.spec.whatwg.org/multipage/form-control-infrastructure.html#dom-fs-formaction
    // Let attributeValue be the result of running get an attribute value given this and formaction. If
    // attributeValue is null or the empty string, return this's node document's URL, serialized.
    auto attributeValue = GetAttribute(u8"formaction");
    if (!attributeValue || attributeValue->empty())
    {
      return USVString(NodeDocument().GetUrl().String());
    }
    // Let urlString be the result of encoding-parsing-and-serializing a URL given attributeValue, relative to
    // this's node document. If urlString is not failure, return urlString.
    if (auto url = NodeDocument().CompleteUrl(*attributeValue); url.IsValid())
    {
      return USVString(url.String());
    }
    // Return attributeValue, converted to a scalar value string.
    return USVString(krys::move(*attributeValue));
  }

  void HTMLInputElement::FormAction(USVString value) noexcept
  {
    return html::ReflectSetter<USVString>(*this, u8"formaction", krys::move(value));
  }

  DOMString HTMLInputElement::FormEnctype() const noexcept
  {
    return html::ReflectEnumerated<"formenctype">(*this);
  }

  void HTMLInputElement::FormEnctype(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"formenctype", krys::move(value));
  }

  DOMString HTMLInputElement::FormMethod() const noexcept
  {
    return html::ReflectEnumerated<"formmethod">(*this);
  }

  void HTMLInputElement::FormMethod(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"formmethod", krys::move(value));
  }

  void HTMLInputElement::FormNoValidate(bool value) noexcept
  {
    html::Reflect<bool>(*this, u8"formnovalidate", krys::move(value));
  }

  DOMString HTMLInputElement::FormTarget() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"formtarget").value_or(u8"");
  }

  void HTMLInputElement::FormTarget(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"formtarget", krys::move(value));
  }

  uint32 HTMLInputElement::Height() const noexcept
  {
    return _inputType->Height();
  }

  void HTMLInputElement::Height(uint32 value) noexcept
  {
    html::Reflect<uint32>(*this, u8"height", krys::move(value));
  }

  void HTMLInputElement::SetIndeterminate(bool newValue) noexcept
  {
    if (Indeterminate() == newValue)
    {
      return;
    }

    css::PseudoClassChangeInvalidation indeterminateInvalidation(
      *this, css::SelectorPseudoClass::Indeterminate, newValue);
    _isIndeterminate = newValue;

    if (auto *renderer = Renderer();
        renderer && css::computed::IsNativeAppearance(renderer->Style().UsedAppearance()))
    {
      ReportLayoutChange(dom::LayoutMark::NeedsRepaint);
    }
    if (auto *cache = NodeDocument().ExistingAXObjectCache())
    {
      cache->ValueChanged(*this);
    }
  }

  RefPtr<HTMLDataListElement> HTMLInputElement::List() const noexcept
  {
    if (!_hasNonEmptyList || !_inputType->ShouldRespectListAttribute())
    {
      return nullptr;
    }
    // The suggestions source element is the input element's resolved list target element, if that is a
    // datalist element.
    return DynamicDowncast<HTMLDataListElement>(ResolvedElementForAttribute(u8"list"));
  }

  RefPtr<web::Element> HTMLInputElement::ListForBindings() const noexcept
  {
    // The getter steps are to return the result of retargeting this's suggestions source element against
    // this, if there is one; otherwise null.
    auto list = List();
    return RetargetForBindings(list.get());
  }

  DOMString HTMLInputElement::Max() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"max").value_or(u8"");
  }

  void HTMLInputElement::Max(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"max", krys::move(value));
  }

  void HTMLInputElement::MaxLength(int32 value) noexcept
  {
    html::Reflect<int32>(*this, u8"maxlength", krys::move(value));
  }

  DOMString HTMLInputElement::Min() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"min").value_or(u8"");
  }

  void HTMLInputElement::Min(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"min", krys::move(value));
  }

  void HTMLInputElement::MinLength(int32 value) noexcept
  {
    html::Reflect<int32>(*this, u8"minlength", krys::move(value));
  }

  bool HTMLInputElement::Multiple() const noexcept
  {
    return HasAttribute(u8"multiple");
  }

  void HTMLInputElement::Multiple(bool value) noexcept
  {
    html::Reflect<bool>(*this, u8"multiple", krys::move(value));
  }

  DOMString HTMLInputElement::Name() const noexcept
  {
    return _name;
  }

  void HTMLInputElement::Name(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"name", krys::move(value));
  }

  DOMString HTMLInputElement::Pattern() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"pattern").value_or(u8"");
  }

  void HTMLInputElement::Pattern(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"pattern", krys::move(value));
  }

  DOMString HTMLInputElement::Placeholder() const noexcept
  {
    // The line breaks are removed from the attribute's value.
    auto attributeValue = GetAttribute(u8"placeholder").value_or(DOMString());
    if (std::ranges::none_of(attributeValue, html::IsHTMLLineBreak)) KRYS_LIKELY
    {
      return attributeValue;
    }

    std::erase_if(attributeValue, html::IsHTMLLineBreak);
    return attributeValue;
  }

  void HTMLInputElement::Placeholder(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"placeholder", krys::move(value));
  }

  bool HTMLInputElement::ReadOnly() const noexcept
  {
    return html::Reflect<bool>(*this, u8"readonly");
  }

  void HTMLInputElement::ReadOnly(bool value) noexcept
  {
    html::Reflect<bool>(*this, u8"readonly", krys::move(value));
  }

  bool HTMLInputElement::Required() const noexcept
  {
    return html::Reflect<bool>(*this, u8"required");
  }

  void HTMLInputElement::Required(bool value) noexcept
  {
    html::Reflect<bool>(*this, u8"required", krys::move(value));
  }

  uint32 HTMLInputElement::Size() const noexcept
  {
    return _size;
  }

  ExceptionOr<void> HTMLInputElement::Size(uint32 value) noexcept
  {
    if (!value)
    {
      return Exception {ExceptionCode::IndexSizeError};
    }
    auto limitedSize = value > 2'147'483'647 ? static_cast<uint32>(DefaultSize) : value;
    auto string = std::to_string(limitedSize);
    (void)SetAttribute(u8"size", DOMString(reinterpret_cast<const char8 *>(string.data()), string.size()));
    return {};
  }

  USVString HTMLInputElement::Src() const noexcept
  {
    return html::ReflectUrl<USVString>(*this, u8"src");
  }

  void HTMLInputElement::Src(USVString value) noexcept
  {
    return html::ReflectUrl<USVString>(*this, u8"src", krys::move(value));
  }

  DOMString HTMLInputElement::Step() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"step").value_or(u8"");
  }

  void HTMLInputElement::Step(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"step", krys::move(value));
  }

  void HTMLInputElement::Type(DOMString value) noexcept
  {
    (void)SetAttribute(u8"type", krys::move(value));
  }

  DOMString HTMLInputElement::DefaultValue() const noexcept
  {
    return GetAttribute(u8"value").value_or(DOMString());
  }

  void HTMLInputElement::DefaultValue(DOMString value) noexcept
  {
    (void)SetAttribute(u8"value", krys::move(value));
  }

  Maybe<DOMString> HTMLInputElement::ValueOrNull() const noexcept
  {
    if (_inputType->IsFileUpload())
    {
      return static_cast<const html::FileInputType &>(*_inputType).FirstElementPathForInputValue();
    }

    if (_valueIfDirty)
    {
      return _valueIfDirty;
    }

    if (auto valueString = GetAttribute(u8"value"))
    {
      if (auto sanitizedValue = SanitizeValue(DOMStringView(*valueString)))
      {
        return sanitizedValue;
      }
    }

    return _inputType->FallbackValue();
  }

  DOMString HTMLInputElement::Value() const noexcept
  {
    return ValueOrNull().value_or(DOMString());
  }

  ExceptionOr<void> HTMLInputElement::SetValue(DOMStringView value,
                                               html::TextFieldEventBehavior eventBehavior,
                                               html::TextControlSetValueSelection selection) noexcept
  {
    if (IsFileUpload() && !value.empty())
    {
      return Exception {ExceptionCode::InvalidStateError};
    }

    Ref<HTMLInputElement> protectedThis = ShareRef(*this);
    auto sanitizedValue = SanitizeValue(value).value_or(DOMString());
    bool valueChanged = sanitizedValue != Value();

    SetLastChangeWasNotUserEdit();
    SetFormControlValueMatchesRenderer(false);
    _inputType->SetValue(sanitizedValue, valueChanged, eventBehavior, selection);
    if (SelfOrPrecedingNodesAffectDirAuto())
    {
      UpdateEffectiveTextDirection();
    }

    if (valueChanged && eventBehavior == html::TextFieldEventBehavior::DispatchNoEvent)
    {
      SetTextAsOfLastFormControlChangeEvent(sanitizedValue);
    }

    return {};
  }

  double HTMLInputElement::ValueAsDate() const noexcept
  {
    return _inputType->ValueAsDate();
  }

  ExceptionOr<void> HTMLInputElement::SetValueAsDate(double value) noexcept
  {
    return _inputType->SetValueAsDate(value);
  }

  double HTMLInputElement::ValueAsNumber() const noexcept
  {
    return _inputType->ValueAsDouble();
  }

  ExceptionOr<void> HTMLInputElement::SetValueAsNumber(double newValue,
                                                       html::TextFieldEventBehavior eventBehavior) noexcept
  {
    if (!std::isfinite(newValue))
    {
      return Exception {ExceptionCode::NotSupportedError};
    }
    return _inputType->SetValueAsDouble(newValue, eventBehavior);
  }

  uint32 HTMLInputElement::Width() const noexcept
  {
    return _inputType->Width();
  }

  void HTMLInputElement::Width(uint32 value) noexcept
  {
    html::Reflect<uint32>(*this, u8"width", krys::move(value));
  }

  ExceptionOr<void> HTMLInputElement::StepUp(int n) noexcept
  {
    return _inputType->StepUp(n);
  }

  ExceptionOr<void> HTMLInputElement::StepDown(int n) noexcept
  {
    return _inputType->StepUp(-n);
  }

  DOMString HTMLInputElement::ValidationMessage() const noexcept
  {
    if (!WillValidate())
    {
      return {};
    }

    if (CustomError())
    {
      return CustomValidationMessage();
    }

    return _inputType->ValidationMessage();
  }

  Maybe<uint32> HTMLInputElement::SelectionStartForBindings() const noexcept
  {
    if (!CanHaveSelection() || !_inputType->SupportsSelectionAPI())
    {
      return null;
    }

    return SelectionStart();
  }

  ExceptionOr<void> HTMLInputElement::SetSelectionStartForBindings(Maybe<uint32> start) noexcept
  {
    if (!CanHaveSelection() || !_inputType->SupportsSelectionAPI())
    {
      return Exception {ExceptionCode::InvalidStateError};
    }

    SetSelectionStart(start.value_or(0));
    return {};
  }

  Maybe<uint32> HTMLInputElement::SelectionEndForBindings() const noexcept
  {
    if (!CanHaveSelection() || !_inputType->SupportsSelectionAPI())
    {
      return null;
    }

    return SelectionEnd();
  }

  ExceptionOr<void> HTMLInputElement::SetSelectionEndForBindings(Maybe<uint32> end) noexcept
  {
    if (!CanHaveSelection() || !_inputType->SupportsSelectionAPI())
    {
      return Exception {ExceptionCode::InvalidStateError};
    }

    SetSelectionEnd(end.value_or(0));
    return {};
  }

  Maybe<DOMString> HTMLInputElement::SelectionDirectionForBindings() const noexcept
  {
    if (!CanHaveSelection() || !_inputType->SupportsSelectionAPI())
    {
      return null;
    }

    return DOMString(SelectionDirection());
  }

  ExceptionOr<void> HTMLInputElement::SetSelectionDirectionForBindings(DOMStringView direction) noexcept
  {
    if (!CanHaveSelection() || !_inputType->SupportsSelectionAPI())
    {
      return Exception {ExceptionCode::InvalidStateError};
    }

    SetSelectionDirection(direction);
    return {};
  }

  ExceptionOr<void> HTMLInputElement::SetRangeText(DOMStringView replacement, uint32 start, uint32 end,
                                                   DOMStringView selectionMode) noexcept
  {
    if (!_inputType->SupportsSelectionAPI())
    {
      return Exception {ExceptionCode::InvalidStateError};
    }

    return HTMLTextFormControlElement::SetRangeText(replacement, start, end, selectionMode);
  }

  ExceptionOr<void> HTMLInputElement::SetSelectionRangeForBindings(uint32 start, uint32 end,
                                                                   DOMStringView direction) noexcept
  {
    if (!CanHaveSelection() || !_inputType->SupportsSelectionAPI())
    {
      return Exception {ExceptionCode::InvalidStateError};
    }

    SetSelectionRange(start, end, direction, html::ForBindings::Yes);
    return {};
  }

  ExceptionOr<void> HTMLInputElement::ShowPicker() noexcept
  {
    if (!NodeDocument().Frame())
    {
      return {};
    }

    if (!IsMutable())
    {
      return Exception(ExceptionCode::InvalidStateError,
                       u8"Input showPicker() cannot be used on immutable controls.");
    }

    auto *window = NodeDocument().Window();
    if (!window || !window->ConsumeTransientActivation())
    {
      return Exception(ExceptionCode::NotAllowedError, u8"Input showPicker() requires a user gesture.");
    }

    _inputType->ShowPicker();
    return {};
  }

#pragma endregion

#pragma region HTMLInputElement (Obsolete methods)

  DOMString HTMLInputElement::Align() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"align").value_or(u8"");
  }

  void HTMLInputElement::Align(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"align", krys::move(value));
  }

  DOMString HTMLInputElement::UseMap() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"usemap").value_or(u8"");
  }

  void HTMLInputElement::UseMap(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"usemap", krys::move(value));
  }

#pragma endregion

  bool HTMLInputElement::CanStartSelection() const noexcept
  {
    if (!IsTextField())
    {
      return false;
    }
    return HTMLTextFormControlElement::CanStartSelection();
  }

  bool HTMLInputElement::ReceiveDroppedFiles(const DragData &dragData) noexcept
  {
    return _inputType->ReceiveDroppedFiles(dragData);
  }

  void HTMLInputElement::SetCanReceiveDroppedFiles(bool canReceiveDroppedFiles) noexcept
  {
    if (_canReceiveDroppedFiles == canReceiveDroppedFiles)
    {
      return;
    }
    _canReceiveDroppedFiles = canReceiveDroppedFiles;
    if (auto *renderer = Renderer())
    {
      MarkForLayout(dom::LayoutMark::NeedsRepaint);
      renderer->UpdateFromElement();
    }
  }

  DOMString HTMLInputElement::DisplayString() const noexcept
  {
    return _inputType->DisplayString();
  }

  void HTMLInputElement::DataListMayHaveChanged() noexcept
  {
    Ref<html::InputType> protectedInputType = ShareRef(*_inputType);
    protectedInputType->DataListMayHaveChanged();
  }

  Maybe<double> HTMLInputElement::ListOptionValueAsDouble(const HTMLOptionElement &option) const noexcept
  {
    auto value = option.Value();
    if (!IsValidValue(value))
    {
      return {};
    }
    return html::ParseToDoubleForNumberType(SanitizeValue(DOMStringView(value)).value_or(DOMString()));
  }

  Maybe<Decimal> HTMLInputElement::FindClosestTickMarkValue(const Decimal &value) noexcept
  {
    return _inputType->FindClosestTickMarkValue(value);
  }

  bool HTMLInputElement::IsReplaced(const css::ComputedStyle *) const noexcept
  {
    return _inputType && _inputType->IsImageButton();
  }

  void HTMLInputElement::SetValueForUser(DOMStringView value) noexcept
  {
    (void)SetValue(value, html::TextFieldEventBehavior::DispatchInputAndChangeEvent);
  }

  bool HTMLInputElement::IsPresentingAttachedView() const noexcept
  {
    return _inputType->IsPresentingAttachedView();
  }

  bool HTMLInputElement::HasBadInput() const noexcept
  {
    return _inputType->HasBadInput();
  }

  bool HTMLInputElement::PatternMismatch() const noexcept
  {
    return _inputType->PatternMismatch(Value());
  }

  bool HTMLInputElement::RangeUnderflow() const noexcept
  {
    return _inputType->RangeUnderflow(Value());
  }

  bool HTMLInputElement::RangeOverflow() const noexcept
  {
    return _inputType->RangeOverflow(Value());
  }

  bool HTMLInputElement::StepMismatch() const noexcept
  {
    return _inputType->StepMismatch(Value());
  }

  bool HTMLInputElement::TooShort() const noexcept
  {
    return TooShort(Value(), CheckDirtyFlag);
  }

  bool HTMLInputElement::TooLong() const noexcept
  {
    return TooLong(Value(), CheckDirtyFlag);
  }

  bool HTMLInputElement::TypeMismatch() const noexcept
  {
    return _inputType->TypeMismatch();
  }

  bool HTMLInputElement::ValueMissing() const noexcept
  {
    return _inputType->ValueMissing(Value());
  }

  bool HTMLInputElement::ComputeValidity() const noexcept
  {
    auto value = Value();
    bool someError = _inputType->IsInvalid(value) || TooShort(value, CheckDirtyFlag)
                     || TooLong(value, CheckDirtyFlag) || CustomError();
    return !someError;
  }

  double HTMLInputElement::Minimum() const noexcept
  {
    return _inputType->Minimum();
  }

  double HTMLInputElement::Maximum() const noexcept
  {
    return _inputType->Maximum();
  }

  bool HTMLInputElement::GetAllowedValueStep(Decimal *step) const noexcept
  {
    return _inputType->GetAllowedValueStep(step);
  }

  html::StepRange HTMLInputElement::CreateStepRange(html::AnyStepHandling anyStepHandling) const noexcept
  {
    return _inputType->CreateStepRange(anyStepHandling);
  }

  void HTMLInputElement::InvalidateStyleOnFocusChangeIfNeeded() noexcept
  {
    if (!IsTextField())
    {
      return;
    }
    // An ellipsis shows only while the field isn't focused, so its subtree restyles.
    if (auto *style = ExistingComputedStyle();
        style && style->TextOverflow() == css::computed::TextOverflow::Ellipsis)
    {
      InvalidateStyleForSubtreeInternal();
    }
  }

  bool HTMLInputElement::AccessKeyAction(bool sendMouseEvents) noexcept
  {
    if (IsInputTypeHidden())
    {
      return false;
    }
    if (IsDateField() || IsDateTimeLocalField() || IsMonthField() || IsTimeField() || IsWeekField())
    {
      // NOLINTNEXTLINE(bugprone-parent-virtual-call): focus only, without HTMLElement's simulated click.
      return web::Element::AccessKeyAction(sendMouseEvents);
    }
    return HTMLTextFormControlElement::AccessKeyAction(sendMouseEvents);
  }

  bool HTMLInputElement::IsSteppable() const noexcept
  {
    return _inputType->IsSteppable();
  }

  bool HTMLInputElement::IsTextButton() const noexcept
  {
    return _inputType->IsTextButton();
  }

  bool HTMLInputElement::IsRadioButton() const noexcept
  {
    return _inputType->IsRadioButton();
  }

  bool HTMLInputElement::IsTextField() const noexcept
  {
    return _inputType->IsTextField();
  }

  bool HTMLInputElement::ShouldUseInputMethod() noexcept
  {
    return _inputType->ShouldUseInputMethod();
  }

  bool HTMLInputElement::DirAutoUsesValue() const noexcept
  {
    return _inputType->DirAutoUsesValue();
  }

  bool HTMLInputElement::IsSearchField() const noexcept
  {
    return _inputType->IsSearchField();
  }

  bool HTMLInputElement::IsInputTypeHidden() const noexcept
  {
    return _inputType->IsHiddenType();
  }

  bool HTMLInputElement::IsPasswordField() const noexcept
  {
    return _inputType->IsPasswordField();
  }

  bool HTMLInputElement::IsCheckbox() const noexcept
  {
    return _inputType->IsCheckbox();
  }

  bool HTMLInputElement::IsRangeControl() const noexcept
  {
    return _inputType->IsRangeControl();
  }

  bool HTMLInputElement::IsColorControl() const noexcept
  {
    return _inputType->IsColorControl();
  }

  bool HTMLInputElement::IsTextType() const noexcept
  {
    return _inputType->IsTextType();
  }

  bool HTMLInputElement::IsEmailField() const noexcept
  {
    return _inputType->IsEmailField();
  }

  bool HTMLInputElement::IsFileUpload() const noexcept
  {
    return _inputType->IsFileUpload();
  }

  bool HTMLInputElement::IsImageButton() const noexcept
  {
    return _inputType->IsImageButton();
  }

  html::HTMLImageLoader &HTMLInputElement::EnsureImageLoader() noexcept
  {
    if (!_imageLoader)
    {
      _imageLoader = CreateUnique<html::HTMLImageLoader>(*this);
    }
    return *_imageLoader;
  }

  DOMString HTMLInputElement::AltText() const noexcept
  {
    for (auto name : {u8"alt", u8"title", u8"value"})
    {
      if (auto text = GetAttribute(name))
      {
        return krys::move(*text);
      }
    }
    return SubmitButtonDefaultLabel();
  }

  bool HTMLInputElement::IsNumberField() const noexcept
  {
    return _inputType->IsNumberField();
  }

  bool HTMLInputElement::IsSubmitButton() const noexcept
  {
    return _inputType->IsSubmitButton();
  }

  bool HTMLInputElement::IsTelephoneField() const noexcept
  {
    return _inputType->IsTelephoneField();
  }

  bool HTMLInputElement::IsUrlField() const noexcept
  {
    return _inputType->IsUrlField();
  }

  bool HTMLInputElement::IsDateField() const noexcept
  {
    return _inputType->IsDateField();
  }

  bool HTMLInputElement::IsDateTimeLocalField() const noexcept
  {
    return _inputType->IsDateTimeLocalField();
  }

  bool HTMLInputElement::IsMonthField() const noexcept
  {
    return _inputType->IsMonthField();
  }

  bool HTMLInputElement::IsTimeField() const noexcept
  {
    return _inputType->IsTimeField();
  }

  bool HTMLInputElement::IsWeekField() const noexcept
  {
    return _inputType->IsWeekField();
  }

  DateComponentsType HTMLInputElement::DateType() const noexcept
  {
    return _inputType->DateType();
  }

  bool HTMLInputElement::MatchesCheckedPseudoClass() const noexcept
  {
    return Checked() && _inputType->IsCheckable();
  }

  bool HTMLInputElement::MatchesIndeterminatePseudoClass() const noexcept
  {
    return _inputType->MatchesIndeterminatePseudoClass();
  }

  void HTMLInputElement::SetDefaultCheckedState(bool isDefaultChecked) noexcept
  {
    if (_isDefaultChecked == isDefaultChecked)
    {
      return;
    }

    Maybe<css::PseudoClassChangeInvalidation> defaultInvalidation;
    if (_inputType->IsCheckable())
    {
      defaultInvalidation.emplace(*this, css::SelectorPseudoClass::Default, isDefaultChecked);
    }
    _isDefaultChecked = isDefaultChecked;
  }

  bool HTMLInputElement::TooShort(DOMStringView value, NeedsToCheckDirtyFlag check) const noexcept
  {
    if (!SupportsMinLength())
    {
      return false;
    }

    int32 min = MinLength();
    if (min <= 0)
    {
      return false;
    }

    if (check == CheckDirtyFlag)
    {
      // Return false for the default value or a value set by a script even if it is shorter than minLength.
      if (!HasDirtyValue() || !_wasModifiedByUser)
      {
        return false;
      }
    }

    // An empty value is never too short.
    if (value.empty())
    {
      return false;
    }

    return LengthForAPIValue(value) < static_cast<size_t>(min);
  }

  bool HTMLInputElement::TooLong(DOMStringView value, NeedsToCheckDirtyFlag check) const noexcept
  {
    if (!SupportsMaxLength())
    {
      return false;
    }
    uint32 max = EffectiveMaxLength();
    if (check == CheckDirtyFlag)
    {
      // Return false for the default value or a value set by a script even if it is longer than maxLength.
      if (!HasDirtyValue() || !_wasModifiedByUser)
      {
        return false;
      }
    }
    return LengthForAPIValue(value) > max;
  }

  bool HTMLInputElement::IsValidValue(DOMStringView value) const noexcept
  {
    if (!_inputType->IsValidValue(value))
    {
      return false;
    }

    return !TooShort(value, IgnoreDirtyFlag) && !TooLong(value, IgnoreDirtyFlag);
  }

  Maybe<DOMString> HTMLInputElement::SanitizeValue(Maybe<DOMStringView> value) const noexcept
  {
    if (!value)
    {
      return std::nullopt;
    }
    return _inputType->SanitizeValue(*value);
  }

  DOMString HTMLInputElement::VisibleValue() const noexcept
  {
    return _inputType->VisibleValue();
  }

  DOMString HTMLInputElement::ValueWithDefault() const noexcept
  {
    if (auto value = ValueOrNull())
    {
      return *value;
    }

    return _inputType->DefaultValue().value_or(DOMString());
  }

  bool HTMLInputElement::IsActivatedSubmit() const noexcept
  {
    return _isActivatedSubmit;
  }

  void HTMLInputElement::SetActivatedSubmit(bool flag) noexcept
  {
    _isActivatedSubmit = flag;
  }

  uint32 HTMLInputElement::EffectiveMaxLength() const noexcept
  {
    // The number -1 represents no maximum at all; conveniently it becomes a super-large value when converted
    // to unsigned.
    return std::min<uint32>(static_cast<uint32>(MaxLength()), MaxEffectiveLength);
  }

  krys::List<Ref<HTMLInputElement>> HTMLInputElement::RadioButtonGroup() const noexcept
  {
    if (auto *buttons = RadioButtonGroups())
    {
      return buttons->GroupMembers(*this);
    }
    return {};
  }

  RefPtr<HTMLInputElement> HTMLInputElement::CheckedRadioButtonForGroup() const noexcept
  {
    krys_debug_assert(IsRadioButton());

    if (Checked())
    {
      return ShareRefPtr(const_cast<HTMLInputElement *>(this));
    }

    auto name = Name();
    if (auto *buttons = RadioButtonGroups())
    {
      return buttons->CheckedButtonForGroup(name);
    }

    if (name.empty())
    {
      return nullptr;
    }

    krys_debug_assert(!IsConnected());
    krys_debug_assert(!Form());

    // A button outside any group set (a detached one) searches its tree.
    RefPtr<HTMLInputElement> checkedRadio;
    auto &root = dom::TreeQueries::Root(const_cast<HTMLInputElement &>(*this));
    html::RadioInputType::ForEachButtonInDetachedGroup(Downcast<ContainerNode>(root), name,
                                                       [&](HTMLInputElement &input)
                                                       {
                                                         if (input.Checked())
                                                         {
                                                           checkedRadio = ShareRefPtr(&input);
                                                           return false;
                                                         }
                                                         return true;
                                                       });
    return checkedRadio;
  }

  html::RadioButtonGroups *HTMLInputElement::RadioButtonGroups() const noexcept
  {
    if (!IsRadioButton())
    {
      return nullptr;
    }
    if (auto *formElement = Form())
    {
      return &formElement->RadioButtonGroups();
    }
    if (IsConnected() || IsInShadowTree())
    {
      return &TreeScope().RadioButtonGroups();
    }
    return nullptr;
  }

  void HTMLInputElement::SetValueInternal(DOMStringView sanitizedValue,
                                          html::TextFieldEventBehavior eventBehavior) noexcept
  {
    _valueIfDirty = DOMString(sanitizedValue);
    _wasModifiedByUser = eventBehavior != html::TextFieldEventBehavior::DispatchNoEvent;
    UpdateValidity();
  }

  void HTMLInputElement::SetValueFromRenderer(DOMStringView value) noexcept
  {
    krys_debug_assert(!IsFileUpload());

    // A lone line break is the inner text's placeholder for an empty value.
    _valueIfDirty = value == u8"\n" ? DOMString {} : DOMString(value);

    SetFormControlValueMatchesRenderer(true);
    _wasModifiedByUser = true;

    // A text field's input event comes from editing; other controls fire it here.
    if (!IsTextField())
    {
      dom::ScopedEventQueue::DispatchOrQueue(Event::Create(event_names::Input, true, false, true),
                                             ShareRef(*this));
    }

    UpdateValidity();
  }

  void HTMLInputElement::SetDefaultSelectionAfterFocus(html::SelectionRestorationMode restorationMode,
                                                       SelectionRevealMode revealMode) noexcept
  {
    krys_debug_assert(IsTextField());
    uint32 start = 0;
    auto direction = html::TextFieldSelectionDirection::SelectionHasNoDirection;
    if (NodeDocument().Frame()
        && NodeDocument().GetEditor().Behavior().ShouldMoveSelectionToEndWhenFocusingTextInput())
    {
      start = std::numeric_limits<uint32>::max();
      direction = html::TextFieldSelectionDirection::SelectionHasForwardDirection;
    }
    uint32 end = restorationMode == html::SelectionRestorationMode::SelectAll
                   ? std::numeric_limits<uint32>::max()
                   : start;
    SetSelectionRange(start, end, direction, revealMode);
  }

  void HTMLInputElement::EndEditing() noexcept
  {
    if (!IsTextField())
    {
      return;
    }

    if (NodeDocument().Frame())
    {
      NodeDocument().GetEditor().TextFieldDidEndEditing(*this);
    }
  }

  void HTMLInputElement::UpdateUserAgentShadowTree() noexcept
  {
    krys_debug_assert(_hasPendingUserAgentShadowTreeUpdate);
    NodeDocument().RemoveElementWithPendingUserAgentShadowTreeUpdate(*this);
    _hasPendingUserAgentShadowTreeUpdate = false;
    _inputType->CreateShadowSubtreeIfNeeded();
  }

  HTMLElement *HTMLInputElement::ContainerElement() const noexcept
  {
    return _inputType->ContainerElement();
  }

  HTMLElement *HTMLInputElement::InnerBlockElement() const noexcept
  {
    return _inputType->InnerBlockElement();
  }

  HTMLElement *HTMLInputElement::InnerSpinButtonElement() const noexcept
  {
    return _inputType->InnerSpinButtonElement();
  }

  HTMLElement *HTMLInputElement::DataListButtonElement() const noexcept
  {
    return _inputType->DataListButtonElement();
  }

  HTMLElement *HTMLInputElement::SliderThumbElement() const noexcept
  {
    return _inputType->SliderThumbElement();
  }

  HTMLElement *HTMLInputElement::SliderTrackElement() const noexcept
  {
    return _inputType->SliderTrackElement();
  }

  HTMLElement *HTMLInputElement::ResultsButtonElement() const noexcept
  {
    return _inputType->ResultsButtonElement();
  }

  HTMLElement *HTMLInputElement::CancelButtonElement() const noexcept
  {
    return _inputType->CancelButtonElement();
  }

  HTMLElement *HTMLInputElement::PlaceholderElement() const noexcept
  {
    return _inputType->PlaceholderElement();
  }

  RefPtr<html::TextControlInnerTextElement> HTMLInputElement::InnerTextElement() const noexcept
  {
    return _inputType->InnerTextElement();
  }

  RefPtr<html::TextControlInnerTextElement>
    HTMLInputElement::InnerTextElementCreatingShadowSubtreeIfNeeded() noexcept
  {
    return _inputType->InnerTextElementCreatingShadowSubtreeIfNeeded();
  }

  css::ComputedStyle HTMLInputElement::CreateInnerTextStyle(const css::ComputedStyle &style) noexcept
  {
    auto textBlockStyle = css::ComputedStyle::Create();
    css::Inheritance::Inherit(textBlockStyle, style);
    AdjustInnerTextStyle(style, textBlockStyle);

    textBlockStyle.SetWhiteSpaceCollapse(css::computed::WhiteSpaceCollapse::Preserve);
    textBlockStyle.SetTextWrapMode(css::computed::TextWrapMode::NoWrap);
    textBlockStyle.SetOverflowWrap(css::computed::OverflowWrap::Normal);
    textBlockStyle.SetOverflowX(css::computed::Overflow::Hidden);
    textBlockStyle.SetOverflowY(css::computed::Overflow::Hidden);
    textBlockStyle.SetTextOverflow(ShouldTruncateText(style) ? css::computed::TextOverflow::Ellipsis
                                                             : css::computed::TextOverflow::Clip);

    textBlockStyle.SetDisplay(css::computed::Display::Block);

    return textBlockStyle;
  }

  bool HTMLInputElement::ShouldTruncateText(const css::ComputedStyle &style) const noexcept
  {
    if (!IsTextField())
    {
      return false;
    }
    return NodeDocument().FocusedElement() != this
           && style.TextOverflow() == css::computed::TextOverflow::Ellipsis;
  }

  bool HTMLInputElement::SizeShouldIncludeDecoration(int32 &preferredSize) const noexcept
  {
    return _inputType->SizeShouldIncludeDecoration(DefaultSize, preferredSize);
  }

  float HTMLInputElement::DecorationWidth(float inputWidth) const noexcept
  {
    return _inputType->DecorationWidth(inputWidth);
  }

  RenderPtr<RenderElement> HTMLInputElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return _inputType->CreateInputRenderer(krys::move(style));
  }

  void HTMLInputElement::DidAttachRenderers() noexcept
  {
    HTMLTextFormControlElement::DidAttachRenderers();

    _inputType->Attach();

    if (NodeDocument().FocusedElement() == this)
    {
      html::EventLoop::Current().QueueTask(
        html::TaskSource::UserInteraction, NodeDocument(),
        [weakThis = CreateWeakPtr(this)]
        {
          RefPtr<HTMLInputElement> protectedThis = ShareRefPtr(weakThis.get());
          if (!protectedThis || protectedThis->NodeDocument().FocusedElement() != protectedThis)
          {
            return;
          }
          protectedThis->UpdateFocusAppearance(html::SelectionRestorationMode::RestoreOrPlaceCaretAtStart,
                                               SelectionRevealMode::Reveal);
        });
    }
  }

  void HTMLInputElement::DidDetachRenderers() noexcept
  {
    SetFormControlValueMatchesRenderer(false);
    _inputType->Detach();
  }

  void HTMLInputElement::UpdateFocusAppearance(html::SelectionRestorationMode restorationMode,
                                               SelectionRevealMode revealMode) noexcept
  {
    if (IsTextField())
    {
      if (restorationMode == html::SelectionRestorationMode::RestoreOrPlaceCaretAtStart
          && HasCachedSelection())
      {
        RestoreCachedSelection(revealMode);
      }
      else
      {
        SetDefaultSelectionAfterFocus(restorationMode, revealMode);
      }
    }
    else
    {
      HTMLTextFormControlElement::UpdateFocusAppearance(restorationMode, revealMode);
    }
  }

  void HTMLInputElement::DidBlur() noexcept
  {
    _inputType->ElementDidBlur();
  }

  bool HTMLInputElement::MatchesReadWritePseudoClass() const noexcept
  {
    return SupportsReadOnly() && IsMutable();
  }

  void HTMLInputElement::MaxLengthAttributeChanged(Maybe<DOMStringView> newValue) noexcept
  {
    uint32 oldEffectiveMaxLength = EffectiveMaxLength();
    InternalSetMaxLength(ParseLengthAttribute(newValue));
    if (oldEffectiveMaxLength != EffectiveMaxLength())
    {
      UpdateValueIfNeeded();
    }

    UpdateValidity();
  }

  void HTMLInputElement::MinLengthAttributeChanged(Maybe<DOMStringView> newValue) noexcept
  {
    int32 oldMinLength = MinLength();
    InternalSetMinLength(ParseLengthAttribute(newValue));
    if (oldMinLength != MinLength())
    {
      UpdateValueIfNeeded();
    }

    UpdateValidity();
  }

  void HTMLInputElement::UpdateValueIfNeeded() noexcept
  {
    auto newValue = SanitizeValue(_valueIfDirty ? Maybe<DOMStringView>(*_valueIfDirty) : std::nullopt);
    krys_debug_assert(_valueIfDirty || !newValue);
    if (newValue != _valueIfDirty)
    {
      (void)SetValue(newValue.value_or(DOMString()));
    }
  }

  Maybe<DOMString> HTMLInputElement::ResultForDialogSubmit() const noexcept
  {
    return _inputType->ResultForDialogSubmit();
  }

  DOMString HTMLInputElement::FormControlType() const noexcept
  {
    return DOMString(_inputType->FormControlType());
  }

  bool HTMLInputElement::AppendFormData(html::DOMFormData &formData) noexcept
  {
    Ref<html::InputType> protectedInputType = ShareRef(*_inputType);
    return _inputType->IsFormDataAppendable() && _inputType->AppendFormData(formData);
  }

  bool HTMLInputElement::IsSuccessfulSubmitButton() const noexcept
  {
    // HTML spec says that buttons must have names to be considered successful. However, other browsers do not
    // impose this constraint. So we do not.
    return _inputType->CanBeSuccessfulSubmitButton();
  }

  bool HTMLInputElement::MatchesDefaultPseudoClass() const noexcept
  {
    if (_inputType->CanBeSuccessfulSubmitButton())
    {
      return !IsDisabledFormControl() && Form() && Form()->DefaultButton() == this;
    }
    return _inputType->IsCheckable() && _isDefaultChecked;
  }

  void HTMLInputElement::Reset() noexcept
  {
    if (_inputType->StoresValueSeparateFromAttribute())
    {
      // Setting the value to null drops the dirty value, so the value follows the attribute again; the inner
      // editor took the empty value set, so it's given the attribute's.
      (void)SetValue({});
      _valueIfDirty = std::nullopt;
      SetFormControlValueMatchesRenderer(false);
      if (_inputType->HasCreatedShadowSubtree())
      {
        _inputType->UpdateInnerTextValue();
      }
      UpdatePlaceholderVisibility();
      UpdateValidity();
    }

    SetInteractedWithSinceLastFormSubmitEvent(false);
    SetChecked(HasAttribute(u8"checked"));
    _dirtyCheckednessFlag = false;
  }

  bool HTMLInputElement::IsInRange() const noexcept
  {
    return WillValidate() && _inputType->IsInRange(Value());
  }

  bool HTMLInputElement::IsOutOfRange() const noexcept
  {
    return WillValidate() && _inputType->IsOutOfRange(Value());
  }

  bool HTMLInputElement::SupportsReadOnly() const noexcept
  {
    return _inputType->SupportsReadOnly();
  }

  bool HTMLInputElement::SupportsPlaceholder() const noexcept
  {
    return _inputType->SupportsPlaceholder();
  }

  bool HTMLInputElement::IsEnumeratable() const noexcept
  {
    return _inputType->IsEnumeratable();
  }

  bool HTMLInputElement::IsLabelable() const noexcept
  {
    return _inputType->IsLabelable();
  }

  bool HTMLInputElement::IsInteractiveContent() const noexcept
  {
    return _inputType->IsInteractiveContent();
  }

  bool HTMLInputElement::IsRequiredFormControl() const noexcept
  {
    return _inputType->SupportsRequired() && IsRequired();
  }

  bool HTMLInputElement::ShouldAutocomplete() const noexcept
  {
    if (_autocomplete != Uninitialized)
    {
      return _autocomplete == On;
    }
    return HTMLTextFormControlElement::ShouldAutocomplete();
  }

  bool HTMLInputElement::RendererIsNeeded(const css::ComputedStyle &style) noexcept
  {
    return _inputType->RendererIsNeeded() && HTMLTextFormControlElement::RendererIsNeeded(style);
  }

  // https://html.spec.whatwg.org/multipage/input.html#the-input-element:legacy-pre-activation-behavior
  void HTMLInputElement::LegacyPreActivationBehavior(Event &event) noexcept
  {
    // 1. If this element's type attribute is in the Checkbox state, then set this element's checkedness to
    //    its opposite value (i.e. true if it is false, false if it is true) and set this element's
    //    indeterminateness to false.
    // 2. If this element's type attribute is in the Radio Button state, then get a reference to the element
    //    in this element's radio button group that has its checkedness set to true, if any, and then set this
    //    element's checkedness to true.
    // (The checkbox and radio input types' WillDispatchClick, which remember the state to restore.)
    _clickHandlingState = {};
    _clickHandlingState.Trusted = event.IsTrusted();
    auto *mouseEvent = DynamicDowncast<MouseEvent>(event);
    if (event.Type() == event_names::Click && mouseEvent && mouseEvent->Button() == 0)
    {
      _inputType->WillDispatchClick(_clickHandlingState);
      _clickHandlingState.Stateful = true;
    }
  }

  // https://html.spec.whatwg.org/multipage/input.html#the-input-element:activation-behaviour
  void HTMLInputElement::ActivationBehavior(Event &event) noexcept
  {
    // A file input's button (its ::file-selector-button) activates the input, so clicking it opens the
    // chooser, as in Chrome.
    if (IsInUserAgentShadowTree() && UserAgentPart() == css::user_agent_parts::FileSelectorButton())
    {
      if (RefPtr<HTMLInputElement> host =
            ShareRefPtr(DynamicDowncast<HTMLInputElement>(dom::TreeTraversal::ShadowHost(*this)));
          host && host->IsFileUpload())
      {
        host->ActivationBehavior(event);
        return;
      }
    }

    Ref<html::InputType> protectedInputType = ShareRef(*_inputType);

    // 1. If element is not mutable, and element's type attribute is neither in the Checkbox nor in the Radio
    //    state, then return.
    // (Each type's activation behavior checks whether it's disabled, the only immutability for buttons.)
    // 2. Run element's input activation behavior, if any, and do nothing otherwise.
    // (A checkbox's or radio button's fires input and change in DidDispatchClick.)
    if (std::exchange(_clickHandlingState.Stateful, false))
    {
      _inputType->DidDispatchClick(event, _clickHandlingState);
    }
    _clickHandlingState.CheckedRadioButton = nullptr;

    // Image and submit inputs submit their form, and reset inputs reset it.
    _inputType->HandleActivationBehavior(event);

    // 3. If element has a form owner and element's type attribute is not in the Button state, then return.
    if (Form() && _inputType->GetType() != html::InputType::Type::Button)
    {
      return;
    }

    // 4. Run the popover target attribute activation behavior given element and event's target.
    HandlePopoverTargetAction(event.Target().get());
  }

  // https://html.spec.whatwg.org/multipage/input.html#the-input-element:legacy-canceled-activation-behavior
  void HTMLInputElement::LegacyCanceledActivationBehavior(Event &event) noexcept
  {
    // 1. If the element's type attribute is in the Checkbox state, then set the element's checkedness and the
    //    element's indeterminateness back to the values they had before the legacy-pre-activation behavior
    //    was run.
    // 2. If this element's type attribute is in the Radio Button state, then if the element to which a
    //    reference was obtained in the legacy-pre-activation behavior, if any, is still in what is now this
    //    element's radio button group, if it still has one, and if so, set that element's checkedness to
    //    true; or else, if there was no such element, or that element is no longer in this element's radio
    //    button group, or if this element no longer has a radio button group, set this element's checkedness
    //    to false.
    // (The checkbox and radio input types' DidDispatchClick, for a canceled click.)
    Ref<html::InputType> protectedInputType = ShareRef(*_inputType);
    if (std::exchange(_clickHandlingState.Stateful, false))
    {
      _inputType->DidDispatchClick(event, _clickHandlingState);
    }
    _clickHandlingState.CheckedRadioButton = nullptr;
  }

  void HTMLInputElement::DefaultEventHandler(Event &event) noexcept
  {
    Ref<html::InputType> protectedInputType = ShareRef(*_inputType);

    if (auto *mouseEvent = DynamicDowncast<MouseEvent>(event); mouseEvent && mouseEvent->Button() == 0)
    {
      if (mouseEvent->Type() == event_names::Click || mouseEvent->Type() == event_names::AuxClick)
      {
        _inputType->HandleClickEvent(*mouseEvent);
      }
      else if (mouseEvent->Type() == event_names::MouseDown)
      {
        _inputType->HandleMouseDownEvent(*mouseEvent);
      }
      // FIXME: Mouse moves (handleMouseMoveEvent), which only the color input type's picker uses.

      if (mouseEvent->DefaultHandled())
      {
        return;
      }
    }

    if (auto *keyboardEvent = DynamicDowncast<KeyboardEvent>(event);
        keyboardEvent && keyboardEvent->Type() == event_names::KeyDown)
    {
      auto shouldCallBaseEventHandler = _inputType->HandleKeydownEvent(*keyboardEvent);
      if (event.DefaultHandled()
          || shouldCallBaseEventHandler == html::InputType::ShouldCallBaseEventHandler::No)
      {
        return;
      }
    }

    // A text field's keydown and keypress go to editing first, before the handling below.
    bool callBaseClassEarly =
      IsTextField() && (event.Type() == event_names::KeyDown || event.Type() == event_names::KeyPress);
    if (callBaseClassEarly)
    {
      HTMLTextFormControlElement::DefaultEventHandler(event);
      if (event.DefaultHandled())
      {
        return;
      }
    }

    // Use key press event here since sending simulated mouse events on key down blocks the proper sending of
    // the key press event.
    if (auto *keyboardEvent = DynamicDowncast<KeyboardEvent>(event))
    {
      if (keyboardEvent->Type() == event_names::KeyPress)
      {
        _inputType->HandleKeypressEvent(*keyboardEvent);
        if (keyboardEvent->DefaultHandled())
        {
          return;
        }
      }
      else if (keyboardEvent->Type() == event_names::KeyUp)
      {
        _inputType->HandleKeyupEvent(*keyboardEvent);
        if (keyboardEvent->DefaultHandled())
        {
          return;
        }
      }
    }

    if (_inputType->ShouldSubmitImplicitly(event))
    {
      // Form submission finishes editing, just as loss of focus does. If there was a change, send the event
      // now.
      if (WasChangedSinceLastFormControlChangeEvent())
      {
        DispatchFormControlChangeEvent();
      }

      // There may be no form, or a change listener may have removed it.
      if (RefPtr<HTMLFormElement> formElement = ShareRefPtr(Form()))
      {
        formElement->SubmitImplicitly(event, CanTriggerImplicitSubmission());
      }

      event.SetDefaultHandled();
      return;
    }

    if (auto *beforeTextInsertedEvent = DynamicDowncast<BeforeTextInsertedEvent>(event))
    {
      _inputType->HandleBeforeTextInsertedEvent(*beforeTextInsertedEvent);
    }

    _inputType->ForwardEvent(event);

    if (!callBaseClassEarly && !event.DefaultHandled())
    {
      HTMLTextFormControlElement::DefaultEventHandler(event);
    }
  }

  bool HTMLInputElement::HasPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                                            const DOMStringAtom &namespaceURI) const noexcept
  {
    if (namespaceURI == null)
    {
      if (localName == u8"vspace" || localName == u8"hspace" || localName == u8"width"
          || localName == u8"height")
      {
        return true;
      }
      if (localName == u8"border")
      {
        return IsImageButton();
      }
    }
    return HTMLTextFormControlElement::HasPresentationalHintsForAttribute(localName, namespaceURI);
  }

  void HTMLInputElement::CollectPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                                                const DOMStringAtom &namespaceURI,
                                                                DOMStringView value,
                                                                css::MutableStyleProperties &style) noexcept
  {
    if (namespaceURI != null)
    {
      HTMLTextFormControlElement::CollectPresentationalHintsForAttribute(localName, namespaceURI, value,
                                                                         style);
      return;
    }
    if (localName == u8"vspace")
    {
      if (IsImageButton())
      {
        AddHTMLLengthToStyle(style, css::PropertyId::MarginTop, value);
        AddHTMLLengthToStyle(style, css::PropertyId::MarginBottom, value);
      }
      return;
    }
    if (localName == u8"hspace")
    {
      if (IsImageButton())
      {
        AddHTMLLengthToStyle(style, css::PropertyId::MarginLeft, value);
        AddHTMLLengthToStyle(style, css::PropertyId::MarginRight, value);
      }
      return;
    }
    if (localName == u8"align")
    {
      // Only image buttons respect the align attribute.
      if (IsImageButton())
      {
        ApplyAlignmentAttributeToStyle(value, style);
      }
      return;
    }
    if (localName == u8"width")
    {
      if (_inputType->ShouldRespectHeightAndWidthAttributes())
      {
        AddHTMLLengthToStyle(style, css::PropertyId::Width, value);
      }
      if (IsImageButton())
      {
        ApplyAspectRatioFromWidthAndHeightAttributesToStyle(value, AttributeOrEmpty(u8"height"), style);
      }
      return;
    }
    if (localName == u8"height")
    {
      if (_inputType->ShouldRespectHeightAndWidthAttributes())
      {
        AddHTMLLengthToStyle(style, css::PropertyId::Height, value);
      }
      if (IsImageButton())
      {
        ApplyAspectRatioFromWidthAndHeightAttributesToStyle(AttributeOrEmpty(u8"width"), value, style);
      }
      return;
    }
    if (localName == u8"border")
    {
      if (IsImageButton())
      {
        ApplyBorderAttributeToStyle(value, style);
      }
      return;
    }
    HTMLTextFormControlElement::CollectPresentationalHintsForAttribute(localName, namespaceURI, value, style);
  }

  void HTMLInputElement::OnInsert() noexcept
  {
    HTMLTextFormControlElement::OnInsert();
    ResetListAttributeTargetObserver();
    if (IsRadioButton())
    {
      UpdateValidity();
    }
    if (IsConnected() && _inputType->NeedsShadowSubtree() && !_inputType->HasCreatedShadowSubtree()
        && !_hasPendingUserAgentShadowTreeUpdate)
    {
      NodeDocument().AddElementWithPendingUserAgentShadowTreeUpdate(*this);
      _hasPendingUserAgentShadowTreeUpdate = true;
    }
    if (!IsConnected())
    {
      AddToRadioButtonGroup();
    }
  }

  void HTMLInputElement::OnPostConnection() noexcept
  {
    HTMLTextFormControlElement::OnPostConnection();
    if (!Form())
    {
      AddToRadioButtonGroup();
    }
  }

  void HTMLInputElement::OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept
  {
    HTMLTextFormControlElement::OnRemove(isSubtreeRoot, oldAncestor);
    bool disconnectedFromDocument = oldAncestor.IsConnected();
    bool treeScopeChanged = &oldAncestor.TreeScope() != &TreeScope();
    if (treeScopeChanged && IsRadioButton())
    {
      oldAncestor.TreeScope().RadioButtonGroups().RemoveButton(*this);
    }
    if (disconnectedFromDocument && !Form())
    {
      RemoveFromRadioButtonGroup();
    }
    if (disconnectedFromDocument && _hasPendingUserAgentShadowTreeUpdate)
    {
      NodeDocument().RemoveElementWithPendingUserAgentShadowTreeUpdate(*this);
      _hasPendingUserAgentShadowTreeUpdate = false;
    }
    krys_debug_assert(!IsConnected());
    if (disconnectedFromDocument && !Form() && IsRadioButton())
    {
      UpdateValidity();
    }
    ResetListAttributeTargetObserver();
  }

  void HTMLInputElement::ResetListAttributeTargetObserver() noexcept
  {
    if (IsConnected())
    {
      if (auto list = GetAttribute(u8"list"))
      {
        _listAttributeTargetObserver =
          CreateUnique<html::ListAttributeTargetObserver>(DOMStringAtom(*list), *this);
        return;
      }
    }
    _listAttributeTargetObserver = nullptr;
  }

  void HTMLInputElement::OnAdopt(Document &oldDocument) noexcept
  {
    HTMLTextFormControlElement::OnAdopt(oldDocument);
    if (_imageLoader)
    {
      _imageLoader->ElementDidMoveToNewDocument(oldDocument);
    }
    // A document without a browsing context loads no images, so it may only start now.
    if (IsImageButton())
    {
      EnsureImageLoader().UpdateFromElement();
    }
  }

  void HTMLInputElement::AddToRadioButtonGroup() noexcept
  {
    if (auto *buttons = RadioButtonGroups())
    {
      buttons->AddButton(*this);
    }
  }

  void HTMLInputElement::RemoveFromRadioButtonGroup() noexcept
  {
    if (auto *buttons = RadioButtonGroups())
    {
      buttons->RemoveButton(*this);
    }
  }

  void HTMLInputElement::UpdateType(DOMStringView typeAttributeValue) noexcept
  {
    krys_debug_assert(_inputType);
    auto newType = html::InputType::CreateIfDifferent(*this, typeAttributeValue, _inputType.get());
    if (!newType)
    {
      return;
    }
    krys_debug_assert(_inputType->GetType() != newType->GetType());

    css::PseudoClassChangeInvalidation defaultInvalidation(*this, css::SelectorPseudoClass::Default,
                                                           css::PseudoClassChangeInvalidation::AnyValue);

    RemoveFromRadioButtonGroup();

    bool didSupportReadOnly = _inputType->SupportsReadOnly();
    bool willSupportReadOnly = newType->SupportsReadOnly();
    Maybe<css::PseudoClassChangeInvalidation> readWriteInvalidation;

    bool didStoreValue = _inputType->StoresValueSeparateFromAttribute();
    bool willStoreValue = newType->StoresValueSeparateFromAttribute();
    bool didRespectHeightAndWidth = _inputType->ShouldRespectHeightAndWidthAttributes();
    bool wasImageButton = _inputType->IsImageButton();
    bool wasSuccessfulSubmitButtonCandidate = _inputType->CanBeSuccessfulSubmitButton();

    // https://html.spec.whatwg.org/multipage/input.html#input-type-change
    // 1. If the previous state of the element's type attribute put the value IDL attribute in the value mode,
    //    and the element's value is not the empty string, and the new state of the element's type attribute
    //    puts the value IDL attribute in either the default mode or the default/on mode, then set the
    //    element's value content attribute to the element's value.
    if (didStoreValue && !willStoreValue)
    {
      if (auto dirtyValue = std::exchange(_valueIfDirty, std::nullopt); dirtyValue && !dirtyValue->empty())
      {
        (void)SetAttribute(u8"value", krys::move(*dirtyValue));
      }
    }

    _inputType->RemoveShadowSubtree();
    _inputType->DetachFromElement();
    auto oldType = _inputType->GetType();

    bool didDirAutoUseValue = _inputType->DirAutoUsesValue();

    // 7. Let previouslySelectable be true if setRangeText() previously applied to the element, and false
    //    otherwise.
    bool previouslySelectable = _inputType->SupportsSelectionAPI();

    // 4. Update the element's rendering and behavior to the new state's.
    _inputType = krys::move(newType);

    // 2. Otherwise, if the previous state of the element's type attribute put the value IDL attribute in any
    //    mode other than the value mode, and the new state of the element's type attribute puts the value IDL
    //    attribute in the value mode, then set the value of the element to the value of the value content
    //    attribute, if there is one, or the empty string otherwise, and then set the control's dirty value
    //    flag to false.
    // 6. Invoke the value sanitization algorithm, if one is defined for the type attribute's new state.
    // (Both at once, and the filename mode's value of step 3 is its own.)
    // 3. Otherwise, if the previous state of the element's type attribute put the value IDL attribute in any
    //    mode other than the filename mode, and the new state of the element's type attribute puts the value
    //    IDL attribute in the filename mode, then set the value of the element to the empty string.
    if (!didStoreValue && willStoreValue)
    {
      auto valueAttribute = GetAttribute(u8"value");
      _valueIfDirty = SanitizeValue(valueAttribute ? Maybe<DOMStringView>(*valueAttribute) : std::nullopt);
    }
    else
    {
      UpdateValueIfNeeded();
    }
    _inputType->CreateShadowSubtreeIfNeeded();

    // https://html.spec.whatwg.org/multipage/dom.html#auto-directionality
    if (oldType == html::InputType::Type::Telephone
        || _inputType->GetType() == html::InputType::Type::Telephone
        || (HasAutoTextDirectionState() && didDirAutoUseValue != _inputType->DirAutoUsesValue()))
    {
      UpdateEffectiveTextDirection();
    }

    if (didSupportReadOnly != willSupportReadOnly && HasAttribute(u8"readonly")) KRYS_UNLIKELY
    {
      readWriteInvalidation.emplace(*this, std::initializer_list<Pair<css::SelectorPseudoClass, bool>> {
                                             {css::SelectorPseudoClass::ReadWrite, !willSupportReadOnly},
                                             {css::SelectorPseudoClass::ReadOnly, willSupportReadOnly},
                                           });
      ReadOnlyStateChanged();
    }

    UpdateWillValidateAndValidity();

    SetFormControlValueMatchesRenderer(false);

    _wasModifiedByUser = false;

    if (didRespectHeightAndWidth != _inputType->ShouldRespectHeightAndWidthAttributes()
        || wasImageButton != _inputType->IsImageButton())
    {
      // The presentational hints of the width, height, align, border, vspace and hspace attributes depend on
      // the type.
      InvalidatePresentationalHintStyle();
    }

    if (auto *form = Form();
        form && wasSuccessfulSubmitButtonCandidate != _inputType->CanBeSuccessfulSubmitButton())
    {
      form->ResetDefaultButton();
    }

    // 5. Signal a type change for the element.
    // (Removing it from its radio button group above, and adding it again in RunPostTypeUpdateTasks.)
    RunPostTypeUpdateTasks();
    _inputType->DidBecomeElementType();

    // 8. Let nowSelectable be true if setRangeText() now applies to the element, and false otherwise.
    bool nowSelectable = _inputType->SupportsSelectionAPI();
    // 9. If previouslySelectable is false and nowSelectable is true, set the element's text entry cursor
    //    position to the beginning of the text control, and set its selection direction to "none".
    if (!previouslySelectable && nowSelectable)
    {
      auto direction = html::TextFieldSelectionDirection::SelectionHasNoDirection;
      // https://html.spec.whatwg.org/multipage/form-control-infrastructure.html#set-the-selection-direction
      if (IsTextField() && NodeDocument().Frame()
          && NodeDocument().GetEditor().Behavior().ShouldConsiderSelectionAsDirectional())
      {
        direction = html::TextFieldSelectionDirection::SelectionHasForwardDirection;
      }
      CacheSelection(0, 0, direction);
    }

    UpdateValidity();
    UpdatePlaceholderVisibility();
  }

  void HTMLInputElement::RunPostTypeUpdateTasks() noexcept
  {
    krys_debug_assert(_inputType);

    if (_inputType->HasActivationBehavior())
    {
      _eventTargetFlags.Add(dom::EventTargetFlag::HasActivationBehavior);
    }
    else
    {
      _eventTargetFlags.Remove(dom::EventTargetFlag::HasActivationBehavior);
    }

    if (Renderer())
    {
      InvalidateStyleAndRenderersForSubtree();
    }

    if (NodeDocument().FocusedElement() == this)
    {
      UpdateFocusAppearance(html::SelectionRestorationMode::RestoreOrPlaceCaretAtStart,
                            SelectionRevealMode::Reveal);
    }

    SetChangedSinceLastFormControlChangeEvent(false);

    AddToRadioButtonGroup();
  }

  void HTMLInputElement::OnAttributeChanged(const DOMStringAtom &localName, Maybe<DOMStringView> oldValue,
                                            Maybe<DOMStringView> value,
                                            const DOMStringAtom &namespaceURI) noexcept
  {
    if (oldValue == value)
    {
      return;
    }

    krys_debug_assert(_inputType);
    Ref<html::InputType> protectedInputType = ShareRef(*_inputType);

    HTMLTextFormControlElement::OnAttributeChanged(localName, oldValue, value, namespaceURI);
    if (namespaceURI != null)
    {
      return;
    }

    if (localName == u8"type")
    {
      UpdateType(value.value_or(DOMStringView()));
    }
    else if (localName == u8"value")
    {
      // We only need to invalidate if the form is looking at the default value right now.
      if (!HasDirtyValue())
      {
        UpdatePlaceholderVisibility();
        InvalidateStyleForSubtree();
        SetFormControlValueMatchesRenderer(false);
        // A button's box has the text.
        MarkForLayout(dom::LayoutMark::NeedsBoxes);
      }
      UpdateValidity();
      if (SelfOrPrecedingNodesAffectDirAuto())
      {
        UpdateEffectiveTextDirection();
      }
    }
    else if (localName == u8"name")
    {
      RemoveFromRadioButtonGroup();
      _name = DOMString(value.value_or(DOMStringView()));
      AddToRadioButtonGroup();
    }
    else if (localName == u8"checked")
    {
      SetDefaultCheckedState(value.has_value());
      if (!_dirtyCheckednessFlag)
      {
        SetChecked(value.has_value());
        // The checked attribute doesn't make the checkedness dirty.
        _dirtyCheckednessFlag = false;
      }
    }
    else if (localName == u8"autocomplete")
    {
      auto newValue = value.value_or(DOMStringView());
      if (text::IsASCIICaselessEqual(newValue, u8"off"))
      {
        _autocomplete = Off;
      }
      else
      {
        _autocomplete = newValue.empty() ? Uninitialized : On;
      }
    }
    else if (localName == u8"maxlength")
    {
      MaxLengthAttributeChanged(value);
    }
    else if (localName == u8"minlength")
    {
      MinLengthAttributeChanged(value);
    }
    else if (localName == u8"size")
    {
      uint32 oldSize = _size;
      _size = LimitToOnlyHTMLNonNegativeNumbersGreaterThanZero(value, DefaultSize);
      if (_size != oldSize)
      {
        ReportLayoutChange(dom::LayoutMark::NeedsLayout);
      }
    }
    else if (localName == u8"max" || localName == u8"min" || localName == u8"multiple"
             || localName == u8"pattern" || localName == u8"step")
    {
      UpdateValidity();
    }
    else if (localName == u8"alpha" || localName == u8"colorspace")
    {
      if (IsColorControl())
      {
        UpdateValueIfNeeded();
        UpdateValidity();
      }
    }
    else if (localName == u8"list")
    {
      _hasNonEmptyList = value && !value->empty();
      if (_hasNonEmptyList)
      {
        ResetListAttributeTargetObserver();
        DataListMayHaveChanged();
      }
    }

    _inputType->AttributeChanged(localName);
  }

  void HTMLInputElement::OnClone(Node &copy, bool subtree) noexcept
  {
    HTMLTextFormControlElement::OnClone(copy, subtree);

    auto &clone = Downcast<HTMLInputElement>(copy);
    clone._valueIfDirty = _valueIfDirty;
    clone._wasModifiedByUser = false;
    clone.SetChecked(_isChecked);
    clone._isDefaultChecked = _isDefaultChecked;
    clone._dirtyCheckednessFlag = _dirtyCheckednessFlag;
    clone._isIndeterminate = _isIndeterminate;

    clone.UpdateValidity();
    clone.SetFormControlValueMatchesRenderer(false);
    if (clone._inputType->HasCreatedShadowSubtree())
    {
      clone._inputType->UpdateInnerTextValue();
    }
  }

  bool HTMLInputElement::IsEmptyValue() const noexcept
  {
    return _inputType->IsEmptyValue();
  }

  void HTMLInputElement::UpdatePlaceholderText() noexcept
  {
    _inputType->UpdatePlaceholderText();
  }

  void HTMLInputElement::SubtreeHasChanged() noexcept
  {
    _inputType->SubtreeHasChanged();
    // When typing in an input field, childrenChanged is not called, so we need to force the directionality
    // check.
    if (SelfOrPrecedingNodesAffectDirAuto())
    {
      UpdateEffectiveTextDirection();
    }
  }

  void HTMLInputElement::HandleFocusEvent(Node *oldFocusedNode) noexcept
  {
    _inputType->HandleFocusEvent(oldFocusedNode);

    InvalidateStyleOnFocusChangeIfNeeded();
  }

  void HTMLInputElement::HandleBlurEvent() noexcept
  {
    _inputType->HandleBlurEvent();

    InvalidateStyleOnFocusChangeIfNeeded();
  }

  void HTMLInputElement::WillChangeForm() noexcept
  {
    RemoveFromRadioButtonGroup();
    HTMLTextFormControlElement::WillChangeForm();
  }

  void HTMLInputElement::DidChangeForm() noexcept
  {
    HTMLTextFormControlElement::DidChangeForm();
    AddToRadioButtonGroup();
  }

  bool HTMLInputElement::ComputeWillValidate() const noexcept
  {
    return _inputType->SupportsValidation() && HTMLTextFormControlElement::ComputeWillValidate();
  }

  void HTMLInputElement::RequiredStateChanged() noexcept
  {
    HTMLTextFormControlElement::RequiredStateChanged();
    if (auto *buttons = RadioButtonGroups())
    {
      buttons->RequiredStateChanged(*this);
    }
    _inputType->RequiredStateChanged();
  }

  void HTMLInputElement::DisabledStateChanged() noexcept
  {
    HTMLTextFormControlElement::DisabledStateChanged();
    _inputType->DisabledStateChanged();
  }

  void HTMLInputElement::ReadOnlyStateChanged() noexcept
  {
    HTMLTextFormControlElement::ReadOnlyStateChanged();
    _inputType->ReadOnlyStateChanged();
  }
}
