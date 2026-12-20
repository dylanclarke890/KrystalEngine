#include "Krystal.Web/SVG/Elements/SVGFilterElement.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceFilter.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGFilterElement::SVGFilterElement(Document &document) noexcept
      : SVGElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::Filter),
        _filterUnits(SVGAnimatedEnumeration::Create(this, SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX)),
        _primitiveUnits(SVGAnimatedEnumeration::Create(this, SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE)),
        _x(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal, u8"-10%")),
        _y(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical, u8"-10%")),
        _width(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal, u8"120%")),
        _height(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical, u8"120%"))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<SVGUnitTypes::SVGUnitType, &SVGFilterElement::_filterUnits>(
        SVGNames::FilterUnitsAttr());
      PropertyRegistry::RegisterProperty<SVGUnitTypes::SVGUnitType, &SVGFilterElement::_primitiveUnits>(
        SVGNames::PrimitiveUnitsAttr());
      PropertyRegistry::RegisterProperty<&SVGFilterElement::_x>(SVGNames::XAttr());
      PropertyRegistry::RegisterProperty<&SVGFilterElement::_y>(SVGNames::YAttr());
      PropertyRegistry::RegisterProperty<&SVGFilterElement::_width>(SVGNames::WidthAttr());
      PropertyRegistry::RegisterProperty<&SVGFilterElement::_height>(SVGNames::HeightAttr());
    }
  }

  void SVGFilterElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                          Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});
    if (name == SVGNames::FilterUnitsAttr())
    {
      _filterUnits->SetBaseValInternal(
        svg::EnumerationFromAttribute(*this, value, SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX));
    }
    else if (name == SVGNames::PrimitiveUnitsAttr())
    {
      _primitiveUnits->SetBaseValInternal(
        svg::EnumerationFromAttribute(*this, value, SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE));
    }
    else if (name == SVGNames::XAttr())
    {
      _x->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string,
                                                        svg::NegativeLengths::Allow, u8"-10%"));
    }
    else if (name == SVGNames::YAttr())
    {
      _y->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string,
                                                        svg::NegativeLengths::Allow, u8"-10%"));
    }
    else if (name == SVGNames::WidthAttr())
    {
      _width->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string,
                                                            svg::NegativeLengths::Allow, u8"120%"));
    }
    else if (name == SVGNames::HeightAttr())
    {
      _height->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string,
                                                             svg::NegativeLengths::Allow, u8"120%"));
    }
    SVGElement::AttributeChanged(name, oldValue, value);
  }

  void SVGFilterElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName))
    {
      InstanceInvalidationGuard guard(*this);
      if (PropertyRegistry::IsAnimatedLengthAttribute(attributeName))
      {
        UpdateRelativeLengthsInformation();
      }
      UpdateSVGRendererForElementChange();
      return;
    }
    SVGElement::SVGAttributeChanged(attributeName);
  }

  void SVGFilterElement::OnChildrenChanged() noexcept
  {
    SVGElement::OnChildrenChanged();
    if (IsFinishedParsingChildren())
    {
      UpdateSVGRendererForElementChange();
    }
  }

  RenderPtr<RenderElement> SVGFilterElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<LegacyRenderSVGResourceFilter>(*this, krys::move(style));
  }

  bool SVGFilterElement::ChildShouldCreateRenderer(const Node &child) const noexcept
  {
    // The filter primitives, their transfer functions and merge nodes, and the light sources.
    auto *childElement = DynamicDowncast<SVGElement>(child);
    if (!childElement)
    {
      return false;
    }
    switch (childElement->Interface())
    {
      case svg::ElementInterface::FEBlend:
      case svg::ElementInterface::FEColorMatrix:
      case svg::ElementInterface::FEComponentTransfer:
      case svg::ElementInterface::FEComposite:
      case svg::ElementInterface::FEConvolveMatrix:
      case svg::ElementInterface::FEDiffuseLighting:
      case svg::ElementInterface::FEDisplacementMap:
      case svg::ElementInterface::FEDistantLight:
      case svg::ElementInterface::FEDropShadow:
      case svg::ElementInterface::FEFlood:
      case svg::ElementInterface::FEFuncA:
      case svg::ElementInterface::FEFuncB:
      case svg::ElementInterface::FEFuncG:
      case svg::ElementInterface::FEFuncR:
      case svg::ElementInterface::FEGaussianBlur:
      case svg::ElementInterface::FEImage:
      case svg::ElementInterface::FEMerge:
      case svg::ElementInterface::FEMergeNode:
      case svg::ElementInterface::FEMorphology:
      case svg::ElementInterface::FEOffset:
      case svg::ElementInterface::FEPointLight:
      case svg::ElementInterface::FESpecularLighting:
      case svg::ElementInterface::FESpotLight:
      case svg::ElementInterface::FETile:
      case svg::ElementInterface::FETurbulence:        return true;
      default:                                         return false;
    }
  }
}
