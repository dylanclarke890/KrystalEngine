#pragma once

#include "Krystal.Web/SVG/Elements/SVGGradientElement.hpp"

namespace krys::web
{
  /// @brief The `<linearGradient>` element: a gradient along a line.
  /// @see https://svgwg.org/svg2-draft/pservers.html#InterfaceSVGLinearGradientElement
  class SVGLinearGradientElement final : public SVGGradientElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGLinearGradientElement);

  private:
    Ref<SVGAnimatedLength> _x1;
    Ref<SVGAnimatedLength> _y1;
    Ref<SVGAnimatedLength> _x2;
    Ref<SVGAnimatedLength> _y2;

  public:
    explicit SVGLinearGradientElement(Document &document) noexcept;

#pragma region SVGLinearGradientElement

    /// @see https://svgwg.org/svg2-draft/pservers.html#__svg__SVGLinearGradientElement__x1
    KRYS_NODISCARD SVGAnimatedLength &X1Animated() noexcept
    {
      return *_x1;
    }

    /// @see https://svgwg.org/svg2-draft/pservers.html#__svg__SVGLinearGradientElement__y1
    KRYS_NODISCARD SVGAnimatedLength &Y1Animated() noexcept
    {
      return *_y1;
    }

    /// @see https://svgwg.org/svg2-draft/pservers.html#__svg__SVGLinearGradientElement__x2
    KRYS_NODISCARD SVGAnimatedLength &X2Animated() noexcept
    {
      return *_x2;
    }

    /// @see https://svgwg.org/svg2-draft/pservers.html#__svg__SVGLinearGradientElement__y2
    KRYS_NODISCARD SVGAnimatedLength &Y2Animated() noexcept
    {
      return *_y2;
    }

#pragma endregion

    KRYS_NODISCARD const svg::Length &X1() const noexcept
    {
      return _x1->CurrentValue();
    }

    KRYS_NODISCARD const svg::Length &Y1() const noexcept
    {
      return _y1->CurrentValue();
    }

    KRYS_NODISCARD const svg::Length &X2() const noexcept
    {
      return _x2->CurrentValue();
    }

    KRYS_NODISCARD const svg::Length &Y2() const noexcept
    {
      return _y2->CurrentValue();
    }

    /// @brief Collects the gradient's attributes from it and its templates: those common to gradients from
    /// any, and the line from the linear ones.
    /// @return Whether they could be collected: false when a gradient in the chain isn't rendered.
    /// @see https://svgwg.org/svg2-draft/pservers.html#LinearGradientElementHrefAttribute
    bool CollectGradientAttributes(svg::LinearGradientAttributes &attributes) noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGLinearGradientElement, SVGGradientElement>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    KRYS_NODISCARD RenderPtr<RenderElement> CreateElementRenderer(css::ComputedStyle &&style) noexcept final;

    KRYS_NODISCARD bool SelfHasRelativeLengths() const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGLinearGradientElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGLinearGradientElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
