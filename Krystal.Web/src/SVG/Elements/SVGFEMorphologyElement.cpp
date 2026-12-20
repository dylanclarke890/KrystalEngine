#include "Krystal.Web/SVG/Elements/SVGFEMorphologyElement.hpp"
#include "Krystal.Web/Graphics/Filters/FilterOutsets.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGFEMorphologyElement::SVGFEMorphologyElement(Document &document) noexcept
      : SVGFilterPrimitiveStandardAttributes(document, CreateUnique<PropertyRegistry>(*this),
                                             svg::ElementInterface::FEMorphology),
        _in1(SVGAnimatedString::Create(this)),
        _operator(SVGAnimatedEnumeration::Create(this, MorphologyOperatorType::Erode)),
        _radiusX(SVGAnimatedNumber::Create(this)), _radiusY(SVGAnimatedNumber::Create(this))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGFEMorphologyElement::_in1>(SVGNames::InAttr());
      PropertyRegistry::RegisterProperty<MorphologyOperatorType, &SVGFEMorphologyElement::_operator>(
        SVGNames::OperatorAttr());
      PropertyRegistry::RegisterProperty<&SVGFEMorphologyElement::_radiusX,
                                         &SVGFEMorphologyElement::_radiusY>(SVGNames::RadiusAttr());
    }
  }

  void SVGFEMorphologyElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                                Maybe<DOMStringView> value) noexcept
  {
    // An absent or invalid value is the attribute's initial value.
    if (name == SVGNames::InAttr())
    {
      _in1->SetBaseValInternal(DOMString(value.value_or(DOMStringView {})));
    }
    else if (name == SVGNames::OperatorAttr())
    {
      _operator->SetBaseValInternal(
        svg::EnumerationFromAttribute(*this, value, MorphologyOperatorType::Erode));
    }
    else if (name == SVGNames::RadiusAttr())
    {
      auto [x, y] = svg::NumberOptionalNumberFromAttribute(value, 0);
      _radiusX->SetBaseValInternal(x);
      _radiusY->SetBaseValInternal(y);
    }
    SVGFilterPrimitiveStandardAttributes::AttributeChanged(name, oldValue, value);
  }

  void SVGFEMorphologyElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (attributeName == SVGNames::InAttr())
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }
    if (attributeName == SVGNames::OperatorAttr() || attributeName == SVGNames::RadiusAttr())
    {
      InstanceInvalidationGuard guard(*this);
      PrimitiveAttributeChanged(attributeName);
      return;
    }
    SVGFilterPrimitiveStandardAttributes::SVGAttributeChanged(attributeName);
  }

  bool SVGFEMorphologyElement::IsIdentity() const noexcept
  {
    // A radius that isn't above 0 disables the primitive, which passes its input through.
    return RadiusX() <= 0 && RadiusY() <= 0;
  }

  IntOutsets SVGFEMorphologyElement::Outsets(const RectF &targetBoundingBox,
                                             SVGUnitTypes::SVGUnitType primitiveUnits) const noexcept
  {
    auto radius = ResolvedPrimitiveSize({RadiusX(), RadiusY()}, targetBoundingBox, primitiveUnits);
    auto width = static_cast<int>(radius.Width());
    auto height = static_cast<int>(radius.Height());
    return {height, width, height, width};
  }

  Maybe<FilterPrimitive::Effect>
    SVGFEMorphologyElement::CreateFilterPrimitive(const GraphicsContext &) const noexcept
  {
    return FilterPrimitive::Morphology {Operator(), {RadiusX(), RadiusY()}};
  }
}
