#include "Krystal.Web/SVG/Elements/SVGFEGaussianBlurElement.hpp"
#include "Krystal.Web/Graphics/Filters/FilterOutsets.hpp"
#include "Krystal.Web/HTML/Attributes/ReflectAttribute.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGFEGaussianBlurElement::SVGFEGaussianBlurElement(Document &document) noexcept
      : SVGFilterPrimitiveStandardAttributes(document, CreateUnique<PropertyRegistry>(*this),
                                             svg::ElementInterface::FEGaussianBlur),
        _in1(SVGAnimatedString::Create(this)), _stdDeviationX(SVGAnimatedNumber::Create(this)),
        _stdDeviationY(SVGAnimatedNumber::Create(this)),
        _edgeMode(SVGAnimatedEnumeration::Create(this, EdgeModeType::None))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGFEGaussianBlurElement::_in1>(SVGNames::InAttr());
      PropertyRegistry::RegisterProperty<&SVGFEGaussianBlurElement::_stdDeviationX,
                                         &SVGFEGaussianBlurElement::_stdDeviationY>(
        SVGNames::StdDeviationAttr());
      PropertyRegistry::RegisterProperty<EdgeModeType, &SVGFEGaussianBlurElement::_edgeMode>(
        SVGNames::EdgeModeAttr());
    }
  }

#pragma region SVGFEGaussianBlurElement

  void SVGFEGaussianBlurElement::SetStdDeviation(float stdDeviationX, float stdDeviationY) noexcept
  {
    // Sets the values for attribute stdDeviation.
    html::Reflect<DOMString>(*this, u8"stdDeviation",
                             svg::NumberOptionalNumberToString(stdDeviationX, stdDeviationY));
  }

#pragma endregion

  void SVGFEGaussianBlurElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                                  Maybe<DOMStringView> value) noexcept
  {
    // An absent or invalid value is the attribute's initial value.
    if (name == SVGNames::InAttr())
    {
      _in1->SetBaseValInternal(DOMString(value.value_or(DOMStringView {})));
    }
    else if (name == SVGNames::StdDeviationAttr())
    {
      auto [x, y] = svg::NumberOptionalNumberFromAttribute(value, 0);
      _stdDeviationX->SetBaseValInternal(x);
      _stdDeviationY->SetBaseValInternal(y);
    }
    else if (name == SVGNames::EdgeModeAttr())
    {
      _edgeMode->SetBaseValInternal(svg::EnumerationFromAttribute(*this, value, EdgeModeType::None));
    }
    SVGFilterPrimitiveStandardAttributes::AttributeChanged(name, oldValue, value);
  }

  void SVGFEGaussianBlurElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (attributeName == SVGNames::InAttr())
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }
    if (attributeName == SVGNames::StdDeviationAttr() || attributeName == SVGNames::EdgeModeAttr())
    {
      InstanceInvalidationGuard guard(*this);
      // A negative deviation puts the primitive in error, which a rebuild picks up.
      if (StdDeviationX() < 0 || StdDeviationY() < 0)
      {
        MarkFilterEffectForRebuild();
      }
      else
      {
        PrimitiveAttributeChanged(attributeName);
      }
      return;
    }
    SVGFilterPrimitiveStandardAttributes::SVGAttributeChanged(attributeName);
  }

  bool SVGFEGaussianBlurElement::IsIdentity() const noexcept
  {
    return !StdDeviationX() && !StdDeviationY();
  }

  IntOutsets SVGFEGaussianBlurElement::Outsets(const RectF &targetBoundingBox,
                                               SVGUnitTypes::SVGUnitType primitiveUnits) const noexcept
  {
    return BlurOutsets(
      ResolvedPrimitiveSize({StdDeviationX(), StdDeviationY()}, targetBoundingBox, primitiveUnits));
  }

  FilterPrimitive::Effect SVGFEGaussianBlurElement::CreateFilterPrimitive() const noexcept
  {
    // A negative deviation doesn't blur.
    // @see https://drafts.csswg.org/filter-effects-1/#element-attrdef-fegaussianblur-stddeviation
    return FilterPrimitive::GaussianBlur {{std::max(0.f, StdDeviationX()), std::max(0.f, StdDeviationY())},
                                          EdgeMode()};
  }
}
