#include "Krystal.Web/SVG/Elements/SVGLineElement.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGShape.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGLineElement::SVGLineElement(Document &document) noexcept
      : SVGGeometryElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::Line),
        _x1(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
        _y1(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical)),
        _x2(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
        _y2(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGLineElement::_x1>(SVGNames::X1Attr());
      PropertyRegistry::RegisterProperty<&SVGLineElement::_y1>(SVGNames::Y1Attr());
      PropertyRegistry::RegisterProperty<&SVGLineElement::_x2>(SVGNames::X2Attr());
      PropertyRegistry::RegisterProperty<&SVGLineElement::_y2>(SVGNames::Y2Attr());
    }
  }

  void SVGLineElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                        Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});
    if (name == SVGNames::X1Attr())
    {
      _x1->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string));
    }
    else if (name == SVGNames::Y1Attr())
    {
      _y1->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string));
    }
    else if (name == SVGNames::X2Attr())
    {
      _x2->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string));
    }
    else if (name == SVGNames::Y2Attr())
    {
      _y2->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string));
    }
    SVGGeometryElement::AttributeChanged(name, oldValue, value);
  }

  void SVGLineElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName))
    {
      InstanceInvalidationGuard guard(*this);
      UpdateRelativeLengthsInformation();
      if (auto *shape = DynamicDowncast<LegacyRenderSVGShape>(Renderer()))
      {
        shape->SetNeedsShapeUpdate();
      }
      UpdateSVGRendererForElementChange();
      return;
    }
    SVGGeometryElement::SVGAttributeChanged(attributeName);
  }

  bool SVGLineElement::SelfHasRelativeLengths() const noexcept
  {
    return X1().IsRelative() || Y1().IsRelative() || X2().IsRelative() || Y2().IsRelative();
  }
}
