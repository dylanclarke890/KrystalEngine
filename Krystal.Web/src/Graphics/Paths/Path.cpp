/*
 * Copyright (C) 2003-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2006 Rob Buis <buis@kde.org>
 * Copyright (C) 2007 Eric Seidel <eric@webkit.org>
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

#include "Krystal.Web/Graphics/Paths/Path.hpp"
#include "Krystal.Core/Strings/TextStream.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Paint/PathStroker.hpp"
#include "Krystal.Web/Graphics/Context/NullGraphicsContext.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRoundedRect.hpp"
#include "Krystal.Web/Graphics/Paths/PathMeasure.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web
{
  namespace
  {
    KRYS_NODISCARD Vec2f ToPaint(const PointF &point) noexcept
    {
      return point.ToVec2f();
    }

    KRYS_NODISCARD PointF FromPaint(Vec2f point) noexcept
    {
      return {point.x, point.y};
    }

    /// @brief A rect's rounded corners as SVG's `rect` limits them: a negative radius takes the other's, both
    /// negative make no rounding, and neither goes past half the rect.
    /// @see https://svgwg.org/svg2-draft/shapes.html#RectElement
    KRYS_NODISCARD RoundedRect EvenlyRoundedRect(const RectF &rect, const SizeF &roundingRadii) noexcept
    {
      SizeF radius(roundingRadii);
      if (radius.Width() < 0)
      {
        radius.SetWidth(std::max<float>(radius.Height(), 0));
      }
      if (radius.Height() < 0)
      {
        radius.SetHeight(radius.Width());
      }
      radius.SetWidth(std::min(radius.Width(), rect.Width() / 2));
      radius.SetHeight(std::min(radius.Height(), rect.Height() / 2));
      return RoundedRect(rect, radius, radius, radius, radius);
    }

    /// @brief The stroke style a stroke style applier sets, 1 wide unless it says otherwise.
    KRYS_NODISCARD StrokeStyle
      CollectStrokeStyle(const Func<void(GraphicsContext &)> &strokeStyleApplier) noexcept
    {
      NullGraphicsContext context;
      context.SetStrokeThickness(1);
      if (strokeStyleApplier)
      {
        strokeStyleApplier(context);
      }
      return context.GetStrokeStyle();
    }

    const krys::Path EmptyPaintPath;
  }

  Path::Path(const List<PointF> &points) noexcept
  {
    if (points.size() < 2)
    {
      return;
    }
    MoveTo(points[0]);
    for (size_t i = 1; i < points.size(); ++i)
    {
      AddLineTo(points[i]);
    }
    CloseSubpath();
  }

  krys::Path &Path::Mutable() noexcept
  {
    if (!_data)
    {
      _data.emplace(AdoptRef(*new detail::SharedPaintPath({})));
    }
    return _data->Access().Path;
  }

  const krys::Path &Path::PaintPath() const noexcept
  {
    return _data ? (*_data)->Path : EmptyPaintPath;
  }

  Path Path::FromPaintPath(krys::Path path) noexcept
  {
    Path result;
    if (!path.IsEmpty())
    {
      result._data.emplace(AdoptRef(*new detail::SharedPaintPath(krys::move(path))));
    }
    return result;
  }

  bool Path::DefinitelyEqual(const Path &other) const noexcept
  {
    return PaintPath() == other.PaintPath();
  }

  void Path::MoveTo(const PointF &point) noexcept
  {
    Mutable().MoveTo(ToPaint(point));
  }

  void Path::AddLineTo(const PointF &point) noexcept
  {
    Mutable().LineTo(ToPaint(point));
  }

  void Path::AddQuadCurveTo(const PointF &controlPoint, const PointF &endPoint) noexcept
  {
    Mutable().QuadTo(ToPaint(controlPoint), ToPaint(endPoint));
  }

  void Path::AddBezierCurveTo(const PointF &controlPoint1, const PointF &controlPoint2,
                              const PointF &endPoint) noexcept
  {
    Mutable().CubicTo(ToPaint(controlPoint1), ToPaint(controlPoint2), ToPaint(endPoint));
  }

  void Path::AddArcTo(const PointF &corner, const PointF &end, float radius) noexcept
  {
    Mutable().AddArcTo(ToPaint(corner), ToPaint(end), radius);
  }

  void Path::AddArc(const PointF &center, float radius, float startAngle, float endAngle,
                    RotationDirection direction) noexcept
  {
    AddEllipse(center, radius, radius, 0, startAngle, endAngle, direction);
  }

  void Path::AddEllipse(const PointF &center, float radiusX, float radiusY, float rotation, float startAngle,
                        float endAngle, RotationDirection direction) noexcept
  {
    // Arcs can't be made of non-finite values.
    for (const float value : {radiusX, radiusY, rotation, startAngle, endAngle})
    {
      if (!std::isfinite(value))
      {
        return;
      }
    }
    Mutable().AddArc(ToPaint(center), {radiusX, radiusY}, startAngle, endAngle,
                     direction == RotationDirection::Counterclockwise, rotation);
  }

  void Path::AddEllipseInRect(const RectF &rect) noexcept
  {
    Mutable().AddEllipse(ToPaint(rect.Center()), {rect.Width() / 2, rect.Height() / 2});
  }

  void Path::AddRect(const RectF &rect) noexcept
  {
    Mutable().AddRect(rect);
  }

  void Path::AddRoundedRect(const RoundedRect &roundedRect) noexcept
  {
    if (roundedRect.IsEmpty())
    {
      return;
    }
    if (!roundedRect.IsRenderable())
    {
      AddRect(roundedRect.Rect());
      return;
    }
    Mutable().AddRoundedRect(roundedRect);
  }

  void Path::AddRoundedRect(const RectF &rect, const SizeF &roundingRadii) noexcept
  {
    if (rect.IsEmpty())
    {
      return;
    }
    Mutable().AddRoundedRect(EvenlyRoundedRect(rect, roundingRadii));
  }

  void Path::AddRoundedRect(const LayoutRoundedRect &roundedRect) noexcept
  {
    AddRoundedRect(RoundedRect(roundedRect));
  }

  void Path::CloseSubpath() noexcept
  {
    if (_data)
    {
      Mutable().Close();
    }
  }

  void Path::AddPath(const Path &path, const AffineTransform &transform) noexcept
  {
    if (path.IsEmpty() || !transform.IsInvertible())
    {
      return;
    }
    krys::Path transformed = path.PaintPath();
    transformed.Transform(transform);
    Mutable().AddPath(transformed);
  }

  void Path::ApplyElements(const PathElementApplier &applier) const noexcept
  {
    const auto &path = PaintPath();
    const auto points = path.Points();
    size_t index = 0;
    auto next = [&]
    {
      return FromPaint(points[index++]);
    };
    for (const auto verb : path.Verbs())
    {
      switch (verb)
      {
        case PathVerb::MoveTo: applier({PathElement::Type::MoveToPoint, {next()}}); break;
        case PathVerb::LineTo: applier({PathElement::Type::AddLineToPoint, {next()}}); break;
        case PathVerb::QuadTo:
        {
          const auto control = next();
          applier({PathElement::Type::AddQuadCurveToPoint, {control, next()}});
          break;
        }
        case PathVerb::CubicTo:
        {
          const auto control1 = next();
          const auto control2 = next();
          applier({PathElement::Type::AddCurveToPoint, {control1, control2, next()}});
          break;
        }
        case PathVerb::Close: applier({PathElement::Type::CloseSubpath, {}}); break;
      }
    }
  }

  bool Path::Contains(const PointF &point, WindRule rule) const noexcept
  {
    return !IsEmpty() && FastBoundingRect().Contains(point) && PaintPath().Contains(ToPaint(point), rule);
  }

  bool Path::StrokeContains(const PointF &point,
                            const Func<void(GraphicsContext &)> &strokeStyleApplier) const noexcept
  {
    if (IsEmpty())
    {
      return false;
    }
    PathStroker stroker;
    return stroker.Stroke(PaintPath(), CollectStrokeStyle(strokeStyleApplier), {})
      .Contains(ToPaint(point), WindRule::NonZero);
  }

  RectF Path::StrokeBoundingRect(const Func<void(GraphicsContext &)> &strokeStyleApplier) const noexcept
  {
    if (IsEmpty())
    {
      return {};
    }
    // The outline is made of polygons, so its points bound it.
    PathStroker stroker;
    return stroker.Stroke(PaintPath(), CollectStrokeStyle(strokeStyleApplier), {}).FastBoundingRect();
  }

  void Path::Clear() noexcept
  {
    _data = null;
  }

  void Path::Translate(const SizeF &delta) noexcept
  {
    Transform(AffineTransform::CreateTranslation(delta));
  }

  void Path::Transform(const AffineTransform &transform) noexcept
  {
    if (!IsEmpty() && !transform.IsIdentity())
    {
      Mutable().Transform(transform);
    }
  }

  bool Path::DefinitelySingleLine() const noexcept
  {
    const auto verbs = PaintPath().Verbs();
    return verbs.size() == 2 && verbs[0] == PathVerb::MoveTo && verbs[1] == PathVerb::LineTo;
  }

  float Path::Length() const noexcept
  {
    PathMeasure measure;
    ApplyElements([&measure](const PathElement &element) { (void)measure.Add(element); });
    return measure.Length();
  }

  PathMeasure Path::MeasureAtLength(float length) const noexcept
  {
    PathMeasure measure(length);
    ApplyElements([&measure](const PathElement &element) { (void)measure.Add(element); });
    return measure;
  }

  PointF Path::PointAtLength(float length) const noexcept
  {
    return MeasureAtLength(length).Point();
  }

  bool Path::IsClosed() const noexcept
  {
    const auto verbs = PaintPath().Verbs();
    return !verbs.empty() && verbs.back() == PathVerb::Close;
  }

  bool Path::HasSubpaths() const noexcept
  {
    const auto rect = FastBoundingRect();
    return rect.Width() || rect.Height();
  }

  PointF Path::CurrentPoint() const noexcept
  {
    return FromPaint(PaintPath().CurrentPoint().value_or(Vec2f {}));
  }

  RectF Path::FastBoundingRect() const noexcept
  {
    const auto &path = PaintPath();
    const auto points = path.Points();
    Maybe<RectF> bounds;
    auto add = [&](Vec2f point)
    {
      if (!bounds)
      {
        bounds = RectF {point.x, point.y, 0, 0};
      }
      else
      {
        bounds->Extend(FromPaint(point));
      }
    };
    Vec2f current {};
    Vec2f contourStart {};
    size_t index = 0;
    for (const auto verb : path.Verbs())
    {
      const size_t count = verb == PathVerb::QuadTo ? 2 : verb == PathVerb::CubicTo ? 3 : 1;
      switch (verb)
      {
        case PathVerb::MoveTo: current = contourStart = points[index++]; break;
        case PathVerb::Close:
          add(contourStart);
          current = contourStart;
          break;
        default:
          add(current);
          for (size_t i = 0; i < count; ++i)
          {
            add(points[index++]);
          }
          current = points[index - 1];
          break;
      }
    }
    if (!bounds)
    {
      return path.BoundingRect();
    }
    return *bounds;
  }

  RectF Path::BoundingRect() const noexcept
  {
    return PaintPath().BoundingRect();
  }

  TextStream &operator<<(TextStream &ts, const Path &path) noexcept
  {
    bool first = true;
    path.ApplyElements(
      [&](const PathElement &element)
      {
        if (!first)
        {
          ts << ", ";
        }
        first = false;
        const auto &points = element.Points;
        switch (element.ElementType)
        {
          case PathElement::Type::MoveToPoint:    ts << "move to " << points[0]; break;
          case PathElement::Type::AddLineToPoint: ts << "add line to " << points[0]; break;
          case PathElement::Type::AddQuadCurveToPoint:
            ts << "add quad curve to " << points[0] << ' ' << points[1];
            break;
          case PathElement::Type::AddCurveToPoint:
            ts << "add curve to " << points[0] << ' ' << points[1] << ' ' << points[2];
            break;
          case PathElement::Type::CloseSubpath: ts << "close subpath"; break;
        }
      });
    return ts;
  }
}
