#include "Krystal.Web/SVG/Elements/SVGFESpotLightElement.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGFESpotLightElement::SVGFESpotLightElement(Document &document) noexcept
      : svg::LightSourceElement(document, CreateUnique<PropertyRegistry>(*this),
                                svg::ElementInterface::FESpotLight),
        _x(SVGAnimatedNumber::Create(this)), _y(SVGAnimatedNumber::Create(this)),
        _z(SVGAnimatedNumber::Create(this)), _pointsAtX(SVGAnimatedNumber::Create(this)),
        _pointsAtY(SVGAnimatedNumber::Create(this)), _pointsAtZ(SVGAnimatedNumber::Create(this)),
        _specularExponent(SVGAnimatedNumber::Create(this, 1)),
        _limitingConeAngle(SVGAnimatedNumber::Create(this))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGFESpotLightElement::_x>(SVGNames::XAttr());
      PropertyRegistry::RegisterProperty<&SVGFESpotLightElement::_y>(SVGNames::YAttr());
      PropertyRegistry::RegisterProperty<&SVGFESpotLightElement::_z>(SVGNames::ZAttr());
      PropertyRegistry::RegisterProperty<&SVGFESpotLightElement::_pointsAtX>(SVGNames::PointsAtXAttr());
      PropertyRegistry::RegisterProperty<&SVGFESpotLightElement::_pointsAtY>(SVGNames::PointsAtYAttr());
      PropertyRegistry::RegisterProperty<&SVGFESpotLightElement::_pointsAtZ>(SVGNames::PointsAtZAttr());
      PropertyRegistry::RegisterProperty<&SVGFESpotLightElement::_specularExponent>(
        SVGNames::SpecularExponentAttr());
      PropertyRegistry::RegisterProperty<&SVGFESpotLightElement::_limitingConeAngle>(
        SVGNames::LimitingConeAngleAttr());
    }
  }

  FilterLightSource SVGFESpotLightElement::Light() const noexcept
  {
    // A cone angle of 0 is no cone, as in Chrome; the spec has no cone only when the attribute is absent.
    return SpotLight {
      {X(), Y(), Z()}, {PointsAtX(), PointsAtY(), PointsAtZ()}, SpecularExponent(), LimitingConeAngle()};
  }

  void SVGFESpotLightElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                               Maybe<DOMStringView> value) noexcept
  {
    // An absent or invalid value is the attribute's initial value.
    if (name == SVGNames::XAttr())
    {
      _x->SetBaseValInternal(svg::NumberFromAttribute(value, 0));
    }
    else if (name == SVGNames::YAttr())
    {
      _y->SetBaseValInternal(svg::NumberFromAttribute(value, 0));
    }
    else if (name == SVGNames::ZAttr())
    {
      _z->SetBaseValInternal(svg::NumberFromAttribute(value, 0));
    }
    else if (name == SVGNames::PointsAtXAttr())
    {
      _pointsAtX->SetBaseValInternal(svg::NumberFromAttribute(value, 0));
    }
    else if (name == SVGNames::PointsAtYAttr())
    {
      _pointsAtY->SetBaseValInternal(svg::NumberFromAttribute(value, 0));
    }
    else if (name == SVGNames::PointsAtZAttr())
    {
      _pointsAtZ->SetBaseValInternal(svg::NumberFromAttribute(value, 0));
    }
    else if (name == SVGNames::SpecularExponentAttr())
    {
      _specularExponent->SetBaseValInternal(svg::NumberFromAttribute(value, 1));
    }
    else if (name == SVGNames::LimitingConeAngleAttr())
    {
      _limitingConeAngle->SetBaseValInternal(svg::NumberFromAttribute(value, 0));
    }
    svg::LightSourceElement::AttributeChanged(name, oldValue, value);
  }

  void SVGFESpotLightElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName))
    {
      LightAttributeChanged(attributeName);
      return;
    }
    svg::LightSourceElement::SVGAttributeChanged(attributeName);
  }
}
