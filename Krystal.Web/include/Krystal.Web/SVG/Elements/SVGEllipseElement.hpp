#pragma once

#include "Krystal.Web/SVG/Elements/SVGGeometryElement.hpp"

namespace krys::web
{
  /// @brief The `<ellipse>` element: an ellipse about (`cx`, `cy`) with radii `rx` and `ry`.
  /// @see https://svgwg.org/svg2-draft/shapes.html#InterfaceSVGEllipseElement
  class SVGEllipseElement final : public SVGGeometryElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGEllipseElement);

  private:
    Ref<SVGAnimatedLength> _cx;
    Ref<SVGAnimatedLength> _cy;
    Ref<SVGAnimatedLength> _rx;
    Ref<SVGAnimatedLength> _ry;

  public:
    explicit SVGEllipseElement(Document &document) noexcept;

    /// @see https://svgwg.org/svg2-draft/shapes.html#__svg__SVGEllipseElement__cx
    KRYS_NODISCARD SVGAnimatedLength &CxAnimated() noexcept
    {
      return *_cx;
    }

    KRYS_NODISCARD const svg::Length &Cx() const noexcept
    {
      return _cx->CurrentValue();
    }

    /// @see https://svgwg.org/svg2-draft/shapes.html#__svg__SVGEllipseElement__cy
    KRYS_NODISCARD SVGAnimatedLength &CyAnimated() noexcept
    {
      return *_cy;
    }

    KRYS_NODISCARD const svg::Length &Cy() const noexcept
    {
      return _cy->CurrentValue();
    }

    /// @see https://svgwg.org/svg2-draft/shapes.html#__svg__SVGEllipseElement__rx
    KRYS_NODISCARD SVGAnimatedLength &RxAnimated() noexcept
    {
      return *_rx;
    }

    KRYS_NODISCARD const svg::Length &Rx() const noexcept
    {
      return _rx->CurrentValue();
    }

    /// @see https://svgwg.org/svg2-draft/shapes.html#__svg__SVGEllipseElement__ry
    KRYS_NODISCARD SVGAnimatedLength &RyAnimated() noexcept
    {
      return *_ry;
    }

    KRYS_NODISCARD const svg::Length &Ry() const noexcept
    {
      return _ry->CurrentValue();
    }

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGEllipseElement, SVGGeometryElement>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    // The geometry comes from the style, whose lengths can be relative to the viewport.
    KRYS_NODISCARD bool SelfHasRelativeLengths() const noexcept final
    {
      return true;
    }

    KRYS_NODISCARD RenderPtr<RenderElement> CreateElementRenderer(css::ComputedStyle &&style) noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGEllipseElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGEllipseElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
