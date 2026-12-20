#pragma once

#include "Krystal.Web/SVG/Elements/SVGFELightElement.hpp"

namespace krys::web
{
  /// @brief The `<feDistantLight>` element: a light source infinitely far away, in a direction.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFEDistantLightElement
  class SVGFEDistantLightElement final : public SVGFELightElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFEDistantLightElement);

  private:
    Ref<SVGAnimatedNumber> _azimuth;
    Ref<SVGAnimatedNumber> _elevation;

  public:
    explicit SVGFEDistantLightElement(Document &document) noexcept;

#pragma region SVGFEDistantLightElement

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfedistantlightelement-azimuth
    KRYS_NODISCARD SVGAnimatedNumber &AzimuthAnimated() noexcept
    {
      return *_azimuth;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfedistantlightelement-elevation
    KRYS_NODISCARD SVGAnimatedNumber &ElevationAnimated() noexcept
    {
      return *_elevation;
    }

#pragma endregion

    KRYS_NODISCARD float Azimuth() const noexcept
    {
      return _azimuth->CurrentValue();
    }

    KRYS_NODISCARD float Elevation() const noexcept
    {
      return _elevation->CurrentValue();
    }

    KRYS_NODISCARD FilterLightSource Light() const noexcept final;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGFEDistantLightElement, SVGElement>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFEDistantLightElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFEDistantLightElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
