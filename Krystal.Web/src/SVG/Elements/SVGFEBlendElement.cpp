#include "Krystal.Web/SVG/Elements/SVGFEBlendElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGFEBlendElement::SVGFEBlendElement(Document &document) noexcept
      : SVGFilterPrimitiveStandardAttributes(document, CreateUnique<PropertyRegistry>(*this),
                                             svg::ElementInterface::FEBlend),
        _in1(SVGAnimatedString::Create(this)), _in2(SVGAnimatedString::Create(this)),
        _mode(SVGAnimatedEnumeration::Create(this, BlendMode::Normal))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGFEBlendElement::_in1>(SVGNames::InAttr());
      PropertyRegistry::RegisterProperty<&SVGFEBlendElement::_in2>(SVGNames::In2Attr());
      PropertyRegistry::RegisterProperty<BlendMode, &SVGFEBlendElement::_mode>(SVGNames::ModeAttr());
    }
  }

  void SVGFEBlendElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                           Maybe<DOMStringView> value) noexcept
  {
    if (name == SVGNames::InAttr())
    {
      _in1->SetBaseValInternal(DOMString(value.value_or(DOMStringView {})));
    }
    else if (name == SVGNames::In2Attr())
    {
      _in2->SetBaseValInternal(DOMString(value.value_or(DOMStringView {})));
    }
    else if (name == SVGNames::ModeAttr())
    {
      _mode->SetBaseValInternal(svg::EnumerationFromAttribute(*this, value, BlendMode::Normal));
    }
    SVGFilterPrimitiveStandardAttributes::AttributeChanged(name, oldValue, value);
  }

  void SVGFEBlendElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (attributeName == SVGNames::ModeAttr())
    {
      InstanceInvalidationGuard guard(*this);
      PrimitiveAttributeChanged(attributeName);
      return;
    }
    if (attributeName == SVGNames::InAttr() || attributeName == SVGNames::In2Attr())
    {
      // The inputs change the filter's graph, not only this primitive.
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }
    SVGFilterPrimitiveStandardAttributes::SVGAttributeChanged(attributeName);
  }

  Maybe<FilterPrimitive::Effect>
    SVGFEBlendElement::CreateFilterPrimitive(const GraphicsContext &) const noexcept
  {
    return FilterPrimitive::Blend {Mode()};
  }
}
