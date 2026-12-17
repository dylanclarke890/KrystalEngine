#include "Krystal.Web/CSS/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"

namespace krys::web::css
{
  StyleBuilderState::StyleBuilderState(ComputedStyle &style) noexcept : _style(style), _font(*this)
  {
  }

  StyleBuilderState::StyleBuilderState(ComputedStyle &style, StyleBuilderContext &&context) noexcept
      : _style(style), _context(krys::move(context)), _cssToLengthConversionData(style, *this), _font(*this)
  {
  }

  StyleBuilderState::~StyleBuilderState() noexcept = default;

  float StyleBuilderState::TextZoomFactor() const noexcept
  {
    const auto *frame = GetDocument().Frame();
    return frame ? frame->TextZoomFactor() : 1.0f;
  }

  bool StyleBuilderState::UseSVGZoomRules() const noexcept
  {
    return Is<SVGElement>(GetElement());
  }

  bool StyleBuilderState::UseSVGZoomRulesForLength() const noexcept
  {
    const auto *element = DynamicDowncast<SVGElement>(GetElement());
    if (!element)
    {
      return false;
    }
    // An `<svg>` with a parent has boxes' lengths, which zoom as CSS's do.
    bool isBox = Is<SVGSvgElement>(*element) && element->ParentNode();
    return !isBox;
  }

  void StyleBuilderState::RegisterContentAttribute(const CSSOMStringAtom &attributeLocalName) noexcept
  {
    // Only these pseudo-elements show attributes, so nothing else restyles when one changes.
    auto pseudoElement = _style.GetPseudoElementType();
    if (pseudoElement == PseudoElementType::Before || pseudoElement == PseudoElementType::After)
    {
      _registeredContentAttributes.push_back(attributeLocalName);
    }
  }

  PropertyId StyleBuilderState::CssPropertyId() const noexcept
  {
    return _currentProperty ? _currentProperty->Id : PropertyId::Invalid;
  }

  bool StyleBuilderState::IsCurrentPropertyInvalidAtComputedValueTime() const noexcept
  {
    return _invalidAtComputedValueTimeProperties[ToUnderlying(CssPropertyId())];
  }

  void StyleBuilderState::SetCurrentPropertyInvalidAtComputedValueTime() noexcept
  {
    _invalidAtComputedValueTimeProperties[ToUnderlying(CssPropertyId())] = true;
  }

  void StyleBuilderState::SetUsesViewportUnits() noexcept
  {
    _style.SetUsesViewportUnits();
  }

  void StyleBuilderState::SetUsesContainerUnits() noexcept
  {
    _style.SetUsesContainerUnits();
  }
}
