#include "Krystal.Web/SVG/Elements/SVGFEDropShadowElement.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Graphics/Filters/FilterOutsets.hpp"
#include "Krystal.Web/HTML/Attributes/ReflectAttribute.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGFEDropShadowElement::SVGFEDropShadowElement(Document &document) noexcept
      : SVGFilterPrimitiveStandardAttributes(document, CreateUnique<PropertyRegistry>(*this),
                                             svg::ElementInterface::FEDropShadow),
        _in1(SVGAnimatedString::Create(this)), _dx(SVGAnimatedNumber::Create(this, 2)),
        _dy(SVGAnimatedNumber::Create(this, 2)), _stdDeviationX(SVGAnimatedNumber::Create(this, 2)),
        _stdDeviationY(SVGAnimatedNumber::Create(this, 2))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGFEDropShadowElement::_in1>(SVGNames::InAttr());
      PropertyRegistry::RegisterProperty<&SVGFEDropShadowElement::_dx>(SVGNames::DxAttr());
      PropertyRegistry::RegisterProperty<&SVGFEDropShadowElement::_dy>(SVGNames::DyAttr());
      PropertyRegistry::RegisterProperty<&SVGFEDropShadowElement::_stdDeviationX,
                                         &SVGFEDropShadowElement::_stdDeviationY>(
        SVGNames::StdDeviationAttr());
    }
  }

#pragma region SVGFEDropShadowElement

  void SVGFEDropShadowElement::SetStdDeviation(float stdDeviationX, float stdDeviationY) noexcept
  {
    // Sets the values for attribute stdDeviation.
    html::Reflect<DOMString>(*this, u8"stdDeviation",
                             svg::NumberOptionalNumberToString(stdDeviationX, stdDeviationY));
  }

#pragma endregion

  void SVGFEDropShadowElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                                Maybe<DOMStringView> value) noexcept
  {
    // An absent or invalid value is the attribute's initial value.
    if (name == SVGNames::InAttr())
    {
      _in1->SetBaseValInternal(DOMString(value.value_or(DOMStringView {})));
    }
    else if (name == SVGNames::DxAttr())
    {
      _dx->SetBaseValInternal(svg::NumberFromAttribute(value, 2));
    }
    else if (name == SVGNames::DyAttr())
    {
      _dy->SetBaseValInternal(svg::NumberFromAttribute(value, 2));
    }
    else if (name == SVGNames::StdDeviationAttr())
    {
      auto [x, y] = svg::NumberOptionalNumberFromAttribute(value, 2);
      _stdDeviationX->SetBaseValInternal(x);
      _stdDeviationY->SetBaseValInternal(y);
    }
    SVGFilterPrimitiveStandardAttributes::AttributeChanged(name, oldValue, value);
  }

  void SVGFEDropShadowElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (attributeName == SVGNames::InAttr())
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }
    if (attributeName == SVGNames::DxAttr() || attributeName == SVGNames::DyAttr()
        || attributeName == SVGNames::StdDeviationAttr())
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

  bool SVGFEDropShadowElement::IsIdentity() const noexcept
  {
    return !StdDeviationX() && !StdDeviationY() && !Dx() && !Dy();
  }

  IntOutsets SVGFEDropShadowElement::Outsets(const RectF &targetBoundingBox,
                                             SVGUnitTypes::SVGUnitType primitiveUnits) const noexcept
  {
    auto offset = ResolvedPrimitiveSize({Dx(), Dy()}, targetBoundingBox, primitiveUnits);
    auto deviation =
      ResolvedPrimitiveSize({StdDeviationX(), StdDeviationY()}, targetBoundingBox, primitiveUnits);
    return DropShadowOutsets(offset, deviation);
  }

  Maybe<FilterPrimitive::Effect>
    SVGFEDropShadowElement::CreateFilterPrimitive(const GraphicsContext &) const noexcept
  {
    // A negative deviation is an error, as in Chrome.
    auto *renderer = Renderer();
    if (!renderer || StdDeviationX() < 0 || StdDeviationY() < 0)
    {
      return null;
    }
    const auto &style = renderer->Style();
    return FilterPrimitive::DropShadow {.StandardDeviation = {StdDeviationX(), StdDeviationY()},
                                        .Offset = {Dx(), Dy()},
                                        .ShadowColour = style.ColorResolvingCurrentColor(style.FloodColor()),
                                        .ShadowOpacity = style.FloodOpacity().Value.Value};
  }
}
