#pragma once

#include "Krystal.Colour/ColourInterpolationMethod.hpp"
#include "Krystal.Colour/ColourTypes.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Paint/GradientSpreadMethod.hpp"

namespace krys
{
  /// @brief A gradient along the line from `Point0` (offset 0) to `Point1` (offset 1).
  struct LinearGradient
  {
    PointF Point0;
    PointF Point1;

    KRYS_NODISCARD bool operator==(const LinearGradient &) const noexcept = default;
  };

  /// @brief A gradient between two circles: offset 0 is the circle at `Point0` with `StartRadius`, offset 1
  /// the one at `Point1` with `EndRadius`, and each offset between is the circle between them. Where circles
  /// overlap, the one with the largest offset shows; where none reaches, nothing does.
  struct RadialGradient
  {
    PointF Point0;
    PointF Point1;
    float StartRadius {0.f};
    float EndRadius {0.f};
    /// @brief For an elliptical gradient, its width over its height: the circles are squashed vertically
    /// about `Point0`.
    float AspectRatio {1.f};

    KRYS_NODISCARD bool operator==(const RadialGradient &) const noexcept = default;
  };

  /// @brief A gradient around `Point0`, clockwise from `AngleRadians` (0 points up) all the way round.
  struct ConicGradient
  {
    PointF Point0;
    float AngleRadians {0.f};

    KRYS_NODISCARD bool operator==(const ConicGradient &) const noexcept = default;
  };

  struct GradientStop
  {
    /// @brief Where the stop is, from 0 to 1.
    float Offset {0.f};
    /// @brief Straight alpha; components outside 0 to 1 hold colours outside sRGB until they're interpolated.
    ExtendedSRGBA<float> Colour {};

    KRYS_NODISCARD bool operator==(const GradientStop &) const noexcept = default;
  };

  /// @brief A gradient for `Paint2D`: a shape, colour stops, how it carries on past its ends and how its
  /// colours are interpolated.
  ///
  /// Stops are sorted by offset, keeping the order of stops at the same offset (a hard stop), and offsets are
  /// clamped to 0 to 1. Before the first stop and after the last, their colours carry on.
  struct Gradient
  {
    Variant<LinearGradient, RadialGradient, ConicGradient> Shape {LinearGradient {}};
    List<GradientStop> Stops;
    GradientSpreadMethod Spread {GradientSpreadMethod::Pad};
    ColourInterpolationMethod Interpolation {.ColourSpace = ColourInterpolationMethod::SRGB {},
                                             .AlphaPremultiplication = AlphaPremultiplication::Premultiplied};

    /// @brief Whether the shape has no extent: a line between equal points, or circles with equal centres and
    /// radii.
    KRYS_NODISCARD bool IsZeroSize() const noexcept;

    KRYS_NODISCARD bool operator==(const Gradient &) const noexcept = default;
  };
}
