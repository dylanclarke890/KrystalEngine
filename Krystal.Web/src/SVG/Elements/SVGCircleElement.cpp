#include "Krystal.Web/SVG/Elements/SVGCircleElement.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGEllipse.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGCircleElement::SVGCircleElement(Document &document) noexcept
      : SVGGeometryElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::Circle),
        _cx(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
        _cy(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical)),
        _r(SVGAnimatedLength::Create(this, svg::LengthDirection::Unspecified))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGCircleElement::_cx>(SVGNames::CxAttr());
      PropertyRegistry::RegisterProperty<&SVGCircleElement::_cy>(SVGNames::CyAttr());
      PropertyRegistry::RegisterProperty<&SVGCircleElement::_r>(SVGNames::RAttr());
    }
  }

  void SVGCircleElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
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
    else if (name == SVGNames::RAttr())
    {
      _r->SetBaseValInternal(
        svg::Length::FromAttribute(svg::LengthDirection::Unspecified, string, svg::NegativeLengths::Forbid));
    }
    SVGGeometryElement::AttributeChanged(name, oldValue, value);
  }

  void SVGCircleElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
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

  RenderPtr<RenderElement> SVGCircleElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<LegacyRenderSVGEllipse>(*this, krys::move(style));
  }
}
