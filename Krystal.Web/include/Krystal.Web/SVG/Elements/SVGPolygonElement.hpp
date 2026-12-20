#pragma once

#include "Krystal.Web/SVG/Elements/SVGGeometryElement.hpp"
#include "Krystal.Web/SVG/SVGAnimatedPoints.hpp"

namespace krys::web
{
  /// @brief The `<polygon>` element: a closed shape through a list of points.
  /// @see https://svgwg.org/svg2-draft/shapes.html#InterfaceSVGPolygonElement
  class SVGPolygonElement final : public SVGGeometryElement, public SVGAnimatedPoints
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGPolygonElement);

  public:
    explicit SVGPolygonElement(Document &document) noexcept;

    using PropertyRegistry =
      svg::PropertyOwnerRegistry<SVGPolygonElement, SVGGeometryElement, SVGAnimatedPoints>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    KRYS_NODISCARD bool SupportsMarkers() const noexcept final
    {
      return true;
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGPolygonElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGPolygonElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
