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

#include "Krystal.Core/Memory/DataRef.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Paint/Path.hpp"
#include "Krystal.Paint/WindRule.hpp"
#include "Krystal.Web/Graphics/Paths/PathElement.hpp"
#include "Krystal.Web/Graphics/Paths/RotationDirection.hpp"

namespace krys
{
  class AffineTransform;
  class TextStream;
}

namespace krys::web
{
  class GraphicsContext;
  class LayoutRoundedRect;
  class PathMeasure;

  namespace detail
  {
    /// @brief A path's Krystal.Paint path, shared between copies of the path until one changes it.
    struct SharedPaintPath final : ThreadSafeRefCounted<SharedPaintPath>
    {
      krys::Path Path;

      explicit SharedPaintPath(krys::Path path) noexcept : Path(krys::move(path))
      {
      }

      KRYS_NODISCARD Ref<SharedPaintPath> Copy() const noexcept
      {
        return AdoptRef(*new SharedPaintPath(Path));
      }

      KRYS_NODISCARD bool operator==(const SharedPaintPath &other) const noexcept
      {
        return Path == other.Path;
      }
    };
  }

  /// @brief A path of lines and curves, with the shapes (rects, rounded rects, ellipses and arcs) CSS,
  /// SVG and the canvas add made of them, as Krystal.Paint draws it.
  /// @note Copies share the path until one changes it.
  class Path
  {
  private:
    Maybe<DataRef<detail::SharedPaintPath>> _data;

  public:
    Path() noexcept = default;

    /// @brief A closed polygon through @p points (empty if there are fewer than 2).
    explicit Path(const List<PointF> &points) noexcept;

    KRYS_NODISCARD bool DefinitelyEqual(const Path &other) const noexcept;

    void MoveTo(const PointF &point) noexcept;

    /// @brief A line from the current point, or a move to @p point if there's none.
    void AddLineTo(const PointF &point) noexcept;

    void AddQuadCurveTo(const PointF &controlPoint, const PointF &endPoint) noexcept;

    void AddBezierCurveTo(const PointF &controlPoint1, const PointF &controlPoint2,
                          const PointF &endPoint) noexcept;

    /// @brief The canvas `arcTo`: an arc of @p radius touching the lines from the current point to @p corner
    /// and from @p corner to @p end, joined to the current point by a line.
    void AddArcTo(const PointF &corner, const PointF &end, float radius) noexcept;

    /// @brief An arc of a circle, from @p startAngle to @p endAngle (radians, clockwise from the x-axis),
    /// joined to the current point by a line. Non-finite values add nothing.
    void AddArc(const PointF &center, float radius, float startAngle, float endAngle,
                RotationDirection direction) noexcept;

    /// @brief An arc of an ellipse turned by @p rotation (radians), as @ref AddArc.
    void AddEllipse(const PointF &center, float radiusX, float radiusY, float rotation, float startAngle,
                    float endAngle, RotationDirection direction) noexcept;

    /// @brief A closed ellipse filling @p rect, from its rightmost point clockwise.
    void AddEllipseInRect(const RectF &rect) noexcept;

    /// @brief A closed rect, clockwise from its top left corner.
    void AddRect(const RectF &rect) noexcept;

    /// @brief A closed rounded rect, clockwise from the left end of its top edge. Radii that don't fit make
    /// it a plain rect; an empty one adds nothing.
    void AddRoundedRect(const RoundedRect &roundedRect) noexcept;

    /// @brief A rounded rect with the same radii at each corner, limited as SVG's `rect` limits them.
    void AddRoundedRect(const RectF &rect, const SizeF &roundingRadii) noexcept;

    void AddRoundedRect(const LayoutRoundedRect &roundedRect) noexcept;

    /// @brief Closes the current subpath, if there's one that isn't closed.
    void CloseSubpath() noexcept;

    /// @brief Adds @p path's subpaths, transformed by @p transform (nothing if it isn't invertible).
    void AddPath(const Path &path, const AffineTransform &transform) noexcept;

    void ApplyElements(const PathElementApplier &applier) const noexcept;

    /// @brief Whether @p point is inside the path, filled with @p rule; curves are flattened into lines.
    KRYS_NODISCARD bool Contains(const PointF &point, WindRule rule = WindRule::NonZero) const noexcept;

    /// @brief The path as Krystal.Paint's, which renderers draw.
    KRYS_NODISCARD const krys::Path &PaintPath() const noexcept KRYS_LIFETIME_BOUND;

    KRYS_NODISCARD static Path FromPaintPath(krys::Path path) noexcept;

    /// @brief Whether @p point is inside the path stroked as @p strokeStyleApplier sets up a graphics
    /// context, as Krystal.Paint's stroker strokes it.
    KRYS_NODISCARD bool
      StrokeContains(const PointF &point,
                     const Func<void(GraphicsContext &)> &strokeStyleApplier) const noexcept;

    void Clear() noexcept;

    void Translate(const SizeF &delta) noexcept;

    void Transform(const AffineTransform &transform) noexcept;

    KRYS_NODISCARD constexpr static float CircleControlPoint() noexcept
    {
      // 1 - kappa, where kappa = 4 * (sqrt(2) - 1) / 3: where a cubic bezier's control points go to
      // approximate a quarter circle.
      return 0.447715f;
    }

    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      return !_data;
    }

    /// @brief Whether the path is a move and a line.
    KRYS_NODISCARD bool DefinitelySingleLine() const noexcept;

    KRYS_NODISCARD float Length() const noexcept;

    /// @brief Whether the last subpath is closed.
    KRYS_NODISCARD bool IsClosed() const noexcept;

    /// @brief Whether what the path draws covers any extent (an area, or a line's length).
    KRYS_NODISCARD bool HasSubpaths() const noexcept;

    /// @brief Where the next segment starts (the origin for an empty path).
    KRYS_NODISCARD PointF CurrentPoint() const noexcept;

    /// @brief The point and direction @p length along the path.
    KRYS_NODISCARD PathMeasure MeasureAtLength(float length) const noexcept;

    KRYS_NODISCARD PointF PointAtLength(float length) const noexcept;

    /// @brief The bounds of what the path draws, including its curves' control points. A move nothing's
    /// drawn from doesn't count, unless nothing is drawn at all.
    KRYS_NODISCARD RectF FastBoundingRect() const noexcept;

    /// @brief The exact bounds of what the path draws, as @ref FastBoundingRect but to its curves' extents.
    KRYS_NODISCARD RectF BoundingRect() const noexcept;

    /// @brief The bounds of the path stroked as @p strokeStyleApplier sets up a graphics context (a solid
    /// stroke 1 wide without one), as Krystal.Paint's stroker strokes it.
    KRYS_NODISCARD RectF
      StrokeBoundingRect(const Func<void(GraphicsContext &)> &strokeStyleApplier = {}) const noexcept;

  private:
    /// @brief The path for changing, unshared first.
    KRYS_NODISCARD krys::Path &Mutable() noexcept KRYS_LIFETIME_BOUND;
  };

  TextStream &operator<<(TextStream &ts, const Path &path) noexcept;
}
