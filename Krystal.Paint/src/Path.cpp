#include "Krystal.Paint/Path.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Paint/PathFlattening.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace krys
{
  namespace
  {
    /// @brief How far along the tangents a cubic's control points sit to approximate a quarter of an ellipse.
    constexpr float QuarterArcControl = 0.5522847498f;
  }

  void Path::MoveTo(Vec2f point) noexcept
  {
    _verbs.push_back(PathVerb::MoveTo);
    _points.push_back(point);
    _contourStart = point;
    _hasCurrentPoint = true;
  }

  void Path::LineTo(Vec2f point) noexcept
  {
    EnsureContour(point);
    _verbs.push_back(PathVerb::LineTo);
    _points.push_back(point);
  }

  void Path::QuadTo(Vec2f control, Vec2f end) noexcept
  {
    EnsureContour(control);
    _verbs.push_back(PathVerb::QuadTo);
    _points.push_back(control);
    _points.push_back(end);
  }

  void Path::CubicTo(Vec2f control1, Vec2f control2, Vec2f end) noexcept
  {
    EnsureContour(control1);
    _verbs.push_back(PathVerb::CubicTo);
    _points.push_back(control1);
    _points.push_back(control2);
    _points.push_back(end);
  }

  void Path::Close() noexcept
  {
    if (!_hasCurrentPoint || _verbs.back() == PathVerb::Close)
    {
      return;
    }
    _verbs.push_back(PathVerb::Close);
    // The next segment continues from the contour's start, in a new contour.
    _hasCurrentPoint = false;
  }

  void Path::AddRect(const RectF &rect) noexcept
  {
    MoveTo({rect.X(), rect.Y()});
    LineTo({rect.X() + rect.Width(), rect.Y()});
    LineTo({rect.X() + rect.Width(), rect.Y() + rect.Height()});
    LineTo({rect.X(), rect.Y() + rect.Height()});
    Close();
  }

  void Path::AddRoundedRect(const RectF &rect, const Array<Vec2f, 4> &radii) noexcept
  {
    Array<Vec2f, 4> r {};
    for (size_t i = 0u; i < 4u; ++i)
    {
      r[i] = {std::max(radii[i].x, 0.f), std::max(radii[i].y, 0.f)};
    }

    float scale = 1.f;
    auto fit = [&](float length, float a, float b)
    {
      if (a + b > length)
      {
        scale = std::min(scale, length / (a + b));
      }
    };
    fit(rect.Width(), r[0].x, r[1].x);
    fit(rect.Width(), r[3].x, r[2].x);
    fit(rect.Height(), r[0].y, r[3].y);
    fit(rect.Height(), r[1].y, r[2].y);
    for (auto &radius : r)
    {
      radius = {radius.x * scale, radius.y * scale};
    }

    const float left = rect.X();
    const float top = rect.Y();
    const float right = rect.X() + rect.Width();
    const float bottom = rect.Y() + rect.Height();
    const float k = QuarterArcControl;

    MoveTo({left + r[0].x, top});
    LineTo({right - r[1].x, top});
    if (r[1].x > 0.f && r[1].y > 0.f)
    {
      CubicTo({right - r[1].x * (1.f - k), top}, {right, top + r[1].y * (1.f - k)}, {right, top + r[1].y});
    }
    LineTo({right, bottom - r[2].y});
    if (r[2].x > 0.f && r[2].y > 0.f)
    {
      CubicTo({right, bottom - r[2].y * (1.f - k)}, {right - r[2].x * (1.f - k), bottom},
              {right - r[2].x, bottom});
    }
    LineTo({left + r[3].x, bottom});
    if (r[3].x > 0.f && r[3].y > 0.f)
    {
      CubicTo({left + r[3].x * (1.f - k), bottom}, {left, bottom - r[3].y * (1.f - k)},
              {left, bottom - r[3].y});
    }
    LineTo({left, top + r[0].y});
    if (r[0].x > 0.f && r[0].y > 0.f)
    {
      CubicTo({left, top + r[0].y * (1.f - k)}, {left + r[0].x * (1.f - k), top}, {left + r[0].x, top});
    }
    Close();
  }

  void Path::AddRoundedRect(const RoundedRect &rect) noexcept
  {
    const auto &radii = rect.GetRadii();
    auto toVec = [](const SizeF &size)
    {
      return Vec2f {size.Width(), size.Height()};
    };
    AddRoundedRect(rect.Rect(), {toVec(radii.TopLeft()), toVec(radii.TopRight()), toVec(radii.BottomRight()),
                                 toVec(radii.BottomLeft())});
  }

  void Path::AddEllipse(Vec2f centre, Vec2f radii) noexcept
  {
    const float k = QuarterArcControl;
    const float x = centre.x;
    const float y = centre.y;
    const float rx = radii.x;
    const float ry = radii.y;

    MoveTo({x + rx, y});
    CubicTo({x + rx, y + ry * k}, {x + rx * k, y + ry}, {x, y + ry});
    CubicTo({x - rx * k, y + ry}, {x - rx, y + ry * k}, {x - rx, y});
    CubicTo({x - rx, y - ry * k}, {x - rx * k, y - ry}, {x, y - ry});
    CubicTo({x + rx * k, y - ry}, {x + rx, y - ry * k}, {x + rx, y});
    Close();
  }

  void Path::AddArc(Vec2f centre, Vec2f radii, float startAngle, float endAngle, RotationDirection direction,
                    float rotation) noexcept
  {
    constexpr float fullTurn = 2.f * std::numbers::pi_v<float>;

    // The sweep runs from the start angle in the arc's direction; a full turn or more is the whole ellipse.
    float sweep = 0.f;
    if (direction == RotationDirection::Clockwise)
    {
      const float delta = endAngle - startAngle;
      sweep = delta >= fullTurn ? fullTurn : std::fmod(delta, fullTurn);
      if (sweep < 0.f)
      {
        sweep += fullTurn;
      }
    }
    else
    {
      const float delta = startAngle - endAngle;
      sweep = delta >= fullTurn ? -fullTurn : -std::fmod(delta, fullTurn);
      if (sweep > 0.f)
      {
        sweep -= fullTurn;
      }
    }

    // Offsets from the centre on the unturned ellipse, turned by the rotation into place.
    const float rotationCos = std::cos(rotation);
    const float rotationSin = std::sin(rotation);
    auto place = [&](Vec2f offset) -> Vec2f
    {
      return {centre.x + offset.x * rotationCos - offset.y * rotationSin,
              centre.y + offset.x * rotationSin + offset.y * rotationCos};
    };
    auto offsetAt = [&](float angle) -> Vec2f
    {
      return {radii.x * std::cos(angle), radii.y * std::sin(angle)};
    };

    const Vec2f start = place(offsetAt(startAngle));
    if (_hasCurrentPoint)
    {
      LineTo(start);
    }
    else
    {
      MoveTo(start);
    }

    // One cubic per quarter turn or less.
    const int segments = std::max(1, static_cast<int>(std::ceil(std::abs(sweep) / (fullTurn / 4.f) - 1e-4f)));
    const float step = sweep / static_cast<float>(segments);
    const float k = 4.f / 3.f * std::tan(step / 4.f);
    float angle = startAngle;
    for (int i = 0; i < segments; ++i)
    {
      const float next = angle + step;
      const Vec2f from = offsetAt(angle);
      const Vec2f to = offsetAt(next);
      const Vec2f control1 {from.x - k * radii.x * std::sin(angle), from.y + k * radii.y * std::cos(angle)};
      const Vec2f control2 {to.x + k * radii.x * std::sin(next), to.y - k * radii.y * std::cos(next)};
      CubicTo(place(control1), place(control2), place(to));
      angle = next;
    }
  }

  void Path::AddArcTo(Vec2f corner, Vec2f end, float radius) noexcept
  {
    const auto current = CurrentPoint();
    if (!current)
    {
      MoveTo(corner);
      return;
    }

    const Vec2f start = *current;
    Vec2f before = corner - start;
    Vec2f after = end - corner;
    const float beforeLength = std::hypot(before.x, before.y);
    const float afterLength = std::hypot(after.x, after.y);
    if (radius <= 0.f || beforeLength == 0.f || afterLength == 0.f)
    {
      LineTo(corner);
      return;
    }
    before /= beforeLength;
    after /= afterLength;

    // The turn's sine and cosine; a straight line has no arc.
    const float cosine = before.x * after.x + before.y * after.y;
    const float sine = before.x * after.y - before.y * after.x;
    if (std::abs(sine) <= 1e-6f)
    {
      LineTo(corner);
      return;
    }

    // The arc's ends are where it touches each line, its centre a radius from both, on the turn's side.
    const float distance = std::abs(radius * (1.f - cosine) / sine);
    const Vec2f tangent0 = corner - before * distance;
    const Vec2f tangent1 = corner + after * distance;
    const Vec2f normal = sine > 0.f ? Vec2f {-before.y, before.x} : Vec2f {before.y, -before.x};
    const Vec2f centre = tangent0 + normal * radius;
    const float startAngle = std::atan2(tangent0.y - centre.y, tangent0.x - centre.x);
    const float endAngle = std::atan2(tangent1.y - centre.y, tangent1.x - centre.x);
    AddArc(centre, {radius, radius}, startAngle, endAngle,
           sine < 0.f ? RotationDirection::Counterclockwise : RotationDirection::Clockwise);
  }

  void Path::AddPath(const Path &path, Vec2f offset) noexcept
  {
    const auto points = path.Points();
    size_t next = 0u;
    for (const auto verb : path.Verbs())
    {
      switch (verb)
      {
        case PathVerb::MoveTo:
          MoveTo(points[next] + offset);
          next += 1u;
          break;
        case PathVerb::LineTo:
          LineTo(points[next] + offset);
          next += 1u;
          break;
        case PathVerb::QuadTo:
          QuadTo(points[next] + offset, points[next + 1u] + offset);
          next += 2u;
          break;
        case PathVerb::CubicTo:
          CubicTo(points[next] + offset, points[next + 1u] + offset, points[next + 2u] + offset);
          next += 3u;
          break;
        case PathVerb::Close: Close(); break;
      }
    }
  }

  void Path::Transform(const AffineTransform &transform) noexcept
  {
    auto map = [&transform](Vec2f point) -> Vec2f
    {
      return {static_cast<float>(transform.A() * point.x + transform.C() * point.y + transform.E()),
              static_cast<float>(transform.B() * point.x + transform.D() * point.y + transform.F())};
    };
    for (auto &point : _points)
    {
      point = map(point);
    }
    _contourStart = map(_contourStart);
  }

  Maybe<Vec2f> Path::CurrentPoint() const noexcept
  {
    if (_verbs.empty())
    {
      return null;
    }
    return _hasCurrentPoint ? _points.back() : _contourStart;
  }

  bool Path::Contains(Vec2f point, WindRule rule) const noexcept
  {
    // The winding number of the point: each edge crossing the horizontal line through it counts one way
    // going down past it on its left and the other going up.
    int32 winding = 0;
    auto edge = [&](Vec2f from, Vec2f to)
    {
      const float side = (to.x - from.x) * (point.y - from.y) - (point.x - from.x) * (to.y - from.y);
      if (from.y <= point.y)
      {
        if (to.y > point.y && side > 0.f)
        {
          ++winding;
        }
      }
      else if (to.y <= point.y && side < 0.f)
      {
        --winding;
      }
    };

    size_t index = 0u;
    Vec2f current {};
    Vec2f start {};
    bool inContour = false;
    auto closeContour = [&]
    {
      if (inContour && current != start)
      {
        edge(current, start);
      }
      current = start;
      inContour = false;
    };

    for (const auto verb : _verbs)
    {
      switch (verb)
      {
        case PathVerb::MoveTo:
          closeContour();
          current = start = _points[index++];
          inContour = true;
          break;
        case PathVerb::LineTo:
          edge(current, _points[index]);
          current = _points[index++];
          break;
        case PathVerb::QuadTo:
        {
          const auto control = _points[index];
          const auto end = _points[index + 1u];
          index += 2u;
          const int32 segments =
            std::clamp(detail::QuadSegments(current, control, end, PathFlatteningTolerance), 1,
                       detail::MaxCurveSegments);
          auto previous = current;
          for (int32 i = 1; i <= segments; ++i)
          {
            const auto next =
              detail::QuadPoint(current, control, end, static_cast<float>(i) / static_cast<float>(segments));
            edge(previous, next);
            previous = next;
          }
          current = end;
          break;
        }
        case PathVerb::CubicTo:
        {
          const auto control1 = _points[index];
          const auto control2 = _points[index + 1u];
          const auto end = _points[index + 2u];
          index += 3u;
          const int32 segments =
            std::clamp(detail::CubicSegments(current, control1, control2, end, PathFlatteningTolerance), 1,
                       detail::MaxCurveSegments);
          auto previous = current;
          for (int32 i = 1; i <= segments; ++i)
          {
            const auto next = detail::CubicPoint(current, control1, control2, end,
                                                 static_cast<float>(i) / static_cast<float>(segments));
            edge(previous, next);
            previous = next;
          }
          current = end;
          break;
        }
        case PathVerb::Close: closeContour(); break;
      }
    }
    closeContour();
    return rule == WindRule::EvenOdd ? (winding & 1) != 0 : winding != 0;
  }

  RectF Path::FastBoundingRect() const noexcept
  {
    if (_points.empty())
    {
      return {};
    }
    Vec2f minimum = _points[0];
    Vec2f maximum = _points[0];
    for (const auto point : _points)
    {
      minimum = {std::min(minimum.x, point.x), std::min(minimum.y, point.y)};
      maximum = {std::max(maximum.x, point.x), std::max(maximum.y, point.y)};
    }
    return {minimum.x, minimum.y, maximum.x - minimum.x, maximum.y - minimum.y};
  }

  namespace
  {
    /// @brief The parameters in (0, 1) where a Bézier curve's coordinate turns, given the coefficients of its
    /// derivative a t² + b t + c (a quadratic's is linear, with `a` zero).
    template <typename F>
    void ForEachTurningPoint(double a, double b, double c, F &&visit) noexcept
    {
      auto inside = [&](double t)
      {
        if (t > 0 && t < 1)
        {
          visit(t);
        }
      };
      if (!a)
      {
        if (b)
        {
          inside(-c / b);
        }
        return;
      }
      const double discriminant = b * b - 4 * a * c;
      if (discriminant < 0)
      {
        return;
      }
      const double root = std::sqrt(discriminant);
      inside((-b + root) / (2 * a));
      inside((-b - root) / (2 * a));
    }

    /// @brief Bounds grown a point or a coordinate at a time, empty until the first point.
    struct BoundsBuilder
    {
      float Minimum[2] {};
      float Maximum[2] {};
      bool Started {false};

      void Add(Vec2f point) noexcept
      {
        if (!Started)
        {
          Minimum[0] = Maximum[0] = point.x;
          Minimum[1] = Maximum[1] = point.y;
          Started = true;
          return;
        }
        Extend(0, point.x);
        Extend(1, point.y);
      }

      /// @brief Grows the bounds on one axis (after the first point).
      void Extend(int axis, float value) noexcept
      {
        Minimum[axis] = std::min(Minimum[axis], value);
        Maximum[axis] = std::max(Maximum[axis], value);
      }
    };

    /// @brief One coordinate of a point.
    KRYS_NODISCARD double Coordinate(Vec2f point, int axis) noexcept
    {
      return axis ? point.y : point.x;
    }
  }

  RectF Path::BoundingRect() const noexcept
  {
    BoundsBuilder bounds;
    Vec2f current {};
    size_t index = 0u;
    for (const auto verb : _verbs)
    {
      switch (verb)
      {
        case PathVerb::MoveTo: current = _points[index++]; break;
        case PathVerb::LineTo:
          bounds.Add(current);
          current = _points[index++];
          bounds.Add(current);
          break;
        case PathVerb::QuadTo:
        {
          const Vec2f control = _points[index];
          const Vec2f end = _points[index + 1u];
          index += 2u;
          bounds.Add(current);
          bounds.Add(end);
          // B'(t) / 2 = (p0 - 2 p1 + p2) t + (p1 - p0), per axis.
          for (int axis = 0; axis < 2; ++axis)
          {
            const double p0 = Coordinate(current, axis);
            const double p1 = Coordinate(control, axis);
            const double p2 = Coordinate(end, axis);
            ForEachTurningPoint(0, p0 - 2 * p1 + p2, p1 - p0,
                                [&](double t)
                                {
                                  const double s = 1 - t;
                                  bounds.Extend(axis,
                                                static_cast<float>(s * s * p0 + 2 * s * t * p1 + t * t * p2));
                                });
          }
          current = end;
          break;
        }
        case PathVerb::CubicTo:
        {
          const Vec2f control1 = _points[index];
          const Vec2f control2 = _points[index + 1u];
          const Vec2f end = _points[index + 2u];
          index += 3u;
          bounds.Add(current);
          bounds.Add(end);
          // B'(t) / 3 = (-p0 + 3 p1 - 3 p2 + p3) t² + 2 (p0 - 2 p1 + p2) t + (p1 - p0), per axis.
          for (int axis = 0; axis < 2; ++axis)
          {
            const double p0 = Coordinate(current, axis);
            const double p1 = Coordinate(control1, axis);
            const double p2 = Coordinate(control2, axis);
            const double p3 = Coordinate(end, axis);
            ForEachTurningPoint(-p0 + 3 * p1 - 3 * p2 + p3, 2 * (p0 - 2 * p1 + p2), p1 - p0,
                                [&](double t)
                                {
                                  const double s = 1 - t;
                                  bounds.Extend(axis,
                                                static_cast<float>(s * s * s * p0 + 3 * s * s * t * p1
                                                                   + 3 * s * t * t * p2 + t * t * t * p3));
                                });
          }
          current = end;
          break;
        }
        case PathVerb::Close:
          bounds.Add(_contourStart);
          current = _contourStart;
          break;
      }
    }
    if (!bounds.Started)
    {
      if (const auto point = CurrentPoint())
      {
        return {point->x, point->y, 0.f, 0.f};
      }
      return {};
    }
    return {bounds.Minimum[0], bounds.Minimum[1], bounds.Maximum[0] - bounds.Minimum[0],
            bounds.Maximum[1] - bounds.Minimum[1]};
  }

  void Path::Clear() noexcept
  {
    _verbs.clear();
    _points.clear();
    _contourStart = {};
    _hasCurrentPoint = false;
  }

  bool Path::operator==(const Path &other) const noexcept
  {
    if (_verbs != other._verbs || _points.size() != other._points.size())
    {
      return false;
    }
    for (size_t i = 0u; i < _points.size(); ++i)
    {
      if (_points[i].x != other._points[i].x || _points[i].y != other._points[i].y)
      {
        return false;
      }
    }
    return true;
  }

  void Path::EnsureContour(Vec2f point) noexcept
  {
    if (!_hasCurrentPoint)
    {
      // After a Close, a segment without a MoveTo continues from the closed contour's start.
      MoveTo(_verbs.empty() ? point : _contourStart);
    }
  }
}
