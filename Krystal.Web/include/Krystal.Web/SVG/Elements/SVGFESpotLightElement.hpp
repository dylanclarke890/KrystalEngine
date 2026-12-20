#pragma once

#include "Krystal.Web/SVG/Elements/SVGFELightElement.hpp"

namespace krys::web
{
  /// @brief The `<feSpotLight>` element: a light source at a point, shining towards another, within a cone.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFESpotLightElement
  class SVGFESpotLightElement final : public SVGFELightElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFESpotLightElement);

  private:
    Ref<SVGAnimatedNumber> _x;
    Ref<SVGAnimatedNumber> _y;
    Ref<SVGAnimatedNumber> _z;
    Ref<SVGAnimatedNumber> _pointsAtX;
    Ref<SVGAnimatedNumber> _pointsAtY;
    Ref<SVGAnimatedNumber> _pointsAtZ;
    Ref<SVGAnimatedNumber> _specularExponent;
    Ref<SVGAnimatedNumber> _limitingConeAngle;

  public:
    explicit SVGFESpotLightElement(Document &document) noexcept;

#pragma region SVGFESpotLightElement

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfespotlightelement-x
    KRYS_NODISCARD SVGAnimatedNumber &XAnimated() noexcept
    {
      return *_x;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfespotlightelement-y
    KRYS_NODISCARD SVGAnimatedNumber &YAnimated() noexcept
    {
      return *_y;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfespotlightelement-z
    KRYS_NODISCARD SVGAnimatedNumber &ZAnimated() noexcept
    {
      return *_z;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfespotlightelement-pointsatx
    KRYS_NODISCARD SVGAnimatedNumber &PointsAtXAnimated() noexcept
    {
      return *_pointsAtX;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfespotlightelement-pointsaty
    KRYS_NODISCARD SVGAnimatedNumber &PointsAtYAnimated() noexcept
    {
      return *_pointsAtY;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfespotlightelement-pointsatz
    KRYS_NODISCARD SVGAnimatedNumber &PointsAtZAnimated() noexcept
    {
      return *_pointsAtZ;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfespotlightelement-specularexponent
    KRYS_NODISCARD SVGAnimatedNumber &SpecularExponentAnimated() noexcept
    {
      return *_specularExponent;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfespotlightelement-limitingconeangle
    KRYS_NODISCARD SVGAnimatedNumber &LimitingConeAngleAnimated() noexcept
    {
      return *_limitingConeAngle;
    }

#pragma endregion

    KRYS_NODISCARD float X() const noexcept
    {
      return _x->CurrentValue();
    }

    KRYS_NODISCARD float Y() const noexcept
    {
      return _y->CurrentValue();
    }

    KRYS_NODISCARD float Z() const noexcept
    {
      return _z->CurrentValue();
    }

    KRYS_NODISCARD float PointsAtX() const noexcept
    {
      return _pointsAtX->CurrentValue();
    }

    KRYS_NODISCARD float PointsAtY() const noexcept
    {
      return _pointsAtY->CurrentValue();
    }

    KRYS_NODISCARD float PointsAtZ() const noexcept
    {
      return _pointsAtZ->CurrentValue();
    }

    KRYS_NODISCARD float SpecularExponent() const noexcept
    {
      return _specularExponent->CurrentValue();
    }

    KRYS_NODISCARD float LimitingConeAngle() const noexcept
    {
      return _limitingConeAngle->CurrentValue();
    }

    KRYS_NODISCARD FilterLightSource Light() const noexcept final;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGFESpotLightElement, SVGElement>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFESpotLightElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFESpotLightElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
