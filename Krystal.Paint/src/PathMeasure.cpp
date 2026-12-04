#include "Krystal.Paint/PathMeasure.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Paint/Path.hpp"
#include <cmath>
#include <numeric>
#include <utility>

namespace krys
{
  namespace
  {
    /// @brief How much longer than its chord a piece of curve's control polygon can be for the piece to count
    /// as straight.
    constexpr float StraightnessTolerance = 0.00001f;

    /// @brief How many times in a row a curve's first half can be halved again.
    constexpr int32 MaxHalvings = 20;

    KRYS_NODISCARD float MeasuredDistance(Vec2f from, Vec2f to) noexcept
    {
      return std::hypot(to.x - from.x, to.y - from.y);
    }

    KRYS_NODISCARD bool SamePoints(Vec2f a, Vec2f b) noexcept
    {
      return a.x == b.x && a.y == b.y;
    }

    /// @brief The length of a Bézier curve's control polygon, which is at least the curve's.
    template <size_t N>
    KRYS_NODISCARD float PolygonLength(const Array<Vec2f, N> &curve) noexcept
    {
      float length = 0;
      for (size_t i = 1; i < N; ++i)
      {
        length += MeasuredDistance(curve[i - 1], curve[i]);
      }
      return length;
    }

    template <size_t N>
    KRYS_NODISCARD bool SameCurves(const Array<Vec2f, N> &a, const Array<Vec2f, N> &b) noexcept
    {
      for (size_t i = 0; i < N; ++i)
      {
        if (!SamePoints(a[i], b[i]))
        {
          return false;
        }
      }
      return true;
    }

    /// @brief Splits a Bézier curve in half by de Casteljau's construction: each round takes the midpoints
    /// of the last round's points, and the halves are the first and last point of each round.
    template <size_t N>
    KRYS_NODISCARD std::pair<Array<Vec2f, N>, Array<Vec2f, N>> Halve(const Array<Vec2f, N> &curve) noexcept
    {
      Array<Vec2f, N> first {};
      Array<Vec2f, N> second {};
      Array<Vec2f, N> round = curve;
      for (size_t size = N; size; --size)
      {
        first[N - size] = round[0];
        second[size - 1] = round[size - 1];
        for (size_t i = 0; i + 1 < size; ++i)
        {
          round[i] = {std::midpoint(round[i].x, round[i + 1].x), std::midpoint(round[i].y, round[i + 1].y)};
        }
      }
      return {first, second};
    }

    /// @brief Calls @p visit with each piece of @p curve that's nearly straight, in order, and its length,
    /// until it returns false.
    /// @return Whether every piece was visited.
    template <size_t N, typename F>
    bool ForEachStraightPiece(const Array<Vec2f, N> &curve, int32 halvings, F &visit) noexcept
    {
      const float length = PolygonLength(curve);
      if (length - MeasuredDistance(curve.front(), curve.back()) > StraightnessTolerance
          && halvings < MaxHalvings)
      {
        // Halving stops when it no longer changes the curve, at the limits of float precision.
        if (auto [first, second] = Halve(curve); !SameCurves(first, curve) && !SameCurves(second, curve))
        {
          // Only the first half counts toward the limit: the second is measured after it.
          return ForEachStraightPiece(first, halvings + 1, visit)
                 && ForEachStraightPiece(second, halvings, visit);
        }
      }
      return visit(curve, length);
    }
  }

  PathMeasure::PathMeasure(float distance) noexcept : _distance(distance)
  {
  }

  bool PathMeasure::Add(const Path &path) noexcept
  {
    for (const auto [verb, points] : path.Segments())
    {
      if (_found)
      {
        break;
      }
      switch (verb)
      {
        case PathVerb::MoveTo:  (void)MoveTo(points[0]); break;
        case PathVerb::LineTo:  (void)LineTo(points[0]); break;
        case PathVerb::QuadTo:  (void)QuadTo(points[0], points[1]); break;
        case PathVerb::CubicTo: (void)CubicTo(points[0], points[1], points[2]); break;
        case PathVerb::Close:   (void)Close(); break;
      }
    }
    return _found;
  }

  bool PathMeasure::MoveTo(Vec2f point) noexcept
  {
    return Advance([point](PathMeasure &measure)
                   { measure._point = measure._contourStart = measure._pieceStart = point; });
  }

  bool PathMeasure::LineTo(Vec2f point) noexcept
  {
    return Advance(
      [point](PathMeasure &measure)
      {
        measure._length += MeasuredDistance(measure._point, point);
        measure._point = point;
      });
  }

  bool PathMeasure::QuadTo(Vec2f control, Vec2f end) noexcept
  {
    return Advance([control, end](PathMeasure &measure)
                   { measure.MeasureCurve(Array<Vec2f, 3> {measure._point, control, end}); });
  }

  bool PathMeasure::CubicTo(Vec2f control1, Vec2f control2, Vec2f end) noexcept
  {
    return Advance([control1, control2, end](PathMeasure &measure)
                   { measure.MeasureCurve(Array<Vec2f, 4> {measure._point, control1, control2, end}); });
  }

  bool PathMeasure::Close() noexcept
  {
    return Advance(
      [](PathMeasure &measure)
      {
        measure._length += MeasuredDistance(measure._point, measure._contourStart);
        measure._point = measure._contourStart;
      });
  }

  template <typename F>
  bool PathMeasure::Advance(const F &measure) noexcept
  {
    if (_found)
    {
      return true;
    }
    if (_awaitingDirection)
    {
      // The point stays at the start; the next segment, measured on its own, gives the direction.
      PathMeasure next = *this;
      measure(next);
      _found = next.Settle();
      _angle = next._angle;
      return _found;
    }
    measure(*this);
    return Settle();
  }

  template <size_t N>
  void PathMeasure::MeasureCurve(const Array<Vec2f, N> &curve) noexcept
  {
    // Its pieces are measured until the distance is passed, the last one measured being the one it's on.
    float curveLength = 0;
    auto visit = [&](const Array<Vec2f, N> &piece, float length)
    {
      curveLength += length;
      _pieceStart = piece.front();
      _point = piece.back();
      return !_distance || _length + curveLength <= *_distance;
    };
    (void)ForEachStraightPiece(curve, 0, visit);
    _length += curveLength;
  }

  bool PathMeasure::Settle() noexcept
  {
    if (!_distance)
    {
      return false;
    }
    if (_length >= *_distance)
    {
      // Back along the last piece to the distance (or on, before the start).
      const float angle = std::atan2(_point.y - _pieceStart.y, _point.x - _pieceStart.x);
      const float back = *_distance - _length;
      _point.x += back * std::cos(angle);
      _point.y += back * std::sin(angle);

      // At the very start, the path's direction is where it goes next.
      if (!_awaitingDirection && !*_distance)
      {
        _awaitingDirection = true;
      }
      else
      {
        _found = true;
        _angle = rad2deg(angle);
      }
    }
    _pieceStart = _point;
    return _found;
  }
}
