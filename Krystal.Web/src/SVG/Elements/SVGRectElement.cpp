#include "Krystal.Web/SVG/Elements/SVGRectElement.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGRect.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGRectElement::SVGRectElement(Document &document) noexcept
      : SVGGeometryElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::Rect),
        _x(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
        _y(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical)),
        _width(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
        _height(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical)),
        _rx(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
        _ry(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGRectElement::_x>(SVGNames::XAttr());
      PropertyRegistry::RegisterProperty<&SVGRectElement::_y>(SVGNames::YAttr());
      PropertyRegistry::RegisterProperty<&SVGRectElement::_width>(SVGNames::WidthAttr());
      PropertyRegistry::RegisterProperty<&SVGRectElement::_height>(SVGNames::HeightAttr());
      PropertyRegistry::RegisterProperty<&SVGRectElement::_rx>(SVGNames::RxAttr());
      PropertyRegistry::RegisterProperty<&SVGRectElement::_ry>(SVGNames::RyAttr());
    }
  }

  void SVGRectElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                        Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});
    if (name == SVGNames::XAttr())
    {
      _x->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string));
    }
    else if (name == SVGNames::YAttr())
    {
      _y->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string));
    }
    else if (name == SVGNames::WidthAttr())
    {
      _width->SetBaseValInternal(
        svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string, svg::NegativeLengths::Forbid));
    }
    else if (name == SVGNames::HeightAttr())
    {
      _height->SetBaseValInternal(
        svg::Length::FromAttribute(svg::LengthDirection::Vertical, string, svg::NegativeLengths::Forbid));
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

  void SVGRectElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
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

  RenderPtr<RenderElement> SVGRectElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<LegacyRenderSVGRect>(*this, krys::move(style));
  }
}
