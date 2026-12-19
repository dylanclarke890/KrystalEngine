#pragma once

#include "Krystal.Web/SVG/Elements/SVGGraphicsElement.hpp"

namespace krys::web
{
  /// @brief The `<g>` element: a group of graphics.
  /// @see https://svgwg.org/svg2-draft/struct.html#InterfaceSVGGElement
  class SVGGElement final : public SVGGraphicsElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGGElement);

  public:
    explicit SVGGElement(Document &document) noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGGElement, SVGGraphicsElement>;

  private:
    KRYS_NODISCARD RenderPtr<RenderElement> CreateElementRenderer(css::ComputedStyle &&) noexcept final;

    KRYS_NODISCARD bool IsValid() const noexcept final
    {
      return SVGTests::IsValid();
    }

    KRYS_NODISCARD bool RendererIsNeeded(const css::ComputedStyle &) noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGGElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGGElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
