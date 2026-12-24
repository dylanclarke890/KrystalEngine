#include "Krystal.Web/SVG/MarkerPositions.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/SVG/Elements/SVGLineElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGPathElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGPolygonElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGPolylineElement.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"
#include "Krystal.Web/SVG/PathData.hpp"
#include "Krystal.Web/SVG/SVGPointList.hpp"
#include <cmath>
#include <ranges>

namespace krys::web::svg
{
  namespace
  {
    /// @brief A direction, as a vector that isn't zero.
    struct MarkerDirection
    {
      double X {1};
      double Y {0};
    };

    /// @brief The direction of the first of @p to that's anywhere else than @p from, or null if none is.
    KRYS_NODISCARD Maybe<MarkerDirection> DirectionToFirstOf(PointF from,
                                                             std::initializer_list<PointF> to) noexcept
    {
      for (auto point : to)
      {
        if (point != from)
        {
          return MarkerDirection {static_cast<double>(point.X()) - from.X(),
                                  static_cast<double>(point.Y()) - from.Y()};
        }
      }
      return null;
    }

    /// @brief @p direction turned right round.
    KRYS_NODISCARD Maybe<MarkerDirection> OppositeOf(const Maybe<MarkerDirection> &direction) noexcept
    {
      // Not negated, which would give it negative zeros.
      return direction ? Maybe<MarkerDirection>(MarkerDirection {0 - direction->X, 0 - direction->Y}) : null;
    }

    KRYS_NODISCARD double DegreesOf(const MarkerDirection &direction) noexcept
    {
      return rad2deg(std::atan2(direction.Y, direction.X));
    }

    /// @brief The angle half way between @p in and @p out. A half turn between them goes anticlockwise.
    // The spec doesn't say which way a half turn goes; web-platform-tests' markers-orient-002.svg does.
    KRYS_NODISCARD float DegreesBetween(const MarkerDirection &in, const MarkerDirection &out) noexcept
    {
      auto cross = in.X * out.Y - in.Y * out.X;
      auto dot = in.X * out.X + in.Y * out.Y;
      auto turn = cross == 0 && dot < 0 ? -180. : rad2deg(std::atan2(cross, dot));
      return static_cast<float>(DegreesOf(in) + turn / 2);
    }

    /// @brief A segment of a subpath: where it ends, and its directions at its start and end.
    struct MarkerSegment
    {
      PointF End;
      Maybe<MarkerDirection> StartDirection;
      Maybe<MarkerDirection> EndDirection;
    };

    /// @brief The segment that @p curves, the lines and cubic curves one segment of path data is made of,
    /// make from @p start, without directions if they have no length.
    KRYS_NODISCARD MarkerSegment MarkerSegmentOf(PointF start,
                                                 Span<const NormalisedPathSegment> curves) noexcept
    {
      auto segment = MarkerSegment {.End = start};
      for (const auto &curve : curves)
      {
        auto from = segment.End;
        auto isCubic = curve.Type == NormalisedPathSegment::Kind::CubicTo;
        auto control1 = isCubic ? curve.Control1 : curve.Point;
        auto control2 = isCubic ? curve.Control2 : from;
        if (!segment.StartDirection)
        {
          segment.StartDirection = DirectionToFirstOf(from, {control1, control2, curve.Point});
        }
        if (auto back = DirectionToFirstOf(curve.Point, {control2, control1, from}))
        {
          segment.EndDirection = OppositeOf(back);
        }
        segment.End = curve.Point;
      }
      return segment;
    }

    /// @brief A subpath being walked.
    struct MarkerSubpath
    {
      /// @brief Its first vertex, or null if it starts at the last one of the subpath before it, which was
      /// closed.
      Maybe<PointF> Start;
      List<MarkerSegment> Segments;
    };

    /// @brief Gives each of @p segments, a subpath's, that has no length a direction: at its start, that of
    /// the end of the last segment before it with a length, and at its end, that of the start of the first
    /// after it with one; with none on one side, the same as at its other end; and with none on either, the
    /// positive x-axis's.
    /// @see https://svgwg.org/svg2-draft/paths.html#PathDirectionality
    void DirectZeroLengthSegments(List<MarkerSegment> &segments) noexcept
    {
      Maybe<MarkerDirection> before;
      for (auto &segment : segments)
      {
        if (segment.StartDirection)
        {
          before = segment.EndDirection;
        }
        else
        {
          segment.StartDirection = before;
          segment.EndDirection = null;
        }
      }
      Maybe<MarkerDirection> after;
      for (auto &segment : segments | std::views::reverse)
      {
        if (segment.EndDirection)
        {
          after = segment.StartDirection;
          continue;
        }
        segment.EndDirection = after ? after : segment.StartDirection.value_or(MarkerDirection {});
        if (!segment.StartDirection)
        {
          segment.StartDirection = segment.EndDirection;
        }
      }
    }

    /// @brief Appends the vertices of @p subpath to @p positions.
    void AppendMarkerPositions(List<MarkerPosition> &positions, MarkerSubpath &subpath,
                               bool isClosed) noexcept
    {
      auto &segments = subpath.Segments;
      DirectZeroLengthSegments(segments);
      auto append = [&](PointF vertex, float angle)
      {
        positions.push_back({.Place = MarkerPlace::Mid, .Vertex = vertex, .Angle = angle});
      };
      // Only an open subpath's ends go along it: a closed one's first and last vertices, which are the same,
      // join its closing line to its first segment.
      auto closing =
        isClosed ? DegreesBetween(*segments.back().EndDirection, *segments.front().StartDirection) : 0.f;
      if (subpath.Start)
      {
        append(*subpath.Start, isClosed || segments.empty()
                                 ? closing
                                 : static_cast<float>(DegreesOf(*segments.front().StartDirection)));
      }
      for (size_t index = 0; index < segments.size(); ++index)
      {
        const auto &segment = segments[index];
        if (index + 1 < segments.size())
        {
          append(segment.End, DegreesBetween(*segment.EndDirection, *segments[index + 1].StartDirection));
        }
        else
        {
          append(segment.End, isClosed ? closing : static_cast<float>(DegreesOf(*segment.EndDirection)));
        }
      }
    }
  }

  List<MarkerPosition> MarkerPositions(Span<const PathSegment> segments) noexcept
  {
    List<MarkerPosition> positions;
    PathCursor cursor;
    MarkerSubpath subpath;
    List<NormalisedPathSegment> curves;
    for (const auto &segment : segments)
    {
      if (segment.Command == PathCommand::MoveTo)
      {
        AppendMarkerPositions(positions, subpath, false);
        cursor.Advance(segment);
        subpath = {.Start = cursor.CurrentPoint(), .Segments = {}};
        continue;
      }
      curves.clear();
      AppendNormalised(curves, cursor, segment);
      subpath.Segments.push_back(MarkerSegmentOf(cursor.CurrentPoint(), curves));
      cursor.Advance(segment);
      if (segment.Command == PathCommand::ClosePath)
      {
        AppendMarkerPositions(positions, subpath, true);
        subpath = {};
      }
    }
    AppendMarkerPositions(positions, subpath, false);

    if (positions.size() == 1)
    {
      positions.push_back(positions.front());
    }
    if (!positions.empty())
    {
      positions.front().Place = MarkerPlace::Start;
      positions.back().Place = MarkerPlace::End;
    }
    return positions;
  }

  namespace
  {
    KRYS_NODISCARD List<PathSegment> SegmentsThrough(std::ranges::input_range auto &&points,
                                                     bool isClosed) noexcept
    {
      List<PathSegment> segments;
      for (auto point : points)
      {
        segments.push_back(
          {.Command = segments.empty() ? PathCommand::MoveTo : PathCommand::LineTo, .Point = point});
      }
      if (isClosed && !segments.empty())
      {
        segments.push_back({.Command = PathCommand::ClosePath});
      }
      return segments;
    }
  }

  List<MarkerPosition> MarkerPositionsOf(const SVGElement &element, const css::ComputedStyle &style,
                                         const LengthContext &lengths) noexcept
  {
    if (Is<SVGPathElement>(element))
    {
      const auto &path = style.D().TryPath();
      if (!path)
      {
        return {};
      }
      auto positions = MarkerPositions(path->Parameters.Data.Value.Segments());
      auto zoom = style.UsedZoomForLength().Value;
      for (auto &position : positions)
      {
        position.Vertex.Scale(zoom, zoom);
      }
      return positions;
    }
    if (const auto *line = DynamicDowncast<SVGLineElement>(element))
    {
      return MarkerPositions(SegmentsThrough(
        std::initializer_list<PointF> {{line->X1().Value(lengths), line->Y1().Value(lengths)},
                                       {line->X2().Value(lengths), line->Y2().Value(lengths)}},
        false));
    }
    auto through = [](const SVGPointList &points, bool isClosed)
    {
      return MarkerPositions(SegmentsThrough(
        points.Items() | std::views::transform([](const auto &point) -> PointF { return point->Value(); }),
        isClosed));
    };
    if (const auto *polyline = DynamicDowncast<SVGPolylineElement>(element))
    {
      return through(polyline->CurrentPoints(), false);
    }
    if (const auto *polygon = DynamicDowncast<SVGPolygonElement>(element))
    {
      return through(polygon->CurrentPoints(), true);
    }
    return {};
  }
}
