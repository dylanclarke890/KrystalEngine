#include "Krystal.Web/SVG/Elements/SVGFEDisplacementMapElement.hpp"
#include "Krystal.Web/Graphics/Filters/FilterOutsets.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"
#include <cmath>

namespace krys::web
{
  SVGFEDisplacementMapElement::SVGFEDisplacementMapElement(Document &document) noexcept
      : SVGFilterPrimitiveStandardAttributes(document, CreateUnique<PropertyRegistry>(*this),
                                             svg::ElementInterface::FEDisplacementMap),
        _in1(SVGAnimatedString::Create(this)), _in2(SVGAnimatedString::Create(this)),
        _scale(SVGAnimatedNumber::Create(this)),
        _xChannelSelector(SVGAnimatedEnumeration::Create(this, ChannelSelectorType::CHANNEL_A)),
        _yChannelSelector(SVGAnimatedEnumeration::Create(this, ChannelSelectorType::CHANNEL_A))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGFEDisplacementMapElement::_in1>(SVGNames::InAttr());
      PropertyRegistry::RegisterProperty<&SVGFEDisplacementMapElement::_in2>(SVGNames::In2Attr());
      PropertyRegistry::RegisterProperty<&SVGFEDisplacementMapElement::_scale>(SVGNames::ScaleAttr());
      PropertyRegistry::RegisterProperty<ChannelSelectorType,
                                         &SVGFEDisplacementMapElement::_xChannelSelector>(
        SVGNames::XChannelSelectorAttr());
      PropertyRegistry::RegisterProperty<ChannelSelectorType,
                                         &SVGFEDisplacementMapElement::_yChannelSelector>(
        SVGNames::YChannelSelectorAttr());
    }
  }

  void SVGFEDisplacementMapElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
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
    else if (name == SVGNames::ScaleAttr())
    {
      _scale->SetBaseValInternal(svg::NumberFromAttribute(value, 0));
    }
    else if (name == SVGNames::XChannelSelectorAttr())
    {
      _xChannelSelector->SetBaseValInternal(
        svg::EnumerationFromAttribute(*this, value, ChannelSelectorType::CHANNEL_A));
    }
    else if (name == SVGNames::YChannelSelectorAttr())
    {
      _yChannelSelector->SetBaseValInternal(
        svg::EnumerationFromAttribute(*this, value, ChannelSelectorType::CHANNEL_A));
    }
    SVGFilterPrimitiveStandardAttributes::AttributeChanged(name, oldValue, value);
  }

  void SVGFEDisplacementMapElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (attributeName == SVGNames::InAttr() || attributeName == SVGNames::In2Attr())
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }
    if (attributeName == SVGNames::ScaleAttr() || attributeName == SVGNames::XChannelSelectorAttr()
        || attributeName == SVGNames::YChannelSelectorAttr())
    {
      InstanceInvalidationGuard guard(*this);
      PrimitiveAttributeChanged(attributeName);
      return;
    }
    SVGFilterPrimitiveStandardAttributes::SVGAttributeChanged(attributeName);
  }

  IntOutsets SVGFEDisplacementMapElement::Outsets(const RectF &targetBoundingBox,
                                                  SVGUnitTypes::SVGUnitType primitiveUnits) const noexcept
  {
    // A pixel moves by at most half the scale either way.
    auto halfScale = std::abs(Scale() / 2);
    auto displacement =
      ResolvedPrimitiveSize(SizeF {halfScale, halfScale}, targetBoundingBox, primitiveUnits);
    return DisplacementOutsets(displacement);
  }

  Maybe<FilterPrimitive::Effect>
    SVGFEDisplacementMapElement::CreateFilterPrimitive(const GraphicsContext &) const noexcept
  {
    return FilterPrimitive::DisplacementMap {XChannelSelector(), YChannelSelector(), Scale()};
  }
}
