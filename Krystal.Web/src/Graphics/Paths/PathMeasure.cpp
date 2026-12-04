#include "Krystal.Web/Graphics/Paths/PathMeasure.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Maths/Geometry/GeometryUtilities.hpp"
#include <cmath>

namespace krys::web
{
  namespace
  {
    /// @brief How much longer than its chord a piece of curve's control polygon can be for the piece to count
    /// as straight.
    constexpr float StraightnessTolerance = 0.00001f;

    /// @brief How many times in a row a curve's first half can be halved again.
    constexpr int32 MaxHalvings = 20;

    KRYS_NODISCARD float Distance(const PointF &from, const PointF &to) noexcept
    {
      return std::hypot(to.X() - from.X(), to.Y() - from.Y());
    }

    /// @brief The length of a Bézier curve's control polygon, which is at least the curve's.
    template <size_t N>
    KRYS_NODISCARD float PolygonLength(const std::array<PointF, N> &curve) noexcept
    {
      float length = 0;
      for (size_t i = 1; i < N; ++i)
      {
        length += Distance(curve[i - 1], curve[i]);
      }
      return length;
    }

    /// @brief Splits a Bézier curve in half by de Casteljau's construction: each round takes the midpoints
    /// of the last round's points, and the halves are the first and last point of each round.
    template <size_t N>
    KRYS_NODISCARD std::pair<std::array<PointF, N>, std::array<PointF, N>>
      Halve(const std::array<PointF, N> &curve) noexcept
    {
      std::array<PointF, N> first {};
      std::array<PointF, N> second {};
      std::array<PointF, N> round = curve;
      for (size_t size = N; size; --size)
      {
        first[N - size] = round[0];
        second[size - 1] = round[size - 1];
        for (size_t i = 0; i + 1 < size; ++i)
        {
          round[i] = MidPoint(round[i], round[i + 1]);
        }
      }
      return {first, second};
    }

    /// @brief Calls @p visit with each piece of @p curve that's nearly straight, in order, and its length,
    /// until it returns false.
    /// @return Whether every piece was visited.
    template <size_t N, typename F>
    bool ForEachStraightPiece(const std::array<PointF, N> &curve, int32 halvings, F &visit) noexcept
    {
      const float length = PolygonLength(curve);
      if (length - Distance(curve.front(), curve.back()) > StraightnessTolerance && halvings < MaxHalvings)
      {
        // Halving stops when it no longer changes the curve, at the limits of float precision.
        if (auto [first, second] = Halve(curve); first != curve && second != curve)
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

  bool PathMeasure::Add(const PathElement &element) noexcept
  {
    if (_found)
    {
      return true;
    }
    if (_awaitingDirection)
    {
      // The point stays at the start; the next element, measured on its own, gives the direction.
      PathMeasure next = *this;
      next.Measure(element);
      _found = next.Settle();
      _angle = next._angle;
      return _found;
    }
    Measure(element);
    return Settle();
  }

  void PathMeasure::Measure(const PathElement &element) noexcept
  {
    const auto &points = element.Points;
    switch (element.ElementType)
    {
      case PathElement::Type::MoveToPoint: _point = _subpathStart = _pieceStart = points[0]; break;
      case PathElement::Type::AddLineToPoint:
        _length += Distance(_point, points[0]);
        _point = points[0];
        break;
      case PathElement::Type::AddQuadCurveToPoint:
        MeasureCurve(std::array {_point, points[0], points[1]});
        break;
      case PathElement::Type::AddCurveToPoint:
        MeasureCurve(std::array {_point, points[0], points[1], points[2]});
        break;
      case PathElement::Type::CloseSubpath:
        _length += Distance(_point, _subpathStart);
        _point = _subpathStart;
        break;
    }
  }

  template <size_t N>
  void PathMeasure::MeasureCurve(const std::array<PointF, N> &curve) noexcept
  {
    // Its pieces are measured until the distance is passed, the last one measured being the one it's on.
    float curveLength = 0;
    auto visit = [&](const std::array<PointF, N> &piece, float length)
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
      const float angle = PointF(_point - _pieceStart).SlopeAngleRadians();
      const float back = *_distance - _length;
      _point.Move(back * std::cos(angle), back * std::sin(angle));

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
