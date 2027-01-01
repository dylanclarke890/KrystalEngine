#pragma once

#include "Krystal.Web/SVG/Elements/SVGGraphicsElement.hpp"

namespace krys::web
{
  /// @brief The `<defs>` element: a container whose content isn't rendered where it is, only referenced.
  /// @see https://svgwg.org/svg2-draft/struct.html#InterfaceSVGDefsElement
  class SVGDefsElement final : public SVGGraphicsElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGDefsElement);

  public:
    explicit SVGDefsElement(Document &document) noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGDefsElement, SVGGraphicsElement>;

  private:
    KRYS_NODISCARD bool IsValid() const noexcept final
    {
      return SVGTests::IsValid();
    }

    // What's in it can be referred to whatever its `display`, which doesn't apply to it.
    KRYS_NODISCARD bool RendererIsNeeded(const css::ComputedStyle &) noexcept final
    {
      return HasSVGParent();
    }

    KRYS_NODISCARD RenderPtr<RenderElement> CreateElementRenderer(css::ComputedStyle &&style) noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGDefsElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGDefsElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
