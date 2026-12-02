/*
 * Copyright (C) 2003-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2006 Rob Buis <buis@kde.org>
 * Copyright (C) 2007-2008 Torch Mobile, Inc.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/DataRef.hpp"
#include "Krystal.Paint/WindRule.hpp"
#include "Krystal.Web/Graphics/Paths/PathElement.hpp"
#include "Krystal.Web/Graphics/Paths/PathImpl.hpp"
#include "Krystal.Web/Graphics/Paths/PathSegment.hpp"
#include <variant>

namespace krys
{
  class AffineTransform;
  class Path;
  class TextStream;
}

namespace krys::web
{
  class GraphicsContext;
  class LayoutRoundedRect;
  class PathTraversalState;

  /// @brief A path made of line, curve, arc and shape segments.
  /// FIXME: The platform path (`platformPath`, used where a segment can't produce elements or be transformed,
  /// and by `addPath`) comes with the graphics backend.
  class Path
  {
  public:
    Path() noexcept = default;

    Path(PathSegment &&) noexcept;

    Path(List<PathSegment> &&) noexcept;

    explicit Path(const List<PointF> &points) noexcept;

    Path(Ref<PathImpl> &&) noexcept;

    Path(const Path &) noexcept = default;

    Path(Path &&) noexcept = default;

    Path &operator=(const Path &) = default;

    Path &operator=(Path &&) = default;

    KRYS_NODISCARD bool DefinitelyEqual(const Path &) const noexcept;

    void MoveTo(const PointF &) noexcept;

    void AddLineTo(const PointF &) noexcept;

    void AddQuadCurveTo(const PointF &controlPoint, const PointF &endPoint) noexcept;

    void AddBezierCurveTo(const PointF &controlPoint1, const PointF &controlPoint2,
                          const PointF &endPoint) noexcept;

    void AddArcTo(const PointF &point1, const PointF &point2, float radius) noexcept;

    void AddArc(const PointF &, float radius, float startAngle, float endAngle, RotationDirection) noexcept;

    void AddEllipse(const PointF &, float radiusX, float radiusY, float rotation, float startAngle,
                    float endAngle, RotationDirection) noexcept;

    void AddEllipseInRect(const RectF &) noexcept;

    void AddRect(const RectF &) noexcept;

    void AddRoundedRect(const RoundedRect &,
                        PathRoundedRect::Strategy = PathRoundedRect::Strategy::PreferNative) noexcept;

    void AddRoundedRect(const RectF &, const SizeF &roundingRadii,
                        PathRoundedRect::Strategy = PathRoundedRect::Strategy::PreferNative) noexcept;

    void AddContinuousRoundedRect(const RectF &, float cornerRadius) noexcept;

    void AddContinuousRoundedRect(const RectF &, float cornerWidth, float cornerHeight) noexcept;

    void AddRoundedRect(const LayoutRoundedRect &) noexcept;

    void CloseSubpath() noexcept;

    void AddPath(const Path &, const AffineTransform &) noexcept;

    void ApplySegments(const PathSegmentApplier &) const noexcept;

    void ApplyElements(const PathElementApplier &) const noexcept;

    /// @brief Whether @p point is inside the path, filled with @p rule; curves are flattened into lines.
    KRYS_NODISCARD bool Contains(const PointF &point, WindRule rule = WindRule::NonZero) const noexcept;

    /// @brief The path as Krystal.Paint's, which renderers draw: arcs, ellipses and rounded rects become
    /// curves.
    KRYS_NODISCARD krys::Path PaintPath() const noexcept;

    /// @brief A path of @p path's lines and curves.
    KRYS_NODISCARD static Path FromPaintPath(const krys::Path &path) noexcept;

    /// @brief Whether @p point is inside the path stroked as @p strokeStyleApplier sets up a graphics
    /// context, as Krystal.Paint's stroker strokes it.
    KRYS_NODISCARD bool
      StrokeContains(const PointF &point,
                     const Func<void(GraphicsContext &)> &strokeStyleApplier) const noexcept;

    void Clear() noexcept;

    void Translate(const SizeF &delta) noexcept;

    void Transform(const AffineTransform &) noexcept;

    KRYS_NODISCARD constexpr static float CircleControlPoint() noexcept
    {
      return PathImpl::CircleControlPoint();
    }

    KRYS_NODISCARD Maybe<PathSegment> SingleSegment() const noexcept;

    KRYS_NODISCARD Maybe<PathDataLine> SingleDataLine() const noexcept;

    KRYS_NODISCARD bool IsEmpty() const noexcept;

    KRYS_NODISCARD bool DefinitelySingleLine() const noexcept;

    KRYS_NODISCARD const PathSegment *SingleSegmentIfExists() const noexcept
    {
      return AsSingle();
    }

    KRYS_NODISCARD const List<PathSegment> *SegmentsIfExists() const noexcept;

    KRYS_NODISCARD List<PathSegment> Segments() const noexcept;

    KRYS_NODISCARD float Length() const noexcept;

    KRYS_NODISCARD bool IsClosed() const noexcept;

    KRYS_NODISCARD bool HasSubpaths() const noexcept;

    KRYS_NODISCARD PointF CurrentPoint() const noexcept;

    KRYS_NODISCARD PathTraversalState TraversalStateAtLength(float length) const noexcept;

    KRYS_NODISCARD PointF PointAtLength(float length) const noexcept;

    KRYS_NODISCARD RectF FastBoundingRect() const noexcept;

    KRYS_NODISCARD RectF BoundingRect() const noexcept;

    /// @brief The bounds of the path stroked as @p strokeStyleApplier sets up a graphics context (a solid
    /// stroke 1 wide without one), as Krystal.Paint's stroker strokes it.
    KRYS_NODISCARD RectF
      StrokeBoundingRect(const Func<void(GraphicsContext &)> &strokeStyleApplier = {}) const noexcept;

  private:
    PathImpl &SetImpl(Ref<PathImpl> &&) noexcept;

    PathImpl &EnsureImpl() noexcept;

    KRYS_NODISCARD PathSegment *AsSingle() noexcept
    {
      return std::get_if<PathSegment>(&_data);
    }

    KRYS_NODISCARD const PathSegment *AsSingle() const noexcept
    {
      return std::get_if<PathSegment>(&_data);
    }

    KRYS_NODISCARD PathImpl *AsImpl() noexcept;

    KRYS_NODISCARD const PathImpl *AsImpl() const noexcept;

    KRYS_NODISCARD Maybe<PointF> InitialMoveToPoint() const noexcept;

    Variant<std::monostate, PathSegment, DataRef<PathImpl>> _data;
  };

  inline Path::Path(PathSegment &&segment) noexcept : _data(krys::move(segment))
  {
  }

  inline bool Path::IsEmpty() const noexcept
  {
    return std::holds_alternative<std::monostate>(_data);
  }

  inline void Path::MoveTo(const PointF &point) noexcept
  {
    if (IsEmpty())
    {
      _data = PathSegment(PathMoveTo {point});
    }
    else
    {
      EnsureImpl().Add(PathMoveTo {point});
    }
  }

  inline void Path::AddLineTo(const PointF &point) noexcept
  {
    if (auto initial = InitialMoveToPoint())
    {
      _data = PathSegment(PathDataLine {*initial, point});
    }
    else
    {
      EnsureImpl().Add(PathLineTo {point});
    }
  }

  inline void Path::AddQuadCurveTo(const PointF &controlPoint, const PointF &endPoint) noexcept
  {
    if (auto initial = InitialMoveToPoint())
    {
      _data = PathSegment(PathDataQuadCurve {*initial, controlPoint, endPoint});
    }
    else
    {
      EnsureImpl().Add(PathQuadCurveTo {controlPoint, endPoint});
    }
  }

  inline void Path::AddBezierCurveTo(const PointF &controlPoint1, const PointF &controlPoint2,
                                     const PointF &endPoint) noexcept
  {
    if (auto initial = InitialMoveToPoint())
    {
      _data = PathSegment(PathDataBezierCurve {*initial, controlPoint1, controlPoint2, endPoint});
    }
    else
    {
      EnsureImpl().Add(PathBezierCurveTo {controlPoint1, controlPoint2, endPoint});
    }
  }

  inline void Path::AddArcTo(const PointF &point1, const PointF &point2, float radius) noexcept
  {
    if (auto initial = InitialMoveToPoint())
    {
      _data = PathSegment(PathDataArc {*initial, point1, point2, radius});
    }
    else
    {
      EnsureImpl().Add(PathArcTo {point1, point2, radius});
    }
  }

  inline void Path::AddArc(const PointF &point, float radius, float startAngle, float endAngle,
                           RotationDirection direction) noexcept
  {
    // Platform arc routines hang or crash when passed a non-finite radius or angle.
    if (!std::isfinite(radius) || !std::isfinite(startAngle) || !std::isfinite(endAngle))
    {
      return;
    }

    if (IsEmpty())
    {
      _data = PathSegment(PathArc {point, radius, startAngle, endAngle, direction});
    }
    else
    {
      EnsureImpl().Add(PathArc {point, radius, startAngle, endAngle, direction});
    }
  }

  inline void Path::AddEllipse(const PointF &point, float radiusX, float radiusY, float rotation,
                               float startAngle, float endAngle, RotationDirection direction) noexcept
  {
    if (IsEmpty())
    {
      _data = PathSegment(PathEllipse {point, radiusX, radiusY, rotation, startAngle, endAngle, direction});
    }
    else
    {
      EnsureImpl().Add(PathEllipse {point, radiusX, radiusY, rotation, startAngle, endAngle, direction});
    }
  }

  inline void Path::AddEllipseInRect(const RectF &rect) noexcept
  {
    if (IsEmpty())
    {
      _data = PathSegment(PathEllipseInRect {rect});
    }
    else
    {
      EnsureImpl().Add(PathEllipseInRect {rect});
    }
  }

  inline void Path::AddRect(const RectF &rect) noexcept
  {
    if (IsEmpty())
    {
      _data = PathSegment(PathRect {rect});
    }
    else
    {
      EnsureImpl().Add(PathRect {rect});
    }
  }

  inline void Path::CloseSubpath() noexcept
  {
    if (std::holds_alternative<std::monostate>(_data))
    {
      return;
    }
    if (const auto *segment = std::get_if<PathSegment>(&_data))
    {
      const auto *data = &segment->GetData();
      if (auto *arc = std::get_if<PathArc>(data))
      {
        _data = PathSegment(PathClosedArc {*arc});
        return;
      }
      if (std::holds_alternative<PathCloseSubpath>(*data))
      {
        return;
      }
    }
    auto &impl = EnsureImpl();
    if (impl.IsClosed())
    {
      return;
    }
    impl.Add(PathCloseSubpath {});
  }

  inline PointF Path::CurrentPoint() const noexcept
  {
    if (std::holds_alternative<std::monostate>(_data))
    {
      return {0, 0};
    }
    if (const auto *segment = std::get_if<PathSegment>(&_data))
    {
      PointF lastMoveToPoint;
      return segment->CalculateEndPoint({}, lastMoveToPoint);
    }
    return AsImpl()->CurrentPoint();
  }

  inline Maybe<PointF> Path::InitialMoveToPoint() const noexcept
  {
    if (std::holds_alternative<std::monostate>(_data))
    {
      return PointF {0, 0};
    }
    if (const auto *segment = std::get_if<PathSegment>(&_data))
    {
      if (const auto *moveTo = std::get_if<PathMoveTo>(&segment->GetData()))
      {
        return moveTo->Point;
      }
    }
    return std::nullopt;
  }

  TextStream &operator<<(TextStream &ts, const Path &path) noexcept;
}
