#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Memory/DataRef.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"
#include "Krystal.Web/Graphics/Path.hpp"

namespace krys::web::svg
{
  /// @brief A path data command, whatever the case it's given in.
  /// @see https://svgwg.org/svg2-draft/paths.html#PathData
  enum class PathCommand : uint8
  {
    ClosePath,
    MoveTo,
    LineTo,
    HorizontalLineTo,
    VerticalLineTo,
    CubicTo,
    SmoothCubicTo,
    QuadraticTo,
    SmoothQuadraticTo,
    ArcTo,
  };

  consteval PathCommand MaxEnumValue(PathCommand) noexcept
  {
    return PathCommand::ArcTo;
  }

  /// @brief One segment of path data, as it was given: its command, whether its coordinates are relative to
  /// the current point, and its parameters.
  /// @see https://svgwg.org/svg2-draft/paths.html#PathDataBNF
  struct PathSegment
  {
    PathCommand Command {PathCommand::MoveTo};
    bool Relative {false};
    /// @brief An arc's large-arc-flag.
    bool LargeArc {false};
    /// @brief An arc's sweep-flag.
    bool Sweep {false};
    /// @brief The end point: only its x for a horizontal line, and its y for a vertical one.
    PointF Point;
    /// @brief A curve's first control point, or an arc's radii.
    PointF Control1;
    /// @brief A cubic curve's second control point.
    PointF Control2;
    /// @brief An arc's x-axis-rotation, in degrees.
    float Angle {0};

    KRYS_NODISCARD friend bool operator==(const PathSegment &, const PathSegment &) noexcept = default;
  };

  /// @brief How path data is written out: as it was given, or normalised to absolute `M`, `L`, `C` and `Z`
  /// (arcs and quadratics as cubics).
  enum class PathSerialisation : uint8
  {
    AsGiven,
    Normalised,
  };

  consteval PathSerialisation MaxEnumValue(PathSerialisation) noexcept
  {
    return PathSerialisation::Normalised;
  }

  /// @brief The segments of a `d` attribute, `path()` or `Path2D` string, and the path they make.
  /// @note Copies share their segments until one is changed, and the path built from them is kept with them.
  class PathData final
  {
  private:
    /// @brief The segments, and the path built from them.
    class Storage final
    {
    public:
      List<PathSegment> Segments;
      mutable Maybe<Path> CachedPath;

      KRYS_NODISCARD friend bool operator==(const Storage &a, const Storage &b) noexcept
      {
        return a.Segments == b.Segments;
      }
    };

    DataRef<Storage> _storage {EmptyStorage()};

  public:
    PathData() noexcept = default;

    explicit PathData(List<PathSegment> segments) noexcept;

    /// @brief Parses @p string as path data; on an error, the segments before it.
    explicit PathData(DOMStringView string) noexcept;

    PathData(const PathData &) noexcept = default;

    PathData &operator=(const PathData &) noexcept = default;

    /// @note A moved-from path is empty.
    PathData(PathData &&other) noexcept;

    PathData &operator=(PathData &&other) noexcept;

    /// @brief Parses @p string as path data: up to the first error, the segment containing it left out.
    /// @param requireInitialMoveTo Whether it must start with a moveto, as path data must.
    /// @return Whether the whole string was path data.
    /// @see https://svgwg.org/svg2-draft/paths.html#PathDataErrorHandling
    KRYS_NODISCARD static bool Parse(DOMStringView string, PathData &result,
                                     bool requireInitialMoveTo = true) noexcept;

    KRYS_NODISCARD Span<const PathSegment> Segments() const noexcept
    {
      return _storage->Segments;
    }

    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      return _storage->Segments.empty();
    }

    void Append(const PathSegment &segment) noexcept;

    void Append(const PathData &other) noexcept;

    void Clear() noexcept
    {
      _storage = EmptyStorage();
    }

    KRYS_NODISCARD friend bool operator==(const PathData &a, const PathData &b) noexcept
    {
      return a._storage == b._storage;
    }

    /// @brief The path the segments make, built once for every copy that shares them.
    KRYS_NODISCARD const Path &ToPath() const noexcept;

    /// @brief Whether the path has been built since the segments last changed.
    KRYS_NODISCARD bool HasCachedPath() const noexcept
    {
      return _storage->CachedPath.has_value();
    }

    /// @brief The path data written out; numbers have six significant figures.
    KRYS_NODISCARD DOMString
      ToString(PathSerialisation serialisation = PathSerialisation::AsGiven) const noexcept;

    /// @brief The same segments with absolute coordinates.
    KRYS_NODISCARD PathData ToAbsolute() const noexcept;

    /// @brief The length of the path.
    /// @see https://svgwg.org/svg2-draft/paths.html#DistanceAlongAPath
    KRYS_NODISCARD float TotalLength() const noexcept
    {
      return ToPath().Length();
    }

    KRYS_NODISCARD PointF PointAtLength(float length) const noexcept
    {
      return ToPath().PointAtLength(length);
    }

    /// @brief Whether @p from and @p to interpolate: the same commands in the same order, whether absolute or
    /// relative, and the same arc flags.
    KRYS_NODISCARD static bool CanBlend(const PathData &from, const PathData &to) noexcept;

    /// @brief @p from interpolated to @p to at @p progress, each segment's parameters in turn; a segment's
    /// coordinates are @p from's kind (absolute or relative) up to halfway, then @p to's.
    /// @return The path, or null if they don't interpolate.
    KRYS_NODISCARD static Maybe<PathData> Blend(const PathData &from, const PathData &to,
                                                float progress) noexcept;

    /// @brief This path with @p by's parameters added @p repeatCount times, as additive and accumulated
    /// animation do.
    /// @return Whether they had the same commands; if not, the path is unchanged.
    bool Add(const PathData &by, uint32 repeatCount = 1) noexcept;

  private:
    KRYS_NODISCARD static const DataRef<Storage> &EmptyStorage() noexcept;
  };

  /// @brief Where a path is while its segments are walked: the current point, the start of the subpath, and
  /// the control points smooth curves reflect.
  /// @see https://svgwg.org/svg2-draft/paths.html#ReflectedControlPoints
  class PathCursor
  {
  private:
    PointF _currentPoint;
    PointF _subpathStart;
    /// @brief The previous segment's last control point, if it was a cubic (or a quadratic) curve.
    Maybe<PointF> _lastCubicControl;
    Maybe<PointF> _lastQuadraticControl;

  public:
    KRYS_NODISCARD PointF CurrentPoint() const noexcept
    {
      return _currentPoint;
    }

    /// @brief @p point, made absolute if it's relative.
    KRYS_NODISCARD PointF Absolute(PointF point, bool relative) const noexcept
    {
      return relative ? PointF {_currentPoint.X() + point.X(), _currentPoint.Y() + point.Y()} : point;
    }

    /// @brief @p segment with absolute coordinates, its horizontal or vertical end point completed.
    KRYS_NODISCARD PathSegment ToAbsolute(const PathSegment &segment) const noexcept;

    /// @brief The first control point of a smooth cubic (or quadratic) curve from here.
    KRYS_NODISCARD PointF ReflectedCubicControl() const noexcept;

    KRYS_NODISCARD PointF ReflectedQuadraticControl() const noexcept;

    /// @brief Moves past @p segment.
    void Advance(const PathSegment &segment) noexcept;
  };

  /// @brief A segment of normalised path data: an absolute move, line, cubic curve or close.
  struct NormalisedPathSegment
  {
    enum class Kind : uint8
    {
      MoveTo,
      LineTo,
      CubicTo,
      ClosePath,
    };

    Kind Type {Kind::MoveTo};
    /// @brief The end point; for a close, the start of the subpath.
    PointF Point;
    PointF Control1;
    PointF Control2;
  };

  /// @brief @p segments normalised to absolute moves, lines, cubic curves and closes: horizontal and vertical
  /// lines become lines, quadratic curves cubics, smooth curves take their reflected control points, and arcs
  /// become lines or one cubic per quarter turn or less.
  /// @see https://svgwg.org/svg2-draft/paths.html#ArcOutOfRangeParameters
  KRYS_NODISCARD List<NormalisedPathSegment> Normalise(Span<const PathSegment> segments) noexcept;

  /// @brief Appends what @p segment becomes at @p cursor, which stays where it is, when normalised.
  void AppendNormalised(List<NormalisedPathSegment> &result, const PathCursor &cursor,
                        const PathSegment &segment) noexcept;

  /// @brief The path @p segments make.
  KRYS_NODISCARD Path BuildPath(Span<const PathSegment> segments) noexcept;
}
