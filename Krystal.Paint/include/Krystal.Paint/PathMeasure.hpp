#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Vector.hpp"

namespace krys
{
  class Path;

  /// @brief Measures a path from its segments, fed in order: its length, or the point and direction a
  /// distance along it.
  /// @note Curves are measured by halving them until each piece is close enough to a straight line.
  class PathMeasure final
  {
  private:
    /// @brief The distance to find the point at, or nothing when measuring the whole path.
    Maybe<float> _distance;
    float _length {0};
    Vec2f _point {};
    Vec2f _contourStart {};
    /// @brief Where the last (straight) piece measured started, for its direction.
    Vec2f _pieceStart {};
    float _angle {0};
    bool _found {false};
    /// @brief Whether the distance is the path's very start, where the direction comes from what follows.
    bool _awaitingDirection {false};

  public:
    /// @brief Measures the whole path.
    PathMeasure() noexcept = default;

    /// @brief Finds the point @p distance along the path. Before the start (a negative distance) it's on the
    /// line back from the start; past the end it's not found.
    explicit PathMeasure(float distance) noexcept;

    /// @brief Measures @p path's segments, after any already measured.
    /// @return Whether the point at the distance has been found.
    bool Add(const Path &path) noexcept;

    /// @brief Measures the next segment; once the point at the distance is found, segments are ignored.
    /// @return Whether the point at the distance has been found.
    bool MoveTo(Vec2f point) noexcept;

    bool LineTo(Vec2f point) noexcept;

    bool QuadTo(Vec2f control, Vec2f end) noexcept;

    bool CubicTo(Vec2f control1, Vec2f control2, Vec2f end) noexcept;

    bool Close() noexcept;

    /// @brief The length measured, which is the whole path's unless measuring stopped at the distance.
    KRYS_NODISCARD float Length() const noexcept
    {
      return _length;
    }

    KRYS_NODISCARD bool Found() const noexcept
    {
      return _found;
    }

    /// @brief The point at the distance once found, otherwise where the path got to.
    KRYS_NODISCARD Vec2f Point() const noexcept
    {
      return _point;
    }

    /// @brief The path's direction at the distance, in degrees clockwise from the x-axis, once found.
    KRYS_NODISCARD float Angle() const noexcept
    {
      return _angle;
    }

  private:
    /// @brief Measures a segment with @p measure, which moves a measure along it.
    template <typename F>
    bool Advance(const F &measure) noexcept;

    template <size_t N>
    void MeasureCurve(const Array<Vec2f, N> &curve) noexcept;

    /// @brief Checks whether the distance has been reached, by the piece just measured.
    bool Settle() noexcept;
  };
}
