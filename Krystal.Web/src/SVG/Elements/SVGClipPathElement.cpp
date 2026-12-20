#include "Krystal.Web/SVG/Elements/SVGClipPathElement.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceClipper.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGClipPathElement::SVGClipPathElement(Document &document) noexcept
      : SVGGraphicsElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::ClipPath),
        _clipPathUnits(SVGAnimatedEnumeration::Create(this, SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<SVGUnitTypes::SVGUnitType, &SVGClipPathElement::_clipPathUnits>(
        SVGNames::ClipPathUnitsAttr());
    }
  }

  void SVGClipPathElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                            Maybe<DOMStringView> value) noexcept
  {
    if (name == SVGNames::ClipPathUnitsAttr())
    {
      // An absent or invalid value is the initial value, userSpaceOnUse.
      auto units =
        svg::PropertyTraits<SVGUnitTypes::SVGUnitType>::FromString(*this, value.value_or(DOMStringView {}));
      _clipPathUnits->SetBaseValInternal(
        units == SVGUnitTypes::SVG_UNIT_TYPE_UNKNOWN ? SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE : units);
    }
    SVGGraphicsElement::AttributeChanged(name, oldValue, value);
  }

  void SVGClipPathElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName))
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }
    SVGGraphicsElement::SVGAttributeChanged(attributeName);
  }

  void SVGClipPathElement::OnChildrenChanged() noexcept
  {
    SVGGraphicsElement::OnChildrenChanged();
    if (IsFinishedParsingChildren())
    {
      UpdateSVGRendererForElementChange();
    }
  }

  RenderPtr<RenderElement> SVGClipPathElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<LegacyRenderSVGResourceClipper>(*this, krys::move(style));
  }
}
