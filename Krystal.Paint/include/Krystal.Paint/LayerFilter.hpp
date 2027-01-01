#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Paint/DropShadow.hpp"
#include "Krystal.Paint/FilterGraph.hpp"

namespace krys
{
  /// @brief What a layer does to what's drawn in it when it's composited: a colour matrix, a Gaussian blur,
  /// or a shadow cast beneath it.
  struct LayerFilter
  {
    enum class Kind : uint8
    {
      ColourMatrix,
      Blur,
      DropShadow,
    };

    friend consteval Kind MaxEnumValue(Kind) noexcept
    {
      return Kind::DropShadow;
    }

    Kind Type {Kind::ColourMatrix};
    /// @brief For `ColourMatrix`: four rows of five, applied to straight-alpha colours from 0 to 1 as SVG's
    /// `feColorMatrix` is: each row's last value is added. The result is clamped. With
    /// `MatrixOnPremultiplied`, it's applied to the premultiplied colours and gives premultiplied colours.
    Array<float, 20> Matrix {1.f, 0.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f,
                             0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f};
    bool MatrixOnPremultiplied {false};
    /// @brief For `ColourMatrix`: the colour space the matrix applies in. In linear sRGB, the colours are
    /// converted to linear light first, and the matrix's result is kept as it is.
    FilterColourSpace MatrixColourSpace {FilterColourSpace::SRGB};
    /// @brief For `Blur`: twice the standard deviation across and down, as CSS's blur radius is, in target
    /// pixels.
    SizeF BlurRadius {};
    /// @brief For `Blur`: what it reads past the bounds of the layer's clip: what's drawn there, or with
    /// another mode than `None`, the pixels inside again.
    FilterEdgeMode BlurEdgeMode {FilterEdgeMode::None};
    /// @brief For `DropShadow`: the shadow of what's drawn, its offset and blur in target pixels.
    krys::DropShadow Shadow {};

    KRYS_NODISCARD static LayerFilter ColourMatrix(const Array<float, 20> &matrix) noexcept
    {
      return {.Type = Kind::ColourMatrix, .Matrix = matrix};
    }

    /// @brief A luminance mask: alpha is the luminance of the premultiplied colour (so the luminance times
    /// the alpha), and the colour is black, as Skia's luma colour filter. The luminance is of the colour in
    /// @p colourSpace: linear sRGB for SVG's `color-interpolation: linearRGB`.
    KRYS_NODISCARD static LayerFilter
      LuminanceToAlpha(FilterColourSpace colourSpace = FilterColourSpace::SRGB) noexcept
    {
      return {.Type = Kind::ColourMatrix,
              .Matrix = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f,     0.f,     0.f,     0.f, 0.f,
                         0.f, 0.f, 0.f, 0.f, 0.f, 0.2125f, 0.7154f, 0.0721f, 0.f, 0.f},
              .MatrixOnPremultiplied = true,
              .MatrixColourSpace = colourSpace};
    }

    /// @brief A blur as even across as down.
    KRYS_NODISCARD static LayerFilter Blur(float blurRadius,
                                           FilterEdgeMode edgeMode = FilterEdgeMode::None) noexcept
    {
      return Blur(SizeF {blurRadius, blurRadius}, edgeMode);
    }

    KRYS_NODISCARD static LayerFilter Blur(SizeF blurRadius,
                                           FilterEdgeMode edgeMode = FilterEdgeMode::None) noexcept
    {
      return {.Type = Kind::Blur, .BlurRadius = blurRadius, .BlurEdgeMode = edgeMode};
    }

    KRYS_NODISCARD static LayerFilter DropShadow(const krys::DropShadow &shadow) noexcept
    {
      return {.Type = Kind::DropShadow, .Shadow = shadow};
    }

    KRYS_NODISCARD bool operator==(const LayerFilter &) const noexcept = default;
  };
}
