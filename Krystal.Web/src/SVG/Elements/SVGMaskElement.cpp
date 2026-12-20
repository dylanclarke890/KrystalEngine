#include "Krystal.Web/SVG/Elements/SVGMaskElement.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceMasker.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGMaskElement::SVGMaskElement(Document &document) noexcept
      : SVGElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::Mask),
        SVGTests(this),
        _maskUnits(SVGAnimatedEnumeration::Create(this, SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX)),
        _maskContentUnits(SVGAnimatedEnumeration::Create(this, SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE)),
        _x(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal, u8"-10%")),
        _y(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical, u8"-10%")),
        _width(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal, u8"120%")),
        _height(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical, u8"120%"))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<SVGUnitTypes::SVGUnitType, &SVGMaskElement::_maskUnits>(
        SVGNames::MaskUnitsAttr());
      PropertyRegistry::RegisterProperty<SVGUnitTypes::SVGUnitType, &SVGMaskElement::_maskContentUnits>(
        SVGNames::MaskContentUnitsAttr());
      PropertyRegistry::RegisterProperty<&SVGMaskElement::_x>(SVGNames::XAttr());
      PropertyRegistry::RegisterProperty<&SVGMaskElement::_y>(SVGNames::YAttr());
      PropertyRegistry::RegisterProperty<&SVGMaskElement::_width>(SVGNames::WidthAttr());
      PropertyRegistry::RegisterProperty<&SVGMaskElement::_height>(SVGNames::HeightAttr());
    }
  }

  void SVGMaskElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                        Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});
    if (name == SVGNames::MaskUnitsAttr())
    {
      // An absent or invalid value is the initial value, objectBoundingBox.
      auto units = svg::PropertyTraits<SVGUnitTypes::SVGUnitType>::FromString(*this, string);
      _maskUnits->SetBaseValInternal(
        units == SVGUnitTypes::SVG_UNIT_TYPE_UNKNOWN ? SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX : units);
    }
    else if (name == SVGNames::MaskContentUnitsAttr())
    {
      // An absent or invalid value is the initial value, userSpaceOnUse.
      auto units = svg::PropertyTraits<SVGUnitTypes::SVGUnitType>::FromString(*this, string);
      _maskContentUnits->SetBaseValInternal(
        units == SVGUnitTypes::SVG_UNIT_TYPE_UNKNOWN ? SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE : units);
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
      // A negative width or height disables the mask's content rather than being an error.
      _width->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string,
                                                            svg::NegativeLengths::Allow, u8"120%"));
    }
    else if (name == SVGNames::HeightAttr())
    {
      _height->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string,
                                                             svg::NegativeLengths::Allow, u8"120%"));
    }
    SVGTests::ParseAttribute(name, value);
    SVGElement::AttributeChanged(name, oldValue, value);
  }

  void SVGMaskElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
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

  void SVGMaskElement::OnChildrenChanged() noexcept
  {
    SVGElement::OnChildrenChanged();
    if (IsFinishedParsingChildren())
    {
      UpdateSVGRendererForElementChange();
    }
  }

  RenderPtr<RenderElement> SVGMaskElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<LegacyRenderSVGResourceMasker>(*this, krys::move(style));
  }
}
