#include "Krystal.Web/SVG/Elements/SVGFETurbulenceElement.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGFETurbulenceElement::SVGFETurbulenceElement(Document &document) noexcept
      : SVGFilterPrimitiveStandardAttributes(document, CreateUnique<PropertyRegistry>(*this),
                                             svg::ElementInterface::FETurbulence),
        _baseFrequencyX(SVGAnimatedNumber::Create(this)), _baseFrequencyY(SVGAnimatedNumber::Create(this)),
        _numOctaves(SVGAnimatedInteger::Create(this, 1)), _seed(SVGAnimatedNumber::Create(this)),
        _stitchTiles(SVGAnimatedEnumeration::Create(this, StitchType::NoStitch)),
        _type(SVGAnimatedEnumeration::Create(this, TurbulenceType::Turbulence))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGFETurbulenceElement::_baseFrequencyX,
                                         &SVGFETurbulenceElement::_baseFrequencyY>(
        SVGNames::BaseFrequencyAttr());
      PropertyRegistry::RegisterProperty<&SVGFETurbulenceElement::_numOctaves>(SVGNames::NumOctavesAttr());
      PropertyRegistry::RegisterProperty<&SVGFETurbulenceElement::_seed>(SVGNames::SeedAttr());
      PropertyRegistry::RegisterProperty<StitchType, &SVGFETurbulenceElement::_stitchTiles>(
        SVGNames::StitchTilesAttr());
      PropertyRegistry::RegisterProperty<TurbulenceType, &SVGFETurbulenceElement::_type>(
        SVGNames::TypeAttr());
    }
  }

  void SVGFETurbulenceElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                                Maybe<DOMStringView> value) noexcept
  {
    // An absent or invalid value is the attribute's initial value.
    if (name == SVGNames::BaseFrequencyAttr())
    {
      auto [x, y] = svg::NumberOptionalNumberFromAttribute(value, 0);
      _baseFrequencyX->SetBaseValInternal(x);
      _baseFrequencyY->SetBaseValInternal(y);
    }
    else if (name == SVGNames::NumOctavesAttr())
    {
      _numOctaves->SetBaseValInternal(svg::IntegerFromAttribute(value, 1));
    }
    else if (name == SVGNames::SeedAttr())
    {
      _seed->SetBaseValInternal(svg::NumberFromAttribute(value, 0));
    }
    else if (name == SVGNames::StitchTilesAttr())
    {
      _stitchTiles->SetBaseValInternal(svg::EnumerationFromAttribute(*this, value, StitchType::NoStitch));
    }
    else if (name == SVGNames::TypeAttr())
    {
      _type->SetBaseValInternal(svg::EnumerationFromAttribute(*this, value, TurbulenceType::Turbulence));
    }
    SVGFilterPrimitiveStandardAttributes::AttributeChanged(name, oldValue, value);
  }

  void SVGFETurbulenceElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName))
    {
      InstanceInvalidationGuard guard(*this);
      PrimitiveAttributeChanged(attributeName);
      return;
    }
    SVGFilterPrimitiveStandardAttributes::SVGAttributeChanged(attributeName);
  }

  FilterPrimitive::Effect SVGFETurbulenceElement::CreateFilterPrimitive() const noexcept
  {
    // Negative values are unsupported, so are as if they weren't given.
    // @see https://drafts.csswg.org/filter-effects-1/#element-attrdef-feturbulence-basefrequency
    auto frequency = SizeF(BaseFrequencyX(), BaseFrequencyY());
    if (frequency.Width() < 0 || frequency.Height() < 0)
    {
      frequency = {};
    }
    return FilterPrimitive::Turbulence {.Type = GetType(),
                                        .BaseFrequency = frequency,
                                        .Octaves = NumOctaves() < 0 ? 1 : NumOctaves(),
                                        .Seed = Seed(),
                                        .StitchTiles = StitchTiles() == StitchType::Stitch};
  }
}
