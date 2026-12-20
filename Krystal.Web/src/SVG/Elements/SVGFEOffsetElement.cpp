#include "Krystal.Web/SVG/Elements/SVGFEOffsetElement.hpp"
#include "Krystal.Web/Graphics/Filters/FilterOutsets.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGFEOffsetElement::SVGFEOffsetElement(Document &document) noexcept
      : SVGFilterPrimitiveStandardAttributes(document, CreateUnique<PropertyRegistry>(*this),
                                             svg::ElementInterface::FEOffset),
        _in1(SVGAnimatedString::Create(this)), _dx(SVGAnimatedNumber::Create(this)),
        _dy(SVGAnimatedNumber::Create(this))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGFEOffsetElement::_in1>(SVGNames::InAttr());
      PropertyRegistry::RegisterProperty<&SVGFEOffsetElement::_dx>(SVGNames::DxAttr());
      PropertyRegistry::RegisterProperty<&SVGFEOffsetElement::_dy>(SVGNames::DyAttr());
    }
  }

  void SVGFEOffsetElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                            Maybe<DOMStringView> value) noexcept
  {
    // An absent or invalid value is the attribute's initial value.
    if (name == SVGNames::InAttr())
    {
      _in1->SetBaseValInternal(DOMString(value.value_or(DOMStringView {})));
    }
    else if (name == SVGNames::DxAttr())
    {
      _dx->SetBaseValInternal(svg::NumberFromAttribute(value, 0));
    }
    else if (name == SVGNames::DyAttr())
    {
      _dy->SetBaseValInternal(svg::NumberFromAttribute(value, 0));
    }
    SVGFilterPrimitiveStandardAttributes::AttributeChanged(name, oldValue, value);
  }

  void SVGFEOffsetElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (attributeName == SVGNames::InAttr())
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }
    if (attributeName == SVGNames::DxAttr() || attributeName == SVGNames::DyAttr())
    {
      InstanceInvalidationGuard guard(*this);
      PrimitiveAttributeChanged(attributeName);
      return;
    }
    SVGFilterPrimitiveStandardAttributes::SVGAttributeChanged(attributeName);
  }

  bool SVGFEOffsetElement::IsIdentity() const noexcept
  {
    return !Dx() && !Dy();
  }

  IntOutsets SVGFEOffsetElement::Outsets(const RectF &targetBoundingBox,
                                         SVGUnitTypes::SVGUnitType primitiveUnits) const noexcept
  {
    return OffsetOutsets(ResolvedPrimitiveSize({Dx(), Dy()}, targetBoundingBox, primitiveUnits));
  }

  Maybe<FilterPrimitive::Effect>
    SVGFEOffsetElement::CreateFilterPrimitive(const GraphicsContext &) const noexcept
  {
    return FilterPrimitive::Offset {{Dx(), Dy()}};
  }
}
