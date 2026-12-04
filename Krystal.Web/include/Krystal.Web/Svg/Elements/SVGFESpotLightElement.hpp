#pragma once

#include "Krystal.Web/Svg/Elements/SVGFELightElement.hpp"

namespace krys::web
{
  /// @brief The `<feSpotLight>` element: a light source at a point, pointing at another.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFESpotLightElement
  class SVGFESpotLightElement final : public SVGFELightElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFESpotLightElement);

  public:
    explicit SVGFESpotLightElement(Document &document) noexcept;

  private:
    KRYS_NODISCARD FilterLightSource Light() const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFESpotLightElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFESpotLightElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
