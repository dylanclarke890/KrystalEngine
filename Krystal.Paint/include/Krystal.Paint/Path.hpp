#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Maths/RotationDirection.hpp"
#include "Krystal.Maths/Vector.hpp"
#include "Krystal.Paint/WindRule.hpp"

namespace krys
{
  class AffineTransform;
  class RoundedRect;

  enum class PathVerb : uint8
  {
    /// @brief Starts a contour at one point.
    MoveTo,
    /// @brief A line to one point.
    LineTo,
    /// @brief A quadratic Bézier: a control point and an end point.
    QuadTo,
    /// @brief A cubic Bézier: two control points and an end point.
    CubicTo,
    /// @brief Closes the contour with a line back to its start; takes no points.
    Close,
  };

  /// @brief How many points a segment of @p verb adds: its control points, then its end point.
  KRYS_NODISCARD constexpr size_t PathVerbPointCount(PathVerb verb) noexcept
  {
    switch (verb)
    {
      case PathVerb::QuadTo:  return 2;
      case PathVerb::CubicTo: return 3;
      case PathVerb::Close:   return 0;
      default:                return 1;
    }
  }

  /// @brief One of a path's segments: its verb and the points it adds (none for `Close`).
  struct PathSegment
  {
    PathVerb Verb;
    Span<const Vec2f> Points;
  };

  /// @brief Steps through a path's segments.
  class PathSegmentIterator
  {
  private:
    const PathVerb *_verb {nullptr};
    const Vec2f *_points {nullptr};

  public:
    using value_type = PathSegment;
    using difference_type = std::ptrdiff_t;

    constexpr PathSegmentIterator() noexcept = default;

    constexpr PathSegmentIterator(const PathVerb *verb, const Vec2f *points) noexcept
        : _verb(verb), _points(points)
    {
    }

    KRYS_NODISCARD constexpr PathSegment operator*() const noexcept
    {
      return {*_verb, {_points, PathVerbPointCount(*_verb)}};
    }

    constexpr PathSegmentIterator &operator++() noexcept
    {
      _points += PathVerbPointCount(*_verb);
      ++_verb;
      return *this;
    }

    constexpr PathSegmentIterator operator++(int) noexcept
    {
      auto previous = *this;
      ++*this;
      return previous;
    }

    KRYS_NODISCARD constexpr bool operator==(const PathSegmentIterator &other) const noexcept
    {
      return _verb == other._verb;
    }
  };

  /// @brief A path's segments, in order.
  class PathSegments
  {
  private:
    PathSegmentIterator _begin;
    PathSegmentIterator _end;

  public:
    constexpr PathSegments(PathSegmentIterator begin, PathSegmentIterator end) noexcept
        : _begin(begin), _end(end)
    {
    }

    KRYS_NODISCARD constexpr PathSegmentIterator begin() const noexcept
    {
      return _begin;
    }

    KRYS_NODISCARD constexpr PathSegmentIterator end() const noexcept
    {
      return _end;
    }
  };

  /// @brief A 2D path: contours of lines and quadratic and cubic Béziers, in pixels with y pointing down.
  ///
  /// A segment added without a current point starts a contour at its first point. Filling closes every
  /// contour, whether or not it ends with `Close`.
  class Path
  {
  private:
    // Inline room for a rounded rect (10 verbs and 17 points), so most paths don't allocate.
    SmallList<PathVerb, 12> _verbs;
    SmallList<Vec2f, 17> _points;
    Vec2f _contourStart;
    bool _hasCurrentPoint {false};

  public:
    void MoveTo(Vec2f point) noexcept;

    void LineTo(Vec2f point) noexcept;

    void QuadTo(Vec2f control, Vec2f end) noexcept;

    void CubicTo(Vec2f control1, Vec2f control2, Vec2f end) noexcept;

    /// @brief Closes the current contour; the current point moves back to its start.
    void Close() noexcept;

    /// @brief Adds a closed contour around a rect, clockwise on screen.
    void AddRect(const RectF &rect) noexcept;

    /// @brief Adds a closed contour around a rect with elliptical corners, clockwise on screen.
    /// @param radii The x and y radius of the top-left, top-right, bottom-right and bottom-left corners.
    /// Negative radii are treated as zero, and radii that don't fit are scaled down together until they do,
    /// as CSS does for `border-radius`.
    void AddRoundedRect(const RectF &rect, const Array<Vec2f, 4> &radii) noexcept;

    /// @brief Adds a closed contour around a rounded rect, as the overload taking its rect and radii does.
    void AddRoundedRect(const RoundedRect &rect) noexcept;

    /// @brief Adds a closed contour around an ellipse, clockwise on screen.
    void AddEllipse(Vec2f centre, Vec2f radii) noexcept;

    /// @brief Adds an elliptical arc from `startAngle` to `endAngle` (radians, from the x axis, increasing
    /// clockwise on screen), as cubics. A line joins the current point to the arc's start, if there is one.
    /// A sweep of a full turn or more draws the whole ellipse.
    /// @param rotation How far the ellipse is turned about its centre, clockwise on screen, in radians.
    void AddArc(Vec2f centre, Vec2f radii, float startAngle, float endAngle,
                RotationDirection direction = RotationDirection::Clockwise, float rotation = 0.f) noexcept;

    /// @brief Adds a circular arc of `radius` touching the line from the current point to `corner` and the
    /// line from `corner` to `end`, joined to the current point by a line, as the canvas `arcTo` draws it.
    /// Without a current point it moves to `corner`; when the lines don't turn or `radius` is 0, it draws a
    /// line to it.
    void AddArcTo(Vec2f corner, Vec2f end, float radius) noexcept;

    /// @brief Adds `path`'s contours, moved by `offset`.
    void AddPath(const Path &path, Vec2f offset = {}) noexcept;

    /// @brief Maps every point by `transform`.
    void Transform(const AffineTransform &transform) noexcept;

    void Clear() noexcept;

    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      return _verbs.empty();
    }

    KRYS_NODISCARD Span<const PathVerb> Verbs() const noexcept
    {
      return _verbs;
    }

    /// @brief Every verb's points, in order.
    KRYS_NODISCARD Span<const Vec2f> Points() const noexcept
    {
      return _points;
    }

    /// @brief Each verb with its points.
    KRYS_NODISCARD PathSegments Segments() const noexcept
    {
      return {{_verbs.data(), _points.data()},
              {_verbs.data() + _verbs.size(), _points.data() + _points.size()}};
    }

    /// @brief Where the next segment starts: the last point, or after `Close` the closed contour's start;
    /// none for an empty path.
    KRYS_NODISCARD Maybe<Vec2f> CurrentPoint() const noexcept;

    /// @brief Whether `point` is inside the path filled with `rule`, its curves flattened as the rasteriser
    /// flattens them.
    KRYS_NODISCARD bool Contains(Vec2f point, WindRule rule = WindRule::NonZero) const noexcept;

    /// @brief The bounds of every point, control points included, which contain the path; empty for an
    /// empty path.
    KRYS_NODISCARD RectF FastBoundingRect() const noexcept;

    /// @brief The exact bounds of what the path draws: its lines and curves, a curve to its furthest extent
    /// rather than its control points. A move that nothing's drawn from doesn't count, unless nothing is
    /// drawn at all, when it's an empty rect at the current point (or empty for an empty path).
    KRYS_NODISCARD RectF BoundingRect() const noexcept;

    KRYS_NODISCARD bool operator==(const Path &other) const noexcept;

  private:
    /// @brief Starts a contour at `point` if there's no current point.
    void EnsureContour(Vec2f point) noexcept;
  };
}
