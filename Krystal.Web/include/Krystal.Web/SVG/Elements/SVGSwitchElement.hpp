#pragma once

#include "Krystal.Web/SVG/Elements/SVGGraphicsElement.hpp"

namespace krys::web
{
  /// @brief The `<switch>` element: draws only its first child whose conditional processing attributes pass.
  /// @see https://svgwg.org/svg2-draft/struct.html#InterfaceSVGSwitchElement
  class SVGSwitchElement final : public SVGGraphicsElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGSwitchElement);

  public:
    explicit SVGSwitchElement(Document &document) noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGSwitchElement, SVGGraphicsElement>;

  private:
    KRYS_NODISCARD bool IsValid() const noexcept final
    {
      return SVGTests::IsValid();
    }

    KRYS_NODISCARD bool ChildShouldCreateRenderer(const Node &) const noexcept final;

    KRYS_NODISCARD RenderPtr<RenderElement> CreateElementRenderer(css::ComputedStyle &&) noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGSwitchElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGSwitchElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
