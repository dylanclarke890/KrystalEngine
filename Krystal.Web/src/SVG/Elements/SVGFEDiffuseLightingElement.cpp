#include "Krystal.Web/SVG/Elements/SVGFEDiffuseLightingElement.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "Krystal.Web/SVG/LightSourceElement.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGFEDiffuseLightingElement::SVGFEDiffuseLightingElement(Document &document) noexcept
      : SVGFilterPrimitiveStandardAttributes(document, CreateUnique<PropertyRegistry>(*this),
                                             svg::ElementInterface::FEDiffuseLighting),
        _in1(SVGAnimatedString::Create(this)), _surfaceScale(SVGAnimatedNumber::Create(this, 1)),
        _diffuseConstant(SVGAnimatedNumber::Create(this, 1)),
        _kernelUnitLengthX(SVGAnimatedNumber::Create(this)),
        _kernelUnitLengthY(SVGAnimatedNumber::Create(this))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGFEDiffuseLightingElement::_in1>(SVGNames::InAttr());
      PropertyRegistry::RegisterProperty<&SVGFEDiffuseLightingElement::_surfaceScale>(
        SVGNames::SurfaceScaleAttr());
      PropertyRegistry::RegisterProperty<&SVGFEDiffuseLightingElement::_diffuseConstant>(
        SVGNames::DiffuseConstantAttr());
      PropertyRegistry::RegisterProperty<&SVGFEDiffuseLightingElement::_kernelUnitLengthX,
                                         &SVGFEDiffuseLightingElement::_kernelUnitLengthY>(
        SVGNames::KernelUnitLengthAttr());
    }
  }

  void SVGFEDiffuseLightingElement::LightElementAttributeChanged(const svg::LightSourceElement &light,
                                                                 const QualifiedName &attributeName) noexcept
  {
    if (svg::LightSourceElement::FindLightElement(*this) == &light)
    {
      PrimitiveAttributeChanged(attributeName);
    }
  }

  void SVGFEDiffuseLightingElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                                     Maybe<DOMStringView> value) noexcept
  {
    // An absent or invalid value is the attribute's initial value.
    if (name == SVGNames::InAttr())
    {
      _in1->SetBaseValInternal(DOMString(value.value_or(DOMStringView {})));
    }
    else if (name == SVGNames::SurfaceScaleAttr())
    {
      _surfaceScale->SetBaseValInternal(svg::NumberFromAttribute(value, 1));
    }
    else if (name == SVGNames::DiffuseConstantAttr())
    {
      _diffuseConstant->SetBaseValInternal(svg::NumberFromAttribute(value, 1));
    }
    else if (name == SVGNames::KernelUnitLengthAttr())
    {
      auto [x, y] = svg::NumberOptionalNumberFromAttribute(value, 0);
      _kernelUnitLengthX->SetBaseValInternal(x);
      _kernelUnitLengthY->SetBaseValInternal(y);
    }
    SVGFilterPrimitiveStandardAttributes::AttributeChanged(name, oldValue, value);
  }

  void SVGFEDiffuseLightingElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (attributeName == SVGNames::InAttr())
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }
    if (attributeName == SVGNames::SurfaceScaleAttr() || attributeName == SVGNames::DiffuseConstantAttr()
        || attributeName == SVGNames::KernelUnitLengthAttr())
    {
      InstanceInvalidationGuard guard(*this);
      PrimitiveAttributeChanged(attributeName);
      return;
    }
    SVGFilterPrimitiveStandardAttributes::SVGAttributeChanged(attributeName);
  }

  Maybe<FilterPrimitive::Effect>
    SVGFEDiffuseLightingElement::CreateFilterPrimitive(const GraphicsContext &) const noexcept
  {
    auto *light = svg::LightSourceElement::FindLightElement(*this);
    auto *renderer = Renderer();
    if (!light || !renderer)
    {
      return null;
    }
    const auto &style = renderer->Style();
    return FilterPrimitive::Lighting {.Specular = false,
                                      .LightingColour =
                                        style.ColorResolvingCurrentColor(style.LightingColor()),
                                      .SurfaceScale = SurfaceScale(),
                                      .DiffuseConstant = DiffuseConstant(),
                                      .KernelUnitLength = {KernelUnitLengthX(), KernelUnitLengthY()},
                                      .Light = light->Light()};
  }
}
