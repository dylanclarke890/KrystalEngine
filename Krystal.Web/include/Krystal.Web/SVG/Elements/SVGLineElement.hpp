#pragma once

#include "Krystal.Web/SVG/Elements/SVGGeometryElement.hpp"

namespace krys::web
{
  /// @brief The `<line>` element: a line segment from (`x1`, `y1`) to (`x2`, `y2`).
  /// @see https://svgwg.org/svg2-draft/shapes.html#InterfaceSVGLineElement
  class SVGLineElement final : public SVGGeometryElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGLineElement);

  private:
    Ref<SVGAnimatedLength> _x1;
    Ref<SVGAnimatedLength> _y1;
    Ref<SVGAnimatedLength> _x2;
    Ref<SVGAnimatedLength> _y2;

  public:
    explicit SVGLineElement(Document &document) noexcept;

    /// @see https://svgwg.org/svg2-draft/shapes.html#__svg__SVGLineElement__x1
    KRYS_NODISCARD SVGAnimatedLength &X1Animated() noexcept
    {
      return *_x1;
    }

    KRYS_NODISCARD const svg::Length &X1() const noexcept
    {
      return _x1->CurrentValue();
    }

    /// @see https://svgwg.org/svg2-draft/shapes.html#__svg__SVGLineElement__y1
    KRYS_NODISCARD SVGAnimatedLength &Y1Animated() noexcept
    {
      return *_y1;
    }

    KRYS_NODISCARD const svg::Length &Y1() const noexcept
    {
      return _y1->CurrentValue();
    }

    /// @see https://svgwg.org/svg2-draft/shapes.html#__svg__SVGLineElement__x2
    KRYS_NODISCARD SVGAnimatedLength &X2Animated() noexcept
    {
      return *_x2;
    }

    KRYS_NODISCARD const svg::Length &X2() const noexcept
    {
      return _x2->CurrentValue();
    }

    /// @see https://svgwg.org/svg2-draft/shapes.html#__svg__SVGLineElement__y2
    KRYS_NODISCARD SVGAnimatedLength &Y2Animated() noexcept
    {
      return *_y2;
    }

    KRYS_NODISCARD const svg::Length &Y2() const noexcept
    {
      return _y2->CurrentValue();
    }

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGLineElement, SVGGeometryElement>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    KRYS_NODISCARD bool SelfHasRelativeLengths() const noexcept final;

    KRYS_NODISCARD bool SupportsMarkers() const noexcept final
    {
      return true;
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGLineElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGLineElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
