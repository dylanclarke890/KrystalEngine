#pragma once

#include "Krystal.Web/SVG/Elements/SVGTextPositioningElement.hpp"

namespace krys::web
{
  /// @brief The `<text>` element: a block of SVG text.
  /// @see https://svgwg.org/svg2-draft/text.html#InterfaceSVGTextElement
  class SVGTextElement final : public SVGTextPositioningElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGTextElement);

  public:
    explicit SVGTextElement(Document &document) noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGTextElement, SVGTextPositioningElement>;

  private:
    KRYS_NODISCARD RenderPtr<RenderElement> CreateElementRenderer(css::ComputedStyle &&style) noexcept final;

    KRYS_NODISCARD bool ChildShouldCreateRenderer(const Node &child) const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGTextElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGTextElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
