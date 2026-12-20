#pragma once

#include "Krystal.Web/SVG/Elements/SVGTextPositioningElement.hpp"

namespace krys::web
{
  /// @brief The `<tspan>` element: a span of SVG text with its own positions and style.
  /// @see https://svgwg.org/svg2-draft/text.html#InterfaceSVGTSpanElement
  class SVGTSpanElement final : public SVGTextPositioningElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGTSpanElement);

  public:
    explicit SVGTSpanElement(Document &document) noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGTSpanElement, SVGTextPositioningElement>;

  private:
    KRYS_NODISCARD bool RendererIsNeeded(const css::ComputedStyle &style) noexcept final;

    KRYS_NODISCARD RenderPtr<RenderElement> CreateElementRenderer(css::ComputedStyle &&style) noexcept final;

    KRYS_NODISCARD bool ChildShouldCreateRenderer(const Node &child) const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGTSpanElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGTSpanElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
