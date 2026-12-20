#include "Krystal.Web/SVG/Elements/SVGComponentTransferFunctionElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFEComponentTransferElement.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGComponentTransferFunctionElement::SVGComponentTransferFunctionElement(
    Document &document, svg::ElementInterface interface) noexcept
      : SVGElement(document, CreateUnique<PropertyRegistry>(*this), interface),
        _type(SVGAnimatedEnumeration::Create(this, ComponentTransferType::FECOMPONENTTRANSFER_TYPE_IDENTITY)),
        _tableValues(SVGAnimatedNumberList::Create(this)), _slope(SVGAnimatedNumber::Create(this, 1)),
        _intercept(SVGAnimatedNumber::Create(this)), _amplitude(SVGAnimatedNumber::Create(this, 1)),
        _exponent(SVGAnimatedNumber::Create(this, 1)), _offset(SVGAnimatedNumber::Create(this))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<ComponentTransferType, &SVGComponentTransferFunctionElement::_type>(
        SVGNames::TypeAttr());
      PropertyRegistry::RegisterProperty<&SVGComponentTransferFunctionElement::_tableValues>(
        SVGNames::TableValuesAttr());
      PropertyRegistry::RegisterProperty<&SVGComponentTransferFunctionElement::_slope>(SVGNames::SlopeAttr());
      PropertyRegistry::RegisterProperty<&SVGComponentTransferFunctionElement::_intercept>(
        SVGNames::InterceptAttr());
      PropertyRegistry::RegisterProperty<&SVGComponentTransferFunctionElement::_amplitude>(
        SVGNames::AmplitudeAttr());
      PropertyRegistry::RegisterProperty<&SVGComponentTransferFunctionElement::_exponent>(
        SVGNames::ExponentAttr());
      PropertyRegistry::RegisterProperty<&SVGComponentTransferFunctionElement::_offset>(
        SVGNames::OffsetAttr());
    }
  }

  ComponentTransferFunction SVGComponentTransferFunctionElement::TransferFunction() const noexcept
  {
    return {GetType(), Slope(), Intercept(), Amplitude(), Exponent(), Offset(), TableValues()};
  }

  void SVGComponentTransferFunctionElement::AttributeChanged(const QualifiedName &name,
                                                             Maybe<DOMStringView> oldValue,
                                                             Maybe<DOMStringView> value) noexcept
  {
    // An absent or invalid value is the attribute's initial value.
    if (name == SVGNames::TypeAttr())
    {
      _type->SetBaseValInternal(svg::EnumerationFromAttribute(
        *this, value, ComponentTransferType::FECOMPONENTTRANSFER_TYPE_IDENTITY));
    }
    else if (name == SVGNames::TableValuesAttr())
    {
      _tableValues->BaseVal()->Parse(value.value_or(DOMStringView {}));
    }
    else if (name == SVGNames::SlopeAttr())
    {
      _slope->SetBaseValInternal(svg::NumberFromAttribute(value, 1));
    }
    else if (name == SVGNames::InterceptAttr())
    {
      _intercept->SetBaseValInternal(svg::NumberFromAttribute(value, 0));
    }
    else if (name == SVGNames::AmplitudeAttr())
    {
      _amplitude->SetBaseValInternal(svg::NumberFromAttribute(value, 1));
    }
    else if (name == SVGNames::ExponentAttr())
    {
      _exponent->SetBaseValInternal(svg::NumberFromAttribute(value, 1));
    }
    else if (name == SVGNames::OffsetAttr())
    {
      _offset->SetBaseValInternal(svg::NumberFromAttribute(value, 0));
    }
    SVGElement::AttributeChanged(name, oldValue, value);
  }

  void SVGComponentTransferFunctionElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName))
    {
      if (auto *transfer = DynamicDowncast<SVGFEComponentTransferElement>(ParentElement()))
      {
        InstanceInvalidationGuard guard(*this);
        transfer->TransferFunctionAttributeChanged(*this, attributeName);
      }
      return;
    }
    SVGElement::SVGAttributeChanged(attributeName);
  }
}
