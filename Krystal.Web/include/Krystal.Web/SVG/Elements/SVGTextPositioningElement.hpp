#pragma once

#include "Krystal.Web/SVG/Elements/SVGTextContentElement.hpp"
#include "Krystal.Web/SVG/SVGLengthList.hpp"
#include "Krystal.Web/SVG/SVGNumberList.hpp"

namespace krys::web
{
  class RenderBoxModelObject;

  /// @brief The base of `<text>` and `<tspan>`: their characters' absolute and relative positions and
  /// rotations.
  /// @see https://svgwg.org/svg2-draft/text.html#InterfaceSVGTextPositioningElement
  class SVGTextPositioningElement : public SVGTextContentElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGTextPositioningElement);

  private:
    Ref<SVGAnimatedLengthList> _x;
    Ref<SVGAnimatedLengthList> _y;
    Ref<SVGAnimatedLengthList> _dx;
    Ref<SVGAnimatedLengthList> _dy;
    Ref<SVGAnimatedNumberList> _rotate;

  public:
#pragma region SVGTextPositioningElement

    /// @see https://svgwg.org/svg2-draft/text.html#__svg__SVGTextPositioningElement__x
    KRYS_NODISCARD SVGAnimatedLengthList &XAnimated() noexcept
    {
      return *_x;
    }

    /// @see https://svgwg.org/svg2-draft/text.html#__svg__SVGTextPositioningElement__y
    KRYS_NODISCARD SVGAnimatedLengthList &YAnimated() noexcept
    {
      return *_y;
    }

    /// @see https://svgwg.org/svg2-draft/text.html#__svg__SVGTextPositioningElement__dx
    KRYS_NODISCARD SVGAnimatedLengthList &DxAnimated() noexcept
    {
      return *_dx;
    }

    /// @see https://svgwg.org/svg2-draft/text.html#__svg__SVGTextPositioningElement__dy
    KRYS_NODISCARD SVGAnimatedLengthList &DyAnimated() noexcept
    {
      return *_dy;
    }

    /// @see https://svgwg.org/svg2-draft/text.html#__svg__SVGTextPositioningElement__rotate
    KRYS_NODISCARD SVGAnimatedNumberList &RotateAnimated() noexcept
    {
      return *_rotate;
    }

#pragma endregion

    KRYS_NODISCARD const SVGLengthList &X() const noexcept
    {
      return _x->CurrentValue();
    }

    KRYS_NODISCARD const SVGLengthList &Y() const noexcept
    {
      return _y->CurrentValue();
    }

    KRYS_NODISCARD const SVGLengthList &Dx() const noexcept
    {
      return _dx->CurrentValue();
    }

    KRYS_NODISCARD const SVGLengthList &Dy() const noexcept
    {
      return _dy->CurrentValue();
    }

    KRYS_NODISCARD const SVGNumberList &Rotate() const noexcept
    {
      return _rotate->CurrentValue();
    }

    /// @brief The `<text>` or `<tspan>` @p renderer renders, if it's a text or inline text renderer.
    KRYS_NODISCARD static RefPtr<SVGTextPositioningElement>
      ElementFromRenderer(RenderBoxModelObject &renderer) noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGTextPositioningElement, SVGTextContentElement>;

  protected:
    SVGTextPositioningElement(Document &document, UniquePtr<svg::PropertyRegistry> &&propertyRegistry,
                              svg::ElementInterface interface) noexcept;

    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept override;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept override;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGTextPositioningElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGTextPositioningElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
