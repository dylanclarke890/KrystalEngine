#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Paint/FilterGraph.hpp"
#include "Krystal.Paint/LayerFilter.hpp"

namespace krys
{
  /// @brief One of CSS's filter functions (`blur()`, `drop-shadow()`, `grayscale()` and the rest), with its
  /// values: what's drawn passes through a list of them in order.
  /// @see https://drafts.csswg.org/filter-effects-1/#filter-functions
  struct FilterFunction
  {
    enum class Kind : uint8
    {
      Grayscale,
      Sepia,
      Saturate,
      HueRotate,
      Invert,
      Opacity,
      Brightness,
      Contrast,
      Blur,
      DropShadow,
    };

    friend consteval Kind MaxEnumValue(Kind) noexcept
    {
      return Kind::DropShadow;
    }

    Kind Type {Kind::Grayscale};
    /// @brief The colour functions' amount, 1 for 100% (`hue-rotate()`'s angle, in degrees); the blur's or
    /// the shadow's standard deviation, in pixels.
    double Amount {0};
    /// @brief `DropShadow`: where the shadow is, from what's drawn, in pixels.
    PointI Offset {};
    /// @brief `DropShadow`: the shadow's colour.
    Colour ShadowColour {};

    /// @brief A colour function (all but `Blur` and `DropShadow`) by @p amount.
    KRYS_NODISCARD static FilterFunction ColourFunction(Kind type, double amount) noexcept
    {
      return {.Type = type, .Amount = amount};
    }

    KRYS_NODISCARD static FilterFunction Blur(double standardDeviation) noexcept
    {
      return {.Type = Kind::Blur, .Amount = standardDeviation};
    }

    KRYS_NODISCARD static FilterFunction DropShadow(PointI offset, int32 standardDeviation,
                                                    Colour colour) noexcept
    {
      return {.Type = Kind::DropShadow,
              .Amount = static_cast<double>(standardDeviation),
              .Offset = offset,
              .ShadowColour = krys::move(colour)};
    }

    /// @brief `DropShadow`: the standard deviation, which is a whole number of pixels.
    KRYS_NODISCARD int32 ShadowStandardDeviation() const noexcept
    {
      return static_cast<int32>(Amount);
    }

    KRYS_NODISCARD bool operator==(const FilterFunction &) const noexcept = default;
  };

  /// @brief The amount of a colour function of @p type that leaves colours as they are: the initial value
  /// for interpolation, which a missing function in an interpolated list is.
  /// @see https://drafts.csswg.org/filter-effects-1/#interpolation-of-filter-functions
  KRYS_NODISCARD double IdentityAmount(FilterFunction::Kind type) noexcept;

  /// @brief Whether @p function leaves what's drawn as it is.
  KRYS_NODISCARD bool IsIdentity(const FilterFunction &function) noexcept;

  /// @brief Whether @p function can change a pixel's alpha.
  KRYS_NODISCARD bool AffectsOpacity(const FilterFunction &function) noexcept;

  /// @brief Whether a pixel's result under @p function can depend on other pixels (a blur or a shadow).
  KRYS_NODISCARD bool MovesPixels(const FilterFunction &function) noexcept;

  /// @brief The layer filter that applies @p function, its lengths scaled by @p scale, a blur reading @p
  /// blurEdgeMode past the layer's edges.
  KRYS_NODISCARD LayerFilter ToLayerFilter(const FilterFunction &function, float scale = 1.f,
                                           FilterEdgeMode blurEdgeMode = FilterEdgeMode::None) noexcept;
}
