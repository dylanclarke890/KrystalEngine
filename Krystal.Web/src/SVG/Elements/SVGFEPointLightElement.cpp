#include "Krystal.Web/SVG/Elements/SVGFEPointLightElement.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGFEPointLightElement::SVGFEPointLightElement(Document &document) noexcept
      : svg::LightSourceElement(document, CreateUnique<PropertyRegistry>(*this),
                                svg::ElementInterface::FEPointLight),
        _x(SVGAnimatedNumber::Create(this)), _y(SVGAnimatedNumber::Create(this)),
        _z(SVGAnimatedNumber::Create(this))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGFEPointLightElement::_x>(SVGNames::XAttr());
      PropertyRegistry::RegisterProperty<&SVGFEPointLightElement::_y>(SVGNames::YAttr());
      PropertyRegistry::RegisterProperty<&SVGFEPointLightElement::_z>(SVGNames::ZAttr());
    }
  }

  FilterLightSource SVGFEPointLightElement::Light() const noexcept
  {
    return PointLight {{X(), Y(), Z()}};
  }

  void SVGFEPointLightElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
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
    svg::LightSourceElement::AttributeChanged(name, oldValue, value);
  }

  void SVGFEPointLightElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName))
    {
      LightAttributeChanged(attributeName);
      return;
    }
    svg::LightSourceElement::SVGAttributeChanged(attributeName);
  }
}
