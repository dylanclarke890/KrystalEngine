#include "Krystal.Web/SVG/Elements/SVGFEColorMatrixElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGFEColorMatrixElement::SVGFEColorMatrixElement(Document &document) noexcept
      : SVGFilterPrimitiveStandardAttributes(document, CreateUnique<PropertyRegistry>(*this),
                                             svg::ElementInterface::FEColorMatrix),
        _in1(SVGAnimatedString::Create(this)),
        _type(SVGAnimatedEnumeration::Create(this, ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX)),
        _values(SVGAnimatedNumberList::Create(this))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGFEColorMatrixElement::_in1>(SVGNames::InAttr());
      PropertyRegistry::RegisterProperty<ColorMatrixType, &SVGFEColorMatrixElement::_type>(
        SVGNames::TypeAttr());
      PropertyRegistry::RegisterProperty<&SVGFEColorMatrixElement::_values>(SVGNames::ValuesAttr());
    }
  }

  bool SVGFEColorMatrixElement::HasWrongNumberOfValues() const noexcept
  {
    auto count = _values->CurrentValue().Length();
    switch (GetType())
    {
      case ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX:    return count != 20;
      case ColorMatrixType::FECOLORMATRIX_TYPE_SATURATE:
      case ColorMatrixType::FECOLORMATRIX_TYPE_HUEROTATE: return count != 1;
      default:                                            return false;
    }
  }

  void SVGFEColorMatrixElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                                 Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});
    if (name == SVGNames::InAttr())
    {
      _in1->SetBaseValInternal(DOMString(string));
    }
    else if (name == SVGNames::TypeAttr())
    {
      _type->SetBaseValInternal(
        svg::EnumerationFromAttribute(*this, value, ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX));
    }
    else if (name == SVGNames::ValuesAttr())
    {
      _values->BaseVal()->Parse(string);
    }
    SVGFilterPrimitiveStandardAttributes::AttributeChanged(name, oldValue, value);
  }

  void SVGFEColorMatrixElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (attributeName == SVGNames::InAttr())
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }
    if (attributeName == SVGNames::TypeAttr() || attributeName == SVGNames::ValuesAttr())
    {
      InstanceInvalidationGuard guard(*this);
      PrimitiveAttributeChanged(attributeName);
      return;
    }
    SVGFilterPrimitiveStandardAttributes::SVGAttributeChanged(attributeName);
  }

  Maybe<FilterPrimitive::Effect>
    SVGFEColorMatrixElement::CreateFilterPrimitive(const GraphicsContext &) const noexcept
  {
    // Without values, each type's default leaves the input as it is; with the wrong number of them, the
    // primitive is in error (the spec leaves this open: w3c/fxtf-drafts#237).
    if (HasAttribute(SVGNames::ValuesAttr().LocalName()))
    {
      if (HasWrongNumberOfValues())
      {
        return null;
      }
      return FilterPrimitive::ColourMatrix {GetType(), Values()};
    }
    List<float> values;
    switch (GetType())
    {
      case ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX:
      {
        values = {1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0};
        break;
      }
      case ColorMatrixType::FECOLORMATRIX_TYPE_SATURATE:  values = {1}; break;
      case ColorMatrixType::FECOLORMATRIX_TYPE_HUEROTATE: values = {0}; break;
      default:                                            break;
    }
    return FilterPrimitive::ColourMatrix {GetType(), krys::move(values)};
  }
}
