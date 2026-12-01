#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Paint/Gradient2D.hpp"

/// @brief Gradient stops flattened for the shader.
namespace krys::gfx::detail
{
  /// @brief The most flattened stops a gradient has.
  constexpr uint32 MaxGradientStops = 256u;
  /// @brief How far flattened colours may be from the interpolated ones, per channel: a quarter of a step.
  constexpr float GradientTolerance = 0.25f / 255.f;

  /// @brief A flattened stop: the colour, premultiplied sRGB-encoded values from 0 to 1, is mixed linearly
  /// with the next stop's.
  struct FlatGradientStop
  {
    float Offset {0.f};
    Array<float, 4> Colour {};

    constexpr bool operator==(const FlatGradientStop &) const noexcept = default;
  };

  /// @brief Flattens the gradient's stops into stops that are linear in premultiplied encoded sRGB, within
  /// `GradientTolerance` of the gradient's own interpolation, and at most `MaxGradientStops` of them (the
  /// tolerance grows until they fit). Empty when the gradient has no stops.
  void FlattenGradientStops(const Gradient2D &gradient, List<FlatGradientStop> &stops) noexcept;

  /// @brief The flattened stops' colour at `offset`, padded past their ends; at a hard stop, the later one's.
  KRYS_NODISCARD Array<float, 4> EvaluateFlatStops(const List<FlatGradientStop> &stops,
                                                   float offset) noexcept;

  /// @brief The flattened stops' average colour over 0 to 1.
  KRYS_NODISCARD Array<float, 4> AverageFlatStops(const List<FlatGradientStop> &stops) noexcept;
}
