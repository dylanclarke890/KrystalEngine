/*
 * Copyright (C) 2004, 2005, 2007 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005, 2006 Rob Buis <buis@kde.org>
 * Copyright (C) 2018-2022 Apple Inc. All rights reserved.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#pragma once

#include "Krystal.Web/Graphics/Filters/FETurbulence.hpp"
#include "Krystal.Web/Svg/SVGFilterPrimitiveStandardAttributes.hpp"

namespace krys::web
{
  enum SVGStitchOptions : uint8
  {
    SVG_STITCHTYPE_UNKNOWN = 0,
    SVG_STITCHTYPE_STITCH = 1,
    SVG_STITCHTYPE_NOSTITCH = 2,
  };

  template <>
  struct SVGPropertyTraits<SVGStitchOptions>
  {
    KRYS_NODISCARD static uint32 HighestEnumValue() noexcept
    {
      return SVG_STITCHTYPE_NOSTITCH;
    }

    KRYS_NODISCARD static DOMString ToString(SVGStitchOptions type) noexcept
    {
      switch (type)
      {
        case SVG_STITCHTYPE_UNKNOWN:  return {};
        case SVG_STITCHTYPE_STITCH:   return u8"stitch";
        case SVG_STITCHTYPE_NOSTITCH: return u8"noStitch";
      }

      krys_assert_msg(false, "Not reached");
      return {};
    }

    KRYS_NODISCARD static SVGStitchOptions FromString(SVGElement &, DOMStringView value) noexcept
    {
      if (value == u8"stitch")
      {
        return SVG_STITCHTYPE_STITCH;
      }
      if (value == u8"noStitch")
      {
        return SVG_STITCHTYPE_NOSTITCH;
      }
      return SVG_STITCHTYPE_UNKNOWN;
    }
  };

  template <>
  struct SVGPropertyTraits<TurbulenceType>
  {
    KRYS_NODISCARD static uint32 HighestEnumValue() noexcept
    {
      return static_cast<uint32>(TurbulenceType::Turbulence);
    }

    KRYS_NODISCARD static DOMString ToString(TurbulenceType type) noexcept
    {
      switch (type)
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

  /// @brief The `<feTurbulence>` element: Perlin noise.
  /// @see https://drafts.fxtf.org/filter-effects/#InterfaceSVGFETurbulenceElement
  class SVGFETurbulenceElement final : public SVGFilterPrimitiveStandardAttributes
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFETurbulenceElement);

    constexpr static int32 InitialOctavesValue = 1;

  private:
    Ref<SVGAnimatedNumber> _baseFrequencyX;
    Ref<SVGAnimatedNumber> _baseFrequencyY;
    Ref<SVGAnimatedInteger> _numOctaves;
    Ref<SVGAnimatedNumber> _seed;
    Ref<SVGAnimatedEnumeration> _stitchTiles;
    Ref<SVGAnimatedEnumeration> _type;

  public:
    explicit SVGFETurbulenceElement(Document &document) noexcept;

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

    KRYS_NODISCARD SVGStitchOptions StitchTiles() const noexcept
    {
      return _stitchTiles->CurrentValue<SVGStitchOptions>();
    }

    KRYS_NODISCARD TurbulenceType GetType() const noexcept
    {
      return _type->CurrentValue<TurbulenceType>();
    }

    KRYS_NODISCARD SVGAnimatedNumber &BaseFrequencyXAnimated() noexcept
    {
      return *_baseFrequencyX;
    }

    KRYS_NODISCARD SVGAnimatedNumber &BaseFrequencyYAnimated() noexcept
    {
      return *_baseFrequencyY;
    }

    KRYS_NODISCARD SVGAnimatedInteger &NumOctavesAnimated() noexcept
    {
      return *_numOctaves;
    }

    KRYS_NODISCARD SVGAnimatedNumber &SeedAnimated() noexcept
    {
      return *_seed;
    }

    KRYS_NODISCARD SVGAnimatedEnumeration &StitchTilesAnimated() noexcept
    {
      return *_stitchTiles;
    }

    KRYS_NODISCARD SVGAnimatedEnumeration &TypeAnimated() noexcept
    {
      return *_type;
    }

    using PropertyRegistry =
      SVGPropertyOwnerRegistry<SVGFETurbulenceElement, SVGFilterPrimitiveStandardAttributes>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    bool SetFilterEffectAttribute(FilterEffect &effect, const QualifiedName &attributeName) noexcept final;

    KRYS_NODISCARD RefPtr<FilterEffect>
      CreateFilterEffect(const FilterEffectVector &inputs,
                         const GraphicsContext &destinationContext) const noexcept final;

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
