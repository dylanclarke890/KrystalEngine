#pragma once

#include "Krystal.Web/SVG/Elements/SVGGradientElement.hpp"

namespace krys::web
{
  /// @brief The `<radialGradient>` element: a gradient from a focal circle to an end circle.
  /// @see https://svgwg.org/svg2-draft/pservers.html#InterfaceSVGRadialGradientElement
  class SVGRadialGradientElement final : public SVGGradientElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGRadialGradientElement);

  private:
    Ref<SVGAnimatedLength> _cx;
    Ref<SVGAnimatedLength> _cy;
    Ref<SVGAnimatedLength> _r;
    Ref<SVGAnimatedLength> _fx;
    Ref<SVGAnimatedLength> _fy;
    Ref<SVGAnimatedLength> _fr;

  public:
    explicit SVGRadialGradientElement(Document &document) noexcept;

#pragma region SVGRadialGradientElement

    /// @see https://svgwg.org/svg2-draft/pservers.html#__svg__SVGRadialGradientElement__cx
    KRYS_NODISCARD SVGAnimatedLength &CxAnimated() noexcept
    {
      return *_cx;
    }

    /// @see https://svgwg.org/svg2-draft/pservers.html#__svg__SVGRadialGradientElement__cy
    KRYS_NODISCARD SVGAnimatedLength &CyAnimated() noexcept
    {
      return *_cy;
    }

    /// @see https://svgwg.org/svg2-draft/pservers.html#__svg__SVGRadialGradientElement__r
    KRYS_NODISCARD SVGAnimatedLength &RAnimated() noexcept
    {
      return *_r;
    }

    /// @see https://svgwg.org/svg2-draft/pservers.html#__svg__SVGRadialGradientElement__fx
    KRYS_NODISCARD SVGAnimatedLength &FxAnimated() noexcept
    {
      return *_fx;
    }

    /// @see https://svgwg.org/svg2-draft/pservers.html#__svg__SVGRadialGradientElement__fy
    KRYS_NODISCARD SVGAnimatedLength &FyAnimated() noexcept
    {
      return *_fy;
    }

    /// @see https://svgwg.org/svg2-draft/pservers.html#__svg__SVGRadialGradientElement__fr
    KRYS_NODISCARD SVGAnimatedLength &FrAnimated() noexcept
    {
      return *_fr;
    }

#pragma endregion

    KRYS_NODISCARD const svg::Length &Cx() const noexcept
    {
      return _cx->CurrentValue();
    }

    KRYS_NODISCARD const svg::Length &Cy() const noexcept
    {
      return _cy->CurrentValue();
    }

    KRYS_NODISCARD const svg::Length &R() const noexcept
    {
      return _r->CurrentValue();
    }

    KRYS_NODISCARD const svg::Length &Fx() const noexcept
    {
      return _fx->CurrentValue();
    }

    KRYS_NODISCARD const svg::Length &Fy() const noexcept
    {
      return _fy->CurrentValue();
    }

    KRYS_NODISCARD const svg::Length &Fr() const noexcept
    {
      return _fr->CurrentValue();
    }

    /// @brief Collects the gradient's attributes from it and its templates: those common to gradients from
    /// any, and the circles from the radial ones.
    /// @return Whether they could be collected: false when a gradient in the chain isn't rendered.
    /// @see https://svgwg.org/svg2-draft/pservers.html#RadialGradientElementHrefAttribute
    bool CollectGradientAttributes(svg::RadialGradientAttributes &attributes) noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGRadialGradientElement, SVGGradientElement>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    KRYS_NODISCARD RenderPtr<RenderElement> CreateElementRenderer(css::ComputedStyle &&style) noexcept final;

    KRYS_NODISCARD bool SelfHasRelativeLengths() const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGRadialGradientElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGRadialGradientElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
