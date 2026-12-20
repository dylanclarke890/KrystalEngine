#include "Krystal.Web/SVG/Elements/SVGFECompositeElement.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGFECompositeElement::SVGFECompositeElement(Document &document) noexcept
      : SVGFilterPrimitiveStandardAttributes(document, CreateUnique<PropertyRegistry>(*this),
                                             svg::ElementInterface::FEComposite),
        _in1(SVGAnimatedString::Create(this)), _in2(SVGAnimatedString::Create(this)),
        _operator(SVGAnimatedEnumeration::Create(this, CompositeOperationType::FECOMPOSITE_OPERATOR_OVER)),
        _k1(SVGAnimatedNumber::Create(this)), _k2(SVGAnimatedNumber::Create(this)),
        _k3(SVGAnimatedNumber::Create(this)), _k4(SVGAnimatedNumber::Create(this))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGFECompositeElement::_in1>(SVGNames::InAttr());
      PropertyRegistry::RegisterProperty<&SVGFECompositeElement::_in2>(SVGNames::In2Attr());
      PropertyRegistry::RegisterProperty<CompositeOperationType, &SVGFECompositeElement::_operator>(
        SVGNames::OperatorAttr());
      PropertyRegistry::RegisterProperty<&SVGFECompositeElement::_k1>(SVGNames::K1Attr());
      PropertyRegistry::RegisterProperty<&SVGFECompositeElement::_k2>(SVGNames::K2Attr());
      PropertyRegistry::RegisterProperty<&SVGFECompositeElement::_k3>(SVGNames::K3Attr());
      PropertyRegistry::RegisterProperty<&SVGFECompositeElement::_k4>(SVGNames::K4Attr());
    }
  }

  void SVGFECompositeElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                               Maybe<DOMStringView> value) noexcept
  {
    // An absent or invalid value is the attribute's initial value.
    if (name == SVGNames::InAttr())
    {
      _in1->SetBaseValInternal(DOMString(value.value_or(DOMStringView {})));
    }
    else if (name == SVGNames::In2Attr())
    {
      _in2->SetBaseValInternal(DOMString(value.value_or(DOMStringView {})));
    }
    else if (name == SVGNames::OperatorAttr())
    {
      _operator->SetBaseValInternal(
        svg::EnumerationFromAttribute(*this, value, CompositeOperationType::FECOMPOSITE_OPERATOR_OVER));
    }
    else if (name == SVGNames::K1Attr())
    {
      _k1->SetBaseValInternal(svg::NumberFromAttribute(value, 0));
    }
    else if (name == SVGNames::K2Attr())
    {
      _k2->SetBaseValInternal(svg::NumberFromAttribute(value, 0));
    }
    else if (name == SVGNames::K3Attr())
    {
      _k3->SetBaseValInternal(svg::NumberFromAttribute(value, 0));
    }
    else if (name == SVGNames::K4Attr())
    {
      _k4->SetBaseValInternal(svg::NumberFromAttribute(value, 0));
    }
    SVGFilterPrimitiveStandardAttributes::AttributeChanged(name, oldValue, value);
  }

  void SVGFECompositeElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (attributeName == SVGNames::InAttr() || attributeName == SVGNames::In2Attr())
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }
    if (attributeName == SVGNames::OperatorAttr() || attributeName == SVGNames::K1Attr()
        || attributeName == SVGNames::K2Attr() || attributeName == SVGNames::K3Attr()
        || attributeName == SVGNames::K4Attr())
    {
      InstanceInvalidationGuard guard(*this);
      PrimitiveAttributeChanged(attributeName);
      return;
    }
    SVGFilterPrimitiveStandardAttributes::SVGAttributeChanged(attributeName);
  }

  Maybe<FilterPrimitive::Effect>
    SVGFECompositeElement::CreateFilterPrimitive(const GraphicsContext &) const noexcept
  {
    return FilterPrimitive::Composite {Operator(), K1(), K2(), K3(), K4()};
  }
}
