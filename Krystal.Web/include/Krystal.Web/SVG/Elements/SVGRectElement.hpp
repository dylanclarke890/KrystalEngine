#pragma once

#include "Krystal.Web/SVG/Elements/SVGGeometryElement.hpp"

namespace krys::web
{
  /// @brief The `<rect>` element: a rectangle, its corners rounded by `rx` and `ry`.
  /// @see https://svgwg.org/svg2-draft/shapes.html#InterfaceSVGRectElement
  class SVGRectElement final : public SVGGeometryElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGRectElement);

  private:
    Ref<SVGAnimatedLength> _x;
    Ref<SVGAnimatedLength> _y;
    Ref<SVGAnimatedLength> _width;
    Ref<SVGAnimatedLength> _height;
    Ref<SVGAnimatedLength> _rx;
    Ref<SVGAnimatedLength> _ry;

  public:
    explicit SVGRectElement(Document &document) noexcept;

    /// @see https://svgwg.org/svg2-draft/shapes.html#__svg__SVGRectElement__x
    KRYS_NODISCARD SVGAnimatedLength &XAnimated() noexcept
    {
      return *_x;
    }

    KRYS_NODISCARD const svg::Length &X() const noexcept
    {
      return _x->CurrentValue();
    }

    /// @see https://svgwg.org/svg2-draft/shapes.html#__svg__SVGRectElement__y
    KRYS_NODISCARD SVGAnimatedLength &YAnimated() noexcept
    {
      return *_y;
    }

    KRYS_NODISCARD const svg::Length &Y() const noexcept
    {
      return _y->CurrentValue();
    }

    /// @see https://svgwg.org/svg2-draft/shapes.html#__svg__SVGRectElement__width
    KRYS_NODISCARD SVGAnimatedLength &WidthAnimated() noexcept
    {
      return *_width;
    }

    KRYS_NODISCARD const svg::Length &Width() const noexcept
    {
      return _width->CurrentValue();
    }

    /// @see https://svgwg.org/svg2-draft/shapes.html#__svg__SVGRectElement__height
    KRYS_NODISCARD SVGAnimatedLength &HeightAnimated() noexcept
    {
      return *_height;
    }

    KRYS_NODISCARD const svg::Length &Height() const noexcept
    {
      return _height->CurrentValue();
    }

    /// @see https://svgwg.org/svg2-draft/shapes.html#__svg__SVGRectElement__rx
    KRYS_NODISCARD SVGAnimatedLength &RxAnimated() noexcept
    {
      return *_rx;
    }

    KRYS_NODISCARD const svg::Length &Rx() const noexcept
    {
      return _rx->CurrentValue();
    }

    /// @see https://svgwg.org/svg2-draft/shapes.html#__svg__SVGRectElement__ry
    KRYS_NODISCARD SVGAnimatedLength &RyAnimated() noexcept
    {
      return *_ry;
    }

    KRYS_NODISCARD const svg::Length &Ry() const noexcept
    {
      return _ry->CurrentValue();
    }

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGRectElement, SVGGeometryElement>;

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

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGRectElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGRectElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
