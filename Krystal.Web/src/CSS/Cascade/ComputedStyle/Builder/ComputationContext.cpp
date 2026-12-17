#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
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
  ComputationContext::ComputationContext(ComputedStyle &style) noexcept : _style(style), _font(*this)
  {
  }

  ComputationContext::ComputationContext(ComputedStyle &style, ComputationInputs &&inputs) noexcept
      : _style(style), _inputs(krys::move(inputs)), _toLengthConversionData(style, *this), _font(*this)
  {
  }

  ComputationContext::~ComputationContext() noexcept = default;

  float ComputationContext::TextZoomFactor() const noexcept
  {
    const auto *frame = GetDocument().Frame();
    return frame ? frame->TextZoomFactor() : 1.0f;
  }

  bool ComputationContext::UseSVGZoomRules() const noexcept
  {
    return Is<SVGElement>(GetElement());
  }

  bool ComputationContext::UseSVGZoomRulesForLength() const noexcept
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

  void ComputationContext::RegisterContentAttribute(const CSSOMStringAtom &attributeLocalName) noexcept
  {
    // Only these pseudo-elements show attributes, so nothing else restyles when one changes.
    auto pseudoElement = _style.GetPseudoElementType();
    if (pseudoElement == PseudoElementType::Before || pseudoElement == PseudoElementType::After)
    {
      _registeredContentAttributes.push_back(attributeLocalName);
    }
  }

  PropertyId ComputationContext::CssPropertyId() const noexcept
  {
    return _currentProperty ? _currentProperty->Id : PropertyId::Invalid;
  }

  bool ComputationContext::IsCurrentPropertyInvalidAtComputedValueTime() const noexcept
  {
    return _invalidAtComputedValueTimeProperties[ToUnderlying(CssPropertyId())];
  }

  void ComputationContext::SetCurrentPropertyInvalidAtComputedValueTime() noexcept
  {
    _invalidAtComputedValueTimeProperties[ToUnderlying(CssPropertyId())] = true;
  }

  void ComputationContext::SetUsesViewportUnits() noexcept
  {
    _style.SetUsesViewportUnits();
  }

  void ComputationContext::SetUsesContainerUnits() noexcept
  {
    _style.SetUsesContainerUnits();
  }
}
