#pragma once

#include "Krystal.Colour/ColourTypes.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"

namespace krys
{
  class AffineTransform;

  /// @brief A shadow cast by fills and strokes: a blurred, offset copy of each shape in one colour, drawn
  /// beneath it.
  struct DropShadow
  {
    /// @brief In the current coordinates, or in target pixels when shadows ignore transforms.
    SizeF Offset;
    /// @brief Twice the standard deviations of the Gaussian blur across and down, as CSS's shadow blur radius
    /// is, in the same coordinates as the offset; 0 for a sharp shadow.
    SizeF BlurRadius {};
    /// @brief sRGB with straight alpha; multiplied by the alpha of a solid paint.
    SRGBA<uint8> Colour {};

    /// @brief Whether the shadow shows at all: its colour isn't transparent.
    KRYS_NODISCARD constexpr bool IsVisible() const noexcept
    {
      return Colour.Resolved().Alpha > 0u;
    }

    /// @brief Whether the shadow shows and is blurred.
    KRYS_NODISCARD constexpr bool IsBlurred() const noexcept
    {
      return IsVisible() && !BlurRadius.IsZero();
    }

    /// @brief Whether the shadow shows beyond what casts it: it's blurred or moved.
    KRYS_NODISCARD constexpr bool HasOutsets() const noexcept
    {
      return IsBlurred() || (IsVisible() && !Offset.IsZero());
    }

    KRYS_NODISCARD constexpr bool operator==(const DropShadow &) const noexcept = default;
  };

  /// @brief A blur radius across and down (or the standard deviations) once mapped by the linear part of
  /// @p transform: exact when it keeps the axes along the axes (a scale, or a turn by a right angle), and
  /// otherwise the closest such blur, its spread along each axis kept. An even blur stays even when turned.
  KRYS_NODISCARD SizeF MapBlurRadius(const AffineTransform &transform, SizeF radius) noexcept;
}
