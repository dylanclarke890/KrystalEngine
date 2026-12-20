#include "Krystal.Web/SVG/Elements/SVGPolylineElement.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGPath.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"

namespace krys::web
{
  SVGPolylineElement::SVGPolylineElement(Document &document) noexcept
      : SVGGeometryElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::Polyline),
        SVGAnimatedPoints(this)
  {
  }

  void SVGPolylineElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                            Maybe<DOMStringView> value) noexcept
  {
    SVGAnimatedPoints::ParseAttribute(name, value);
    SVGGeometryElement::AttributeChanged(name, oldValue, value);
  }

  void SVGPolylineElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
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
