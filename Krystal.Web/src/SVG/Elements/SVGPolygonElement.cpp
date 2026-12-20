#include "Krystal.Web/SVG/Elements/SVGPolygonElement.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGPath.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"

namespace krys::web
{
  SVGPolygonElement::SVGPolygonElement(Document &document) noexcept
      : SVGGeometryElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::Polygon),
        SVGAnimatedPoints(this)
  {
  }

  void SVGPolygonElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                           Maybe<DOMStringView> value) noexcept
  {
    SVGAnimatedPoints::ParseAttribute(name, value);
    SVGGeometryElement::AttributeChanged(name, oldValue, value);
  }

  void SVGPolygonElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (SVGAnimatedPoints::IsKnownAttribute(attributeName))
    {
      InstanceInvalidationGuard guard(*this);
      if (auto *renderer = DynamicDowncast<LegacyRenderSVGPath>(Renderer()))
      {
        renderer->SetNeedsShapeUpdate();
      }
      UpdateSVGRendererForElementChange();
      return;
    }
    SVGGeometryElement::SVGAttributeChanged(attributeName);
  }
}
