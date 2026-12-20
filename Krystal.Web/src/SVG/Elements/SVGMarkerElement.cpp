#include "Krystal.Web/SVG/Elements/SVGMarkerElement.hpp"
#include "Krystal.Web/HTML/Attributes/ReflectAttribute.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceMarker.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGAngle.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  namespace
  {
    // refX's and refY's keywords as the percentages they stand for; other values as they are.
    KRYS_NODISCARD DOMStringView MarkerReferenceKeywordAsPercentage(DOMStringView value, DOMStringView start,
                                                                    DOMStringView end) noexcept
    {
      if (value == start)
      {
        return u8"0%";
      }
      if (value == u8"center")
      {
        return u8"50%";
      }
      if (value == end)
      {
        return u8"100%";
      }
      return value;
    }
  }

  SVGMarkerElement::SVGMarkerElement(Document &document) noexcept
      : SVGElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::Marker),
        SVGFitToViewBox(this), _refX(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
        _refY(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical)),
        _markerUnits(SVGAnimatedEnumeration::Create(this, svg::MarkerUnits::StrokeWidth)),
        _markerWidth(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal, u8"3")),
        _markerHeight(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical, u8"3")),
        _orientType(svg::AnimatedOrientType::Create(this, svg::MarkerOrient::Angle)),
        _orientAngle(SVGAnimatedAngle::Create(this))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGMarkerElement::_refX>(SVGNames::RefXAttr());
      PropertyRegistry::RegisterProperty<&SVGMarkerElement::_refY>(SVGNames::RefYAttr());
      PropertyRegistry::RegisterProperty<svg::MarkerUnits, &SVGMarkerElement::_markerUnits>(
        SVGNames::MarkerUnitsAttr());
      PropertyRegistry::RegisterProperty<&SVGMarkerElement::_markerWidth>(SVGNames::MarkerWidthAttr());
      PropertyRegistry::RegisterProperty<&SVGMarkerElement::_markerHeight>(SVGNames::MarkerHeightAttr());
      PropertyRegistry::RegisterProperty<&SVGMarkerElement::_orientAngle, &SVGMarkerElement::_orientType>(
        SVGNames::OrientAttr());
    }
  }

#pragma region SVGMarkerElement

  DOMString SVGMarkerElement::Orient() const noexcept
  {
    return html::Reflect<DOMString>(*this, u8"orient").value_or(u8"");
  }

  void SVGMarkerElement::Orient(DOMString value) noexcept
  {
    html::Reflect<DOMString>(*this, u8"orient", krys::move(value));
  }

  void SVGMarkerElement::SetOrientToAuto() noexcept
  {
    // When setOrientToAuto() is called, the orient attribute is simply set to 'auto'.
    Orient(DOMString(u8"auto"));
  }

  void SVGMarkerElement::SetOrientToAngle(const SVGAngle &angle) noexcept
  {
    // When setOrientToAngle(angle) is called, the orient attribute is reserialized using angle as the value.
    Orient(angle.ValueAsString());
  }

#pragma endregion

  AffineTransform SVGMarkerElement::ViewBoxToViewTransform(float viewWidth, float viewHeight) const noexcept
  {
    return PreserveAspectRatio().ViewBoxTransform(ViewBox(), {viewWidth, viewHeight});
  }

  void SVGMarkerElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                          Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});
    if (name == SVGNames::RefXAttr())
    {
      _refX->SetBaseValInternal(svg::Length::FromAttribute(
        svg::LengthDirection::Horizontal, MarkerReferenceKeywordAsPercentage(string, u8"left", u8"right")));
    }
    else if (name == SVGNames::RefYAttr())
    {
      _refY->SetBaseValInternal(svg::Length::FromAttribute(
        svg::LengthDirection::Vertical, MarkerReferenceKeywordAsPercentage(string, u8"top", u8"bottom")));
    }
    else if (name == SVGNames::MarkerUnitsAttr())
    {
      // An absent or invalid value is the initial value, strokeWidth.
      auto units = svg::PropertyTraits<svg::MarkerUnits>::FromString(*this, string);
      _markerUnits->SetBaseValInternal(units == svg::MarkerUnits::Unknown ? svg::MarkerUnits::StrokeWidth
                                                                          : units);
    }
    else if (name == SVGNames::MarkerWidthAttr())
    {
      // A negative size is an error, as if it were absent.
      _markerWidth->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string,
                                                                  svg::NegativeLengths::Forbid, u8"3"));
    }
    else if (name == SVGNames::MarkerHeightAttr())
    {
      _markerHeight->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string,
                                                                   svg::NegativeLengths::Forbid, u8"3"));
    }
    else if (name == SVGNames::OrientAttr())
    {
      // An absent or invalid value is the initial value, an angle of 0.
      auto [angle, kind] =
        svg::PropertyTraits<std::pair<svg::Angle, svg::MarkerOrient>>::FromString(*this, string);
      _orientAngle->SetBaseValInternal(angle);
      _orientType->SetBaseValInternal(kind == svg::MarkerOrient::Unknown ? svg::MarkerOrient::Angle : kind);
    }
    SVGFitToViewBox::ParseAttribute(name, value);
    SVGElement::AttributeChanged(name, oldValue, value);
  }

  void SVGMarkerElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName) || SVGFitToViewBox::IsKnownAttribute(attributeName))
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

  void SVGMarkerElement::OnChildrenChanged() noexcept
  {
    SVGElement::OnChildrenChanged();
    if (IsFinishedParsingChildren())
    {
      UpdateSVGRendererForElementChange();
    }
  }

  RenderPtr<RenderElement> SVGMarkerElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<LegacyRenderSVGResourceMarker>(*this, krys::move(style));
  }

  bool SVGMarkerElement::SelfHasRelativeLengths() const noexcept
  {
    return RefX().IsRelative() || RefY().IsRelative() || MarkerWidth().IsRelative()
           || MarkerHeight().IsRelative();
  }
}
