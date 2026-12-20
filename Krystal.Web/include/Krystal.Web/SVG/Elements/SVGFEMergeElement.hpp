#pragma once

#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"

namespace krys::web
{
  /// @brief The `<feMerge>` element: its `<feMergeNode>` children's inputs, each drawn over the one before.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFEMergeElement
  class SVGFEMergeElement final : public SVGFilterPrimitiveStandardAttributes
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFEMergeElement);

  public:
    explicit SVGFEMergeElement(Document &document) noexcept;

    using PropertyRegistry =
      svg::PropertyOwnerRegistry<SVGFEMergeElement, SVGFilterPrimitiveStandardAttributes>;

  private:
    void OnChildrenChanged() noexcept final;

    KRYS_NODISCARD List<DOMStringAtom> FilterEffectInputsNames() const noexcept final;

    KRYS_NODISCARD Maybe<FilterPrimitive::Effect>
      CreateFilterPrimitive(const GraphicsContext &destinationContext) const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFEMergeElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFEMergeElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
