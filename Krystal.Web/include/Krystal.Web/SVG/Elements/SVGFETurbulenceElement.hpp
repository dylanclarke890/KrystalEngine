#pragma once

#include "Krystal.Web/Graphics/Filters/FilterPrimitiveTypes.hpp"
#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"

namespace krys::web
{
  template <>
  struct svg::PropertyTraits<StitchType>
  {
    KRYS_NODISCARD static uint32 HighestEnumValue() noexcept
    {
      return ToUnderlying(StitchType::NoStitch);
    }

    KRYS_NODISCARD static DOMString ToString(StitchType value) noexcept
    {
      switch (value)
      {
        case StitchType::Unknown:  return {};
        case StitchType::Stitch:   return u8"stitch";
        case StitchType::NoStitch: return u8"noStitch";
      }
      krys_assert_msg(false, "Not reached");
      return {};
    }

    KRYS_NODISCARD static StitchType FromString(SVGElement &, DOMStringView value) noexcept
    {
      if (value == u8"stitch")
      {
        return StitchType::Stitch;
      }
      if (value == u8"noStitch")
      {
        return StitchType::NoStitch;
      }
      return StitchType::Unknown;
    }
  };

  template <>
  struct svg::PropertyTraits<TurbulenceType>
  {
    KRYS_NODISCARD static uint32 HighestEnumValue() noexcept
    {
      return ToUnderlying(TurbulenceType::Turbulence);
    }

    KRYS_NODISCARD static DOMString ToString(TurbulenceType value) noexcept
    {
      switch (value)
      {
        case TurbulenceType::Unknown:      return {};
        case TurbulenceType::FractalNoise: return u8"fractalNoise";
        case TurbulenceType::Turbulence:   return u8"turbulence";
      }
      krys_assert_msg(false, "Not reached");
      return {};
    }

    KRYS_NODISCARD static TurbulenceType FromString(SVGElement &, DOMStringView value) noexcept
    {
      if (value == u8"fractalNoise")
      {
        return TurbulenceType::FractalNoise;
      }
      if (value == u8"turbulence")
      {
        return TurbulenceType::Turbulence;
      }
      return TurbulenceType::Unknown;
    }
  };

  /// @brief The `<feTurbulence>` element: Perlin turbulence or fractal noise.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFETurbulenceElement
  class SVGFETurbulenceElement final : public SVGFilterPrimitiveStandardAttributes
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFETurbulenceElement);

  private:
    Ref<SVGAnimatedNumber> _baseFrequencyX;
    Ref<SVGAnimatedNumber> _baseFrequencyY;
    Ref<SVGAnimatedInteger> _numOctaves;
    Ref<SVGAnimatedNumber> _seed;
    Ref<SVGAnimatedEnumeration> _stitchTiles;
    Ref<SVGAnimatedEnumeration> _type;

  public:
    enum : uint16
    {
      SVG_TURBULENCE_TYPE_UNKNOWN = ToUnderlying(TurbulenceType::Unknown),
      SVG_TURBULENCE_TYPE_FRACTALNOISE = ToUnderlying(TurbulenceType::FractalNoise),
      SVG_TURBULENCE_TYPE_TURBULENCE = ToUnderlying(TurbulenceType::Turbulence),
    };

    enum : uint16
    {
      SVG_STITCHTYPE_UNKNOWN = ToUnderlying(StitchType::Unknown),
      SVG_STITCHTYPE_STITCH = ToUnderlying(StitchType::Stitch),
      SVG_STITCHTYPE_NOSTITCH = ToUnderlying(StitchType::NoStitch),
    };

    explicit SVGFETurbulenceElement(Document &document) noexcept;

#pragma region SVGFETurbulenceElement

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeturbulenceelement-basefrequencyx
    KRYS_NODISCARD SVGAnimatedNumber &BaseFrequencyXAnimated() noexcept
    {
      return *_baseFrequencyX;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeturbulenceelement-basefrequencyy
    KRYS_NODISCARD SVGAnimatedNumber &BaseFrequencyYAnimated() noexcept
    {
      return *_baseFrequencyY;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeturbulenceelement-numoctaves
    KRYS_NODISCARD SVGAnimatedInteger &NumOctavesAnimated() noexcept
    {
      return *_numOctaves;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeturbulenceelement-seed
    KRYS_NODISCARD SVGAnimatedNumber &SeedAnimated() noexcept
    {
      return *_seed;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeturbulenceelement-stitchtiles
    KRYS_NODISCARD SVGAnimatedEnumeration &StitchTilesAnimated() noexcept
    {
      return *_stitchTiles;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeturbulenceelement-type
    KRYS_NODISCARD SVGAnimatedEnumeration &TypeAnimated() noexcept
    {
      return *_type;
    }

#pragma endregion

    KRYS_NODISCARD float BaseFrequencyX() const noexcept
    {
      return _baseFrequencyX->CurrentValue();
    }

    KRYS_NODISCARD float BaseFrequencyY() const noexcept
    {
      return _baseFrequencyY->CurrentValue();
    }

    KRYS_NODISCARD int32 NumOctaves() const noexcept
    {
      return _numOctaves->CurrentValue();
    }

    KRYS_NODISCARD float Seed() const noexcept
    {
      return _seed->CurrentValue();
    }

    KRYS_NODISCARD StitchType StitchTiles() const noexcept
    {
      return _stitchTiles->CurrentValue<StitchType>();
    }

    KRYS_NODISCARD TurbulenceType GetType() const noexcept
    {
      return _type->CurrentValue<TurbulenceType>();
    }

    using PropertyRegistry =
      svg::PropertyOwnerRegistry<SVGFETurbulenceElement, SVGFilterPrimitiveStandardAttributes>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    KRYS_NODISCARD Maybe<FilterPrimitive::Effect>
      CreateFilterPrimitive(const GraphicsContext &destinationContext) const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFETurbulenceElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFETurbulenceElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
