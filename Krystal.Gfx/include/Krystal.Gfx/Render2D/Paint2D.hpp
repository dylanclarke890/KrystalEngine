#pragma once

#include "Krystal.Colour/AlphaPremultiplication.hpp"
#include "Krystal.Colour/ColourTypes.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Gfx/Handles.hpp"
#include "Krystal.Gfx/Render2D/AffineTransformFloats.hpp"
#include "Krystal.Gfx/Sampler.hpp"
#include "Krystal.Maths/Vector.hpp"
#include "Krystal.Paint/Gradient.hpp"
#include "Krystal.Paint/InterpolationQuality.hpp"
#include "Krystal.Paint/PatternTiling.hpp"

namespace krys
{
  class Colour;
}

namespace krys::gfx
{
  /// @brief An image repeated over what it paints: the whole texture is one tile.
  struct ImagePattern2D
  {
    TextureHandle Texture {};
    /// @brief How the texture, the whole of which is the tile, is laid out.
    PatternTiling Tiling {};
    /// @brief Not interpolating samples the nearest texel; every other quality filters linearly.
    InterpolationQuality Interpolation {InterpolationQuality::Default};
    /// @brief Whether the texture's colours are already multiplied by their alpha.
    AlphaPremultiplication Alpha {AlphaPremultiplication::Premultiplied};
    /// @brief Multiplies the pattern's alpha, from 0 to 1.
    float Opacity {1.f};
  };

  /// @brief What a fill or stroke paints with: a colour, a gradient or a repeated image.
  /// @attention A gradient or pattern paint refers to its gradient or pattern rather than copying it, so it
  /// must outlive the paint; a draw is done with it once the call returns.
  class Paint2D
  {
    SRGBA<uint8> _colour {};
    const Gradient *_gradient {nullptr};
    AffineTransform _gradientSpace {};
    float _gradientOpacity {1.f};
    const ImagePattern2D *_pattern {nullptr};

  public:
    /// @brief A solid colour, sRGB with straight alpha.
    constexpr Paint2D(SRGBA<uint8> colour) noexcept : _colour(colour)
    {
    }

    /// @brief A solid colour, converted to 8-bit sRGB (clamping to its gamut), its alpha multiplied by @p
    /// opacity (from 0 to 1). An invalid colour is transparent.
    explicit Paint2D(const Colour &colour, float opacity = 1.f) noexcept;

    /// @brief A gradient, its coordinates mapped into the draw's by `gradientSpace`, its alpha multiplied by
    /// `opacity` (from 0 to 1).
    constexpr Paint2D(const Gradient &gradient, const AffineTransform &gradientSpace = {},
                      float opacity = 1.f) noexcept
        : _gradient(&gradient), _gradientSpace(gradientSpace), _gradientOpacity(opacity)
    {
    }

    /// @brief An image repeated as `pattern` lays it out.
    constexpr Paint2D(const ImagePattern2D &pattern) noexcept : _pattern(&pattern)
    {
    }

    KRYS_NODISCARD constexpr SRGBA<uint8> GetColour() const noexcept
    {
      return _colour;
    }

    /// @brief The gradient, or null for a solid colour.
    KRYS_NODISCARD constexpr const Gradient *GetGradient() const noexcept
    {
      return _gradient;
    }

    /// @brief The repeated image, or null for a colour or gradient.
    KRYS_NODISCARD constexpr const ImagePattern2D *GetPattern() const noexcept
    {
      return _pattern;
    }

    /// @brief Maps the gradient's coordinates into the coordinates of the draw it paints.
    KRYS_NODISCARD constexpr const AffineTransform &GetGradientSpace() const noexcept
    {
      return _gradientSpace;
    }

    /// @brief What the gradient's alpha is multiplied by, from 0 to 1.
    KRYS_NODISCARD constexpr float GetGradientOpacity() const noexcept
    {
      return _gradientOpacity;
    }
  };
}
