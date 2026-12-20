#pragma once

#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"

namespace krys::web
{
  /// @brief The `<feFlood>` element: its subregion, filled with its `flood-color` and `flood-opacity`.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFEFloodElement
  class SVGFEFloodElement final : public SVGFilterPrimitiveStandardAttributes
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFEFloodElement);

  public:
    explicit SVGFEFloodElement(Document &document) noexcept;

    using PropertyRegistry =
      svg::PropertyOwnerRegistry<SVGFEFloodElement, SVGFilterPrimitiveStandardAttributes>;

  private:
    KRYS_NODISCARD Maybe<FilterPrimitive::Effect>
      CreateFilterPrimitive(const GraphicsContext &destinationContext) const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFEFloodElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFEFloodElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
