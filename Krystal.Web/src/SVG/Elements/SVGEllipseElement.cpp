#include "Krystal.Web/SVG/Elements/SVGEllipseElement.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGEllipse.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGEllipseElement::SVGEllipseElement(Document &document) noexcept
      : SVGGeometryElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::Ellipse),
        _cx(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
        _cy(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical)),
        _rx(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
        _ry(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGEllipseElement::_cx>(SVGNames::CxAttr());
      PropertyRegistry::RegisterProperty<&SVGEllipseElement::_cy>(SVGNames::CyAttr());
      PropertyRegistry::RegisterProperty<&SVGEllipseElement::_rx>(SVGNames::RxAttr());
      PropertyRegistry::RegisterProperty<&SVGEllipseElement::_ry>(SVGNames::RyAttr());
    }
  }

  void SVGEllipseElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                           Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});
    if (name == SVGNames::CxAttr())
    {
      _cx->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string));
    }
    else if (name == SVGNames::CyAttr())
    {
      _cy->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string));
    }
    else if (name == SVGNames::RxAttr())
    {
      _rx->SetBaseValInternal(
        svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string, svg::NegativeLengths::Forbid));
    }
    else if (name == SVGNames::RyAttr())
    {
      _ry->SetBaseValInternal(
        svg::Length::FromAttribute(svg::LengthDirection::Vertical, string, svg::NegativeLengths::Forbid));
    }
    SVGGeometryElement::AttributeChanged(name, oldValue, value);
  }

  void SVGEllipseElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName))
    {
      // They're presentation attributes, so the style brings the change to the renderer.
      InstanceInvalidationGuard guard(*this);
      SetPresentationalHintStyleIsDirty();
      return;
    }
    SVGGeometryElement::SVGAttributeChanged(attributeName);
  }

  RenderPtr<RenderElement> SVGEllipseElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<LegacyRenderSVGEllipse>(*this, krys::move(style));
  }
}
