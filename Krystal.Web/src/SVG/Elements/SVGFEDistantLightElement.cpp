#include "Krystal.Web/SVG/Elements/SVGFEDistantLightElement.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGFEDistantLightElement::SVGFEDistantLightElement(Document &document) noexcept
      : svg::LightSourceElement(document, CreateUnique<PropertyRegistry>(*this),
                                svg::ElementInterface::FEDistantLight),
        _azimuth(SVGAnimatedNumber::Create(this)), _elevation(SVGAnimatedNumber::Create(this))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGFEDistantLightElement::_azimuth>(SVGNames::AzimuthAttr());
      PropertyRegistry::RegisterProperty<&SVGFEDistantLightElement::_elevation>(SVGNames::ElevationAttr());
    }
  }

  FilterLightSource SVGFEDistantLightElement::Light() const noexcept
  {
    return DistantLight {Azimuth(), Elevation()};
  }

  void SVGFEDistantLightElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                                  Maybe<DOMStringView> value) noexcept
  {
    // An absent or invalid value is the attribute's initial value.
    if (name == SVGNames::AzimuthAttr())
    {
      _azimuth->SetBaseValInternal(svg::NumberFromAttribute(value, 0));
    }
    else if (name == SVGNames::ElevationAttr())
    {
      _elevation->SetBaseValInternal(svg::NumberFromAttribute(value, 0));
    }
    svg::LightSourceElement::AttributeChanged(name, oldValue, value);
  }

  void SVGFEDistantLightElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName))
    {
      LightAttributeChanged(attributeName);
      return;
    }
    svg::LightSourceElement::SVGAttributeChanged(attributeName);
  }
}
