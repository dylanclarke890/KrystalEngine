#include "Krystal.Web/SVG/PathData.hpp"
#include "Krystal.Core/Strings/NumberFormatting.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include <cmath>
#include <numbers>

namespace krys::web::svg
{
  namespace
  {
    struct PathCommandLetter
    {
      PathCommand Command;
      bool Relative;
    };

    KRYS_NODISCARD Maybe<PathCommandLetter> PathCommandForLetter(char8_t letter) noexcept
    {
      switch (letter)
      {
        case u8'Z':
        case u8'z': return PathCommandLetter {PathCommand::ClosePath, false};
        case u8'M': return PathCommandLetter {PathCommand::MoveTo, false};
        case u8'm': return PathCommandLetter {PathCommand::MoveTo, true};
        case u8'L': return PathCommandLetter {PathCommand::LineTo, false};
        case u8'l': return PathCommandLetter {PathCommand::LineTo, true};
        case u8'H': return PathCommandLetter {PathCommand::HorizontalLineTo, false};
        case u8'h': return PathCommandLetter {PathCommand::HorizontalLineTo, true};
        case u8'V': return PathCommandLetter {PathCommand::VerticalLineTo, false};
        case u8'v': return PathCommandLetter {PathCommand::VerticalLineTo, true};
        case u8'C': return PathCommandLetter {PathCommand::CubicTo, false};
        case u8'c': return PathCommandLetter {PathCommand::CubicTo, true};
        case u8'S': return PathCommandLetter {PathCommand::SmoothCubicTo, false};
        case u8's': return PathCommandLetter {PathCommand::SmoothCubicTo, true};
        case u8'Q': return PathCommandLetter {PathCommand::QuadraticTo, false};
        case u8'q': return PathCommandLetter {PathCommand::QuadraticTo, true};
        case u8'T': return PathCommandLetter {PathCommand::SmoothQuadraticTo, false};
        case u8't': return PathCommandLetter {PathCommand::SmoothQuadraticTo, true};
        case u8'A': return PathCommandLetter {PathCommand::ArcTo, false};
        case u8'a': return PathCommandLetter {PathCommand::ArcTo, true};
        default:    return null;
      }
    }

    KRYS_NODISCARD constexpr char8_t PathCommandLetterFor(PathCommand command) noexcept
    {
      switch (command)
      {
        case PathCommand::ClosePath:         return u8'Z';
        case PathCommand::MoveTo:            return u8'M';
        case PathCommand::LineTo:            return u8'L';
        case PathCommand::HorizontalLineTo:  return u8'H';
        case PathCommand::VerticalLineTo:    return u8'V';
        case PathCommand::CubicTo:           return u8'C';
        case PathCommand::SmoothCubicTo:     return u8'S';
        case PathCommand::QuadraticTo:       return u8'Q';
        case PathCommand::SmoothQuadraticTo: return u8'T';
        case PathCommand::ArcTo:             return u8'A';
      }
      krys_unreachable();
    }

    KRYS_NODISCARD constexpr bool IsPathNumberStart(char8_t c) noexcept
    {
      return c == u8'+' || c == u8'-' || c == u8'.' || (c >= u8'0' && c <= u8'9');
    }

    /// @brief Whether the command's first control point is a point (offset by the current point when
    /// relative), rather than an arc's radii.
    KRYS_NODISCARD constexpr bool HasControlPoint1(PathCommand command) noexcept
    {
      return command == PathCommand::CubicTo || command == PathCommand::QuadraticTo;
    }

    KRYS_NODISCARD constexpr bool HasControlPoint2(PathCommand command) noexcept
    {
      return command == PathCommand::CubicTo || command == PathCommand::SmoothCubicTo;
    }

    /// @brief Parses the parameters of one segment of @p segment's command into it.
    KRYS_NODISCARD bool ParsePathParameters(DOMStringView &buffer, PathSegment &segment) noexcept
    {
      auto parsePoint = [&](PointF &point)
      {
        auto parsed = ParsePointF(buffer);
        if (parsed)
        {
          point = *parsed;
        }
        return parsed.has_value();
      };

      switch (segment.Command)
      {
        case PathCommand::ClosePath:         return true;
        case PathCommand::MoveTo:
        case PathCommand::LineTo:
        case PathCommand::SmoothQuadraticTo: return parsePoint(segment.Point);
        case PathCommand::HorizontalLineTo:
        case PathCommand::VerticalLineTo:
        {
          auto coordinate = ParseNumber(buffer);
          if (!coordinate)
          {
            return false;
          }
          segment.Point = segment.Command == PathCommand::HorizontalLineTo ? PointF {*coordinate, 0}
                                                                           : PointF {0, *coordinate};
          return true;
        }
        case PathCommand::CubicTo:
          return parsePoint(segment.Control1) && parsePoint(segment.Control2) && parsePoint(segment.Point);
        case PathCommand::SmoothCubicTo: return parsePoint(segment.Control2) && parsePoint(segment.Point);
        case PathCommand::QuadraticTo:   return parsePoint(segment.Control1) && parsePoint(segment.Point);
        case PathCommand::ArcTo:
        {
          if (!parsePoint(segment.Control1))
          {
            return false;
          }
          auto angle = ParseNumber(buffer);
          if (!angle)
          {
            return false;
          }
          segment.Angle = *angle;
          auto largeArc = ParseArcFlag(buffer);
          if (!largeArc)
          {
            return false;
          }
          auto sweep = ParseArcFlag(buffer);
          if (!sweep)
          {
            return false;
          }
          segment.LargeArc = *largeArc;
          segment.Sweep = *sweep;
          return parsePoint(segment.Point);
        }
      }
      krys_unreachable();
    }

    KRYS_NODISCARD bool ParsePathSegments(DOMStringView buffer, List<PathSegment> &segments,
                                          bool requireInitialMoveTo) noexcept
    {
      if (!SkipWhitespace(buffer))
      {
        return true;
      }

      auto letter = PathCommandForLetter(buffer.front());
      if (!letter || (requireInitialMoveTo && letter->Command != PathCommand::MoveTo))
      {
        return false;
      }
      buffer.remove_prefix(1);

      PathSegment segment {.Command = letter->Command, .Relative = letter->Relative};
      while (true)
      {
        (void)SkipWhitespace(buffer);
        // A segment that isn't complete is left out, with everything after it.
        if (!ParsePathParameters(buffer, segment))
        {
          return false;
        }
        segments.push_back(segment);

        if (!SkipWhitespace(buffer))
        {
          return true;
        }

        // More numbers repeat the command, a moveto's as linetos; a closepath takes none.
        if (IsPathNumberStart(buffer.front()))
        {
          if (segment.Command == PathCommand::ClosePath)
          {
            return false;
          }
          if (segment.Command == PathCommand::MoveTo)
          {
            segment.Command = PathCommand::LineTo;
          }
          continue;
        }

        letter = PathCommandForLetter(buffer.front());
        if (!letter)
        {
          return false;
        }
        buffer.remove_prefix(1);
        segment = PathSegment {.Command = letter->Command, .Relative = letter->Relative};
      }
    }

    void AppendPathNumber(StringBuilder &builder, float number) noexcept
    {
      FormatNumberFixedPrecision(builder, number);
      builder.Append(u8' ');
    }

    void AppendPathPoint(StringBuilder &builder, PointF point) noexcept
    {
      AppendPathNumber(builder, point.X());
      AppendPathNumber(builder, point.Y());
    }

    void AppendPathSegment(StringBuilder &builder, const PathSegment &segment) noexcept
    {
      auto letter = PathCommandLetterFor(segment.Command);
      // A closepath is the same either way, so it's always written `Z`.
      if (segment.Relative && segment.Command != PathCommand::ClosePath)
      {
        letter = static_cast<char8_t>(letter - u8'A' + u8'a');
      }
      builder.Append(letter);
      builder.Append(u8' ');

      switch (segment.Command)
      {
        case PathCommand::ClosePath:         break;
        case PathCommand::MoveTo:
        case PathCommand::LineTo:
        case PathCommand::SmoothQuadraticTo: AppendPathPoint(builder, segment.Point); break;
        case PathCommand::HorizontalLineTo:  AppendPathNumber(builder, segment.Point.X()); break;
        case PathCommand::VerticalLineTo:    AppendPathNumber(builder, segment.Point.Y()); break;
        case PathCommand::CubicTo:
          AppendPathPoint(builder, segment.Control1);
          AppendPathPoint(builder, segment.Control2);
          AppendPathPoint(builder, segment.Point);
          break;
        case PathCommand::SmoothCubicTo:
          AppendPathPoint(builder, segment.Control2);
          AppendPathPoint(builder, segment.Point);
          break;
        case PathCommand::QuadraticTo:
          AppendPathPoint(builder, segment.Control1);
          AppendPathPoint(builder, segment.Point);
          break;
        case PathCommand::ArcTo:
          AppendPathPoint(builder, segment.Control1);
          AppendPathNumber(builder, segment.Angle);
          builder.Append(segment.LargeArc ? u8"1 " : u8"0 ");
          builder.Append(segment.Sweep ? u8"1 " : u8"0 ");
          AppendPathPoint(builder, segment.Point);
          break;
      }
    }

    void AppendNormalisedPathSegment(StringBuilder &builder, const NormalisedPathSegment &segment) noexcept
    {
      switch (segment.Type)
      {
        case NormalisedPathSegment::Kind::MoveTo:
          builder.Append(u8"M ");
          AppendPathPoint(builder, segment.Point);
          break;
        case NormalisedPathSegment::Kind::LineTo:
          builder.Append(u8"L ");
          AppendPathPoint(builder, segment.Point);
          break;
        case NormalisedPathSegment::Kind::CubicTo:
          builder.Append(u8"C ");
          AppendPathPoint(builder, segment.Control1);
          AppendPathPoint(builder, segment.Control2);
          AppendPathPoint(builder, segment.Point);
          break;
        case NormalisedPathSegment::Kind::ClosePath: builder.Append(u8"Z "); break;
      }
    }

    KRYS_NODISCARD constexpr float LerpPathNumber(float from, float to, float progress) noexcept
    {
      return from + (to - from) * progress;
    }

    KRYS_NODISCARD constexpr PointF LerpPathPoint(PointF from, PointF to, float progress) noexcept
    {
      return {LerpPathNumber(from.X(), to.X(), progress), LerpPathNumber(from.Y(), to.Y(), progress)};
    }

    KRYS_NODISCARD constexpr PointF OffsetPathPoint(PointF point, PointF by, float scale = 1) noexcept
    {
      return {point.X() + by.X() * scale, point.Y() + by.Y() * scale};
    }

    /// @brief Zeroes the parameters @p segment's command doesn't take (those `PathCursor::ToAbsolute` fills
    /// in), so that it compares and serialises as one that was parsed.
    void KeepGivenPathParameters(PathSegment &segment) noexcept
    {
      switch (segment.Command)
      {
        case PathCommand::HorizontalLineTo: segment.Point = {segment.Point.X(), 0}; break;
        case PathCommand::VerticalLineTo:   segment.Point = {0, segment.Point.Y()}; break;
        case PathCommand::ClosePath:        segment.Point = {}; break;
        default:                            break;
      }
      if (!HasControlPoint1(segment.Command) && segment.Command != PathCommand::ArcTo)
      {
        segment.Control1 = {};
      }
      if (!HasControlPoint2(segment.Command))
      {
        segment.Control2 = {};
      }
    }

    /// @brief Appends the cubic curves that approximate an elliptical arc from @p start, or a line if it has
    /// no radius.
    /// @see https://svgwg.org/svg2-draft/implnote.html#ArcConversionEndpointToCenter
    void AppendArcAsCubics(List<NormalisedPathSegment> &result, PointF start,
                           const PathSegment &absoluteArc) noexcept
    {
      PointF end = absoluteArc.Point;
      double rx = std::abs(static_cast<double>(absoluteArc.Control1.X()));
      double ry = std::abs(static_cast<double>(absoluteArc.Control1.Y()));

      // An arc with a zero radius is a line, and one that ends where it starts is left out; it's kept as a
      // zero-length line, as Chrome does, so that markers and caps still see its vertex.
      if (rx == 0 || ry == 0 || start == end)
      {
        result.push_back({.Type = NormalisedPathSegment::Kind::LineTo, .Point = end});
        return;
      }

      double phi = absoluteArc.Angle * std::numbers::pi / 180;
      double cosPhi = std::cos(phi);
      double sinPhi = std::sin(phi);

      // Step 1: compute (x1', y1').
      double halfDx = (static_cast<double>(start.X()) - end.X()) / 2;
      double halfDy = (static_cast<double>(start.Y()) - end.Y()) / 2;
      double x1 = cosPhi * halfDx + sinPhi * halfDy;
      double y1 = -sinPhi * halfDx + cosPhi * halfDy;

      // Out-of-range radii are scaled up until the ellipse just reaches.
      double lambda = (x1 * x1) / (rx * rx) + (y1 * y1) / (ry * ry);
      if (lambda > 1)
      {
        double scale = std::sqrt(lambda);
        rx *= scale;
        ry *= scale;
      }

      // Step 2: compute (cx', cy').
      double rx2 = rx * rx;
      double ry2 = ry * ry;
      double numerator = rx2 * ry2 - rx2 * y1 * y1 - ry2 * x1 * x1;
      double denominator = rx2 * y1 * y1 + ry2 * x1 * x1;
      double coefficient = std::sqrt(std::max(0.0, numerator / denominator));
      if (absoluteArc.LargeArc == absoluteArc.Sweep)
      {
        coefficient = -coefficient;
      }
      double centreX1 = coefficient * rx * y1 / ry;
      double centreY1 = coefficient * -ry * x1 / rx;

      // Step 3: compute (cx, cy) from (cx', cy').
      double centreX = cosPhi * centreX1 - sinPhi * centreY1 + (static_cast<double>(start.X()) + end.X()) / 2;
      double centreY = sinPhi * centreX1 + cosPhi * centreY1 + (static_cast<double>(start.Y()) + end.Y()) / 2;

      // Step 4: compute the start angle and the sweep.
      auto angleBetween = [](double ux, double uy, double vx, double vy)
      {
        return std::atan2(ux * vy - uy * vx, ux * vx + uy * vy);
      };
      double ux = (x1 - centreX1) / rx;
      double uy = (y1 - centreY1) / ry;
      double vx = (-x1 - centreX1) / rx;
      double vy = (-y1 - centreY1) / ry;
      double startAngle = angleBetween(1, 0, ux, uy);
      double sweep = angleBetween(ux, uy, vx, vy);
      if (!absoluteArc.Sweep && sweep > 0)
      {
        sweep -= 2 * std::numbers::pi;
      }
      else if (absoluteArc.Sweep && sweep < 0)
      {
        sweep += 2 * std::numbers::pi;
      }

      // One cubic per quarter turn or less, each from points on the unit circle mapped onto the ellipse.
      auto curves = static_cast<int32>(std::ceil(std::abs(sweep) / (std::numbers::pi / 2 + 0.001)));
      double step = sweep / curves;
      double handle = 4.0 / 3.0 * std::tan(step / 4);
      auto toEllipse = [&](double x, double y)
      {
        return PointF {static_cast<float>(centreX + rx * cosPhi * x - ry * sinPhi * y),
                       static_cast<float>(centreY + rx * sinPhi * x + ry * cosPhi * y)};
      };
      for (int32 i = 0; i < curves; ++i)
      {
        double from = startAngle + i * step;
        double to = from + step;
        double cosFrom = std::cos(from);
        double sinFrom = std::sin(from);
        double cosTo = std::cos(to);
        double sinTo = std::sin(to);
        result.push_back({.Type = NormalisedPathSegment::Kind::CubicTo,
                          .Point = i == curves - 1 ? end : toEllipse(cosTo, sinTo),
                          .Control1 = toEllipse(cosFrom - handle * sinFrom, sinFrom + handle * cosFrom),
                          .Control2 = toEllipse(cosTo + handle * sinTo, sinTo - handle * cosTo)});
      }
    }
  }

  // MARK: - PathCursor

  PathSegment PathCursor::ToAbsolute(const PathSegment &segment) const noexcept
  {
    PathSegment result = segment;
    result.Relative = false;
    switch (segment.Command)
    {
      case PathCommand::ClosePath: result.Point = _subpathStart; return result;
      case PathCommand::HorizontalLineTo:
        result.Point = {segment.Relative ? _currentPoint.X() + segment.Point.X() : segment.Point.X(),
                        _currentPoint.Y()};
        return result;
      case PathCommand::VerticalLineTo:
        result.Point = {_currentPoint.X(),
                        segment.Relative ? _currentPoint.Y() + segment.Point.Y() : segment.Point.Y()};
        return result;
      default: break;
    }

    if (segment.Relative)
    {
      result.Point = OffsetPathPoint(segment.Point, _currentPoint);
      if (HasControlPoint1(segment.Command))
      {
        result.Control1 = OffsetPathPoint(segment.Control1, _currentPoint);
      }
      if (HasControlPoint2(segment.Command))
      {
        result.Control2 = OffsetPathPoint(segment.Control2, _currentPoint);
      }
    }
    return result;
  }

  PointF PathCursor::ReflectedCubicControl() const noexcept
  {
    if (!_lastCubicControl)
    {
      return _currentPoint;
    }
    return {2 * _currentPoint.X() - _lastCubicControl->X(), 2 * _currentPoint.Y() - _lastCubicControl->Y()};
  }

  PointF PathCursor::ReflectedQuadraticControl() const noexcept
  {
    if (!_lastQuadraticControl)
    {
      return _currentPoint;
    }
    return {2 * _currentPoint.X() - _lastQuadraticControl->X(),
            2 * _currentPoint.Y() - _lastQuadraticControl->Y()};
  }

  void PathCursor::Advance(const PathSegment &segment) noexcept
  {
    auto absolute = ToAbsolute(segment);

    Maybe<PointF> cubicControl;
    Maybe<PointF> quadraticControl;
    switch (segment.Command)
    {
      case PathCommand::CubicTo:
      case PathCommand::SmoothCubicTo:     cubicControl = absolute.Control2; break;
      case PathCommand::QuadraticTo:       quadraticControl = absolute.Control1; break;
      case PathCommand::SmoothQuadraticTo: quadraticControl = ReflectedQuadraticControl(); break;
      default:                             break;
    }
    _lastCubicControl = cubicControl;
    _lastQuadraticControl = quadraticControl;

    if (segment.Command == PathCommand::MoveTo)
    {
      _subpathStart = absolute.Point;
    }
    _currentPoint = absolute.Point;
  }

  // MARK: - Normalising

  void AppendNormalised(List<NormalisedPathSegment> &result, const PathCursor &cursor,
                        const PathSegment &segment) noexcept
  {
    auto absolute = cursor.ToAbsolute(segment);
    auto current = cursor.CurrentPoint();
    auto quadraticAsCubic = [&](PointF control)
    {
      constexpr float twoThirds = 2.f / 3.f;
      result.push_back({.Type = NormalisedPathSegment::Kind::CubicTo,
                        .Point = absolute.Point,
                        .Control1 = LerpPathPoint(current, control, twoThirds),
                        .Control2 = LerpPathPoint(absolute.Point, control, twoThirds)});
    };

    switch (segment.Command)
    {
      case PathCommand::ClosePath:
        result.push_back({.Type = NormalisedPathSegment::Kind::ClosePath, .Point = absolute.Point});
        break;
      case PathCommand::MoveTo:
        result.push_back({.Type = NormalisedPathSegment::Kind::MoveTo, .Point = absolute.Point});
        break;
      case PathCommand::LineTo:
      case PathCommand::HorizontalLineTo:
      case PathCommand::VerticalLineTo:
        result.push_back({.Type = NormalisedPathSegment::Kind::LineTo, .Point = absolute.Point});
        break;
      case PathCommand::CubicTo:
        result.push_back({.Type = NormalisedPathSegment::Kind::CubicTo,
                          .Point = absolute.Point,
                          .Control1 = absolute.Control1,
                          .Control2 = absolute.Control2});
        break;
      case PathCommand::SmoothCubicTo:
        result.push_back({.Type = NormalisedPathSegment::Kind::CubicTo,
                          .Point = absolute.Point,
                          .Control1 = cursor.ReflectedCubicControl(),
                          .Control2 = absolute.Control2});
        break;
      case PathCommand::QuadraticTo:       quadraticAsCubic(absolute.Control1); break;
      case PathCommand::SmoothQuadraticTo: quadraticAsCubic(cursor.ReflectedQuadraticControl()); break;
      case PathCommand::ArcTo:             AppendArcAsCubics(result, current, absolute); break;
    }
  }

  List<NormalisedPathSegment> Normalise(Span<const PathSegment> segments) noexcept
  {
    List<NormalisedPathSegment> result;
    result.reserve(segments.size());

    PathCursor cursor;
    for (const auto &segment : segments)
    {
      AppendNormalised(result, cursor, segment);
      cursor.Advance(segment);
    }
    return result;
  }

  Path BuildPath(Span<const PathSegment> segments) noexcept
  {
    Path path;
    for (const auto &segment : Normalise(segments))
    {
      switch (segment.Type)
      {
        case NormalisedPathSegment::Kind::MoveTo: path.MoveTo(segment.Point); break;
        case NormalisedPathSegment::Kind::LineTo: path.AddLineTo(segment.Point); break;
        case NormalisedPathSegment::Kind::CubicTo:
          path.AddBezierCurveTo(segment.Control1, segment.Control2, segment.Point);
          break;
        case NormalisedPathSegment::Kind::ClosePath: path.CloseSubpath(); break;
      }
    }
    return path;
  }

  // MARK: - PathData

  PathData::PathData(List<PathSegment> segments) noexcept
  {
    if (!segments.empty())
    {
      _storage = DataRef<Storage>(Storage {.Segments = krys::move(segments)});
    }
  }

  PathData::PathData(DOMStringView string) noexcept
  {
    (void)Parse(string, *this);
  }

  PathData::PathData(PathData &&other) noexcept : _storage(std::exchange(other._storage, EmptyStorage()))
  {
  }

  PathData &PathData::operator=(PathData &&other) noexcept
  {
    if (this != &other)
    {
      _storage = std::exchange(other._storage, EmptyStorage());
    }
    return *this;
  }

  const DataRef<PathData::Storage> &PathData::EmptyStorage() noexcept
  {
    static const DataRef<Storage> empty {Storage {}};
    return empty;
  }

  bool PathData::Parse(DOMStringView string, PathData &result, bool requireInitialMoveTo) noexcept
  {
    List<PathSegment> segments;
    bool complete = ParsePathSegments(string, segments, requireInitialMoveTo);
    result = PathData(krys::move(segments));
    return complete;
  }

  void PathData::Append(const PathSegment &segment) noexcept
  {
    auto &storage = _storage.Access();
    storage.CachedPath.reset();
    storage.Segments.push_back(segment);
  }

  void PathData::Append(const PathData &other) noexcept
  {
    if (other.IsEmpty())
    {
      return;
    }
    // Copy first: `other` may be this path.
    List<PathSegment> segments(other.Segments().begin(), other.Segments().end());
    auto &storage = _storage.Access();
    storage.CachedPath.reset();
    storage.Segments.insert(storage.Segments.end(), segments.begin(), segments.end());
  }

  const Path &PathData::ToPath() const noexcept
  {
    if (!_storage->CachedPath)
    {
      _storage->CachedPath = BuildPath(Segments());
    }
    return *_storage->CachedPath;
  }

  DOMString PathData::ToString(PathSerialisation serialisation) const noexcept
  {
    StringBuilder builder;
    if (serialisation == PathSerialisation::Normalised)
    {
      for (const auto &segment : Normalise(Segments()))
      {
        AppendNormalisedPathSegment(builder, segment);
      }
    }
    else
    {
      for (const auto &segment : Segments())
      {
        AppendPathSegment(builder, segment);
      }
    }

    // Drop the trailing space.
    if (auto length = builder.Length())
    {
      builder.Shrink(length - 1);
    }
    return builder.ToString();
  }

  PathData PathData::ToAbsolute() const noexcept
  {
    List<PathSegment> result;
    result.reserve(Segments().size());
    PathCursor cursor;
    for (const auto &segment : Segments())
    {
      auto absolute = cursor.ToAbsolute(segment);
      KeepGivenPathParameters(absolute);
      result.push_back(absolute);
      cursor.Advance(segment);
    }
    return PathData(krys::move(result));
  }

  bool PathData::CanBlend(const PathData &from, const PathData &to) noexcept
  {
    auto fromSegments = from.Segments();
    auto toSegments = to.Segments();
    if (fromSegments.size() != toSegments.size())
    {
      return false;
    }
    for (size_t i = 0; i < fromSegments.size(); ++i)
    {
      if (fromSegments[i].Command != toSegments[i].Command)
      {
        return false;
      }
    }
    return true;
  }

  Maybe<PathData> PathData::Blend(const PathData &from, const PathData &to, float progress) noexcept
  {
    if (!CanBlend(from, to))
    {
      return null;
    }

    // Each parameter is interpolated in absolute coordinates, then made relative again if the result's
    // segment is: the current points interpolate the same way, so that's the same as interpolating relative
    // coordinates.
    List<PathSegment> result;
    result.reserve(from.Segments().size());
    PathCursor fromCursor;
    PathCursor toCursor;
    PathCursor resultCursor;
    for (size_t i = 0; i < from.Segments().size(); ++i)
    {
      const auto &fromSegment = from.Segments()[i];
      const auto &toSegment = to.Segments()[i];
      auto a = fromCursor.ToAbsolute(fromSegment);
      auto b = toCursor.ToAbsolute(toSegment);

      PathSegment blended {
        .Command = fromSegment.Command,
        .Relative = progress < 0.5f ? fromSegment.Relative : toSegment.Relative,
        // Flags are interpolated as numbers, any non-zero value being true.
        .LargeArc = LerpPathNumber(a.LargeArc, b.LargeArc, progress) != 0,
        .Sweep = LerpPathNumber(a.Sweep, b.Sweep, progress) != 0,
        .Point = LerpPathPoint(a.Point, b.Point, progress),
        .Control1 = LerpPathPoint(a.Control1, b.Control1, progress),
        .Control2 = LerpPathPoint(a.Control2, b.Control2, progress),
        .Angle = LerpPathNumber(a.Angle, b.Angle, progress),
      };

      if (blended.Relative)
      {
        auto current = resultCursor.CurrentPoint();
        blended.Point = OffsetPathPoint(blended.Point, current, -1);
        if (HasControlPoint1(blended.Command))
        {
          blended.Control1 = OffsetPathPoint(blended.Control1, current, -1);
        }
        if (HasControlPoint2(blended.Command))
        {
          blended.Control2 = OffsetPathPoint(blended.Control2, current, -1);
        }
      }

      KeepGivenPathParameters(blended);

      fromCursor.Advance(fromSegment);
      toCursor.Advance(toSegment);
      resultCursor.Advance(blended);
      result.push_back(blended);
    }
    return PathData(krys::move(result));
  }

  bool PathData::Add(const PathData &by, uint32 repeatCount) noexcept
  {
    auto segments = Segments();
    auto bySegments = by.Segments();
    if (segments.size() != bySegments.size())
    {
      return false;
    }
    for (size_t i = 0; i < segments.size(); ++i)
    {
      if (segments[i].Command != bySegments[i].Command || segments[i].Relative != bySegments[i].Relative)
      {
        return false;
      }
    }

    List<PathSegment> result(segments.begin(), segments.end());
    auto scale = static_cast<float>(repeatCount);
    for (size_t i = 0; i < result.size(); ++i)
    {
      auto &segment = result[i];
      const auto &other = bySegments[i];
      segment.Point = OffsetPathPoint(segment.Point, other.Point, scale);
      segment.Control1 = OffsetPathPoint(segment.Control1, other.Control1, scale);
      segment.Control2 = OffsetPathPoint(segment.Control2, other.Control2, scale);
      segment.Angle += other.Angle * scale;
      segment.LargeArc = segment.LargeArc || other.LargeArc;
      segment.Sweep = segment.Sweep || other.Sweep;
    }
    *this = PathData(krys::move(result));
    return true;
  }
}
