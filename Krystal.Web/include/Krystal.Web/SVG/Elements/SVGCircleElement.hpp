#pragma once

#include "Krystal.Web/SVG/Elements/SVGGeometryElement.hpp"

namespace krys::web
{
  /// @brief The `<circle>` element: a circle about (`cx`, `cy`) of radius `r`.
  /// @see https://svgwg.org/svg2-draft/shapes.html#InterfaceSVGCircleElement
  class SVGCircleElement final : public SVGGeometryElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGCircleElement);

  private:
    Ref<SVGAnimatedLength> _cx;
    Ref<SVGAnimatedLength> _cy;
    Ref<SVGAnimatedLength> _r;

  public:
    explicit SVGCircleElement(Document &document) noexcept;

    /// @see https://svgwg.org/svg2-draft/shapes.html#__svg__SVGCircleElement__cx
    KRYS_NODISCARD SVGAnimatedLength &CxAnimated() noexcept
    {
      return *_cx;
    }

    KRYS_NODISCARD const svg::Length &Cx() const noexcept
    {
      return _cx->CurrentValue();
    }

    /// @see https://svgwg.org/svg2-draft/shapes.html#__svg__SVGCircleElement__cy
    KRYS_NODISCARD SVGAnimatedLength &CyAnimated() noexcept
    {
      return *_cy;
    }

    KRYS_NODISCARD const svg::Length &Cy() const noexcept
    {
      return _cy->CurrentValue();
    }

    /// @see https://svgwg.org/svg2-draft/shapes.html#__svg__SVGCircleElement__r
    KRYS_NODISCARD SVGAnimatedLength &RAnimated() noexcept
    {
      return *_r;
    }

    KRYS_NODISCARD const svg::Length &R() const noexcept
    {
      return _r->CurrentValue();
    }

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGCircleElement, SVGGeometryElement>;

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

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGCircleElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGCircleElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
