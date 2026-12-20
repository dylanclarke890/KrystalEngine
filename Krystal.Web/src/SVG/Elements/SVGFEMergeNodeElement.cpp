#include "Krystal.Web/SVG/Elements/SVGFEMergeNodeElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGFEMergeNodeElement::SVGFEMergeNodeElement(Document &document) noexcept
      : SVGElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::FEMergeNode),
        _in1(SVGAnimatedString::Create(this))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGFEMergeNodeElement::_in1>(SVGNames::InAttr());
    }
  }

  void SVGFEMergeNodeElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                               Maybe<DOMStringView> value) noexcept
  {
    if (name == SVGNames::InAttr())
    {
      _in1->SetBaseValInternal(DOMString(value.value_or(DOMStringView {})));
    }
    SVGElement::AttributeChanged(name, oldValue, value);
  }

  void SVGFEMergeNodeElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (attributeName == SVGNames::InAttr())
    {
      InstanceInvalidationGuard guard(*this);
      SVGFilterPrimitiveStandardAttributes::InvalidateFilterPrimitiveParent(this);
      return;
    }
    SVGElement::SVGAttributeChanged(attributeName);
  }
}
