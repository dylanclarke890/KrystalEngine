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

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Strings/TextStream.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Paint/PathStroker.hpp"
#include "Krystal.Web/Graphics/Context/NullGraphicsContext.hpp"
#include "Krystal.Web/Graphics/Paths/PathTraversalState.hpp"

namespace krys::web
{
  namespace
  {
    /// @brief Builds Krystal.Paint's path from a path's segments.
    class PaintPathBuilder
    {
    private:
      krys::Path _path;

    public:
      void Add(const PathSegment &segment) noexcept
      {
        std::visit([&](const auto &data) { AddData(data); }, segment.GetData());
      }

      KRYS_NODISCARD krys::Path Take() noexcept
      {
        return krys::move(_path);
      }

    private:
      void AddData(const PathMoveTo &data) noexcept
      {
        _path.MoveTo(data.Point.ToVec2f());
      }

      void AddData(const PathLineTo &data) noexcept
      {
        _path.LineTo(data.Point.ToVec2f());
      }

      void AddData(const PathQuadCurveTo &data) noexcept
      {
        _path.QuadTo(data.ControlPoint.ToVec2f(), data.EndPoint.ToVec2f());
      }

      void AddData(const PathBezierCurveTo &data) noexcept
      {
        _path.CubicTo(data.ControlPoint1.ToVec2f(), data.ControlPoint2.ToVec2f(), data.EndPoint.ToVec2f());
      }

      void AddData(const PathArcTo &data) noexcept
      {
        _path.AddArcTo(data.ControlPoint1.ToVec2f(), data.ControlPoint2.ToVec2f(), data.Radius);
      }

      void AddData(const PathArc &data) noexcept
      {
        AddEllipse(data.Center, data.Radius, data.Radius, 0.f, data.StartAngle, data.EndAngle,
                   data.Direction);
      }

      void AddData(const PathClosedArc &data) noexcept
      {
        AddData(data.Arc);
        _path.Close();
      }

      void AddData(const PathEllipse &data) noexcept
      {
        AddEllipse(data.Center, data.RadiusX, data.RadiusY, data.Rotation, data.StartAngle, data.EndAngle,
                   data.Direction);
      }

      void AddData(const PathEllipseInRect &data) noexcept
      {
        const auto &rect = data.Rect;
        _path.AddEllipse(rect.Center().ToVec2f(), {rect.Width() / 2.f, rect.Height() / 2.f});
      }

      void AddData(const PathRect &data) noexcept
      {
        _path.AddRect(data.Rect);
      }

      void AddData(const PathRoundedRect &data) noexcept
      {
        _path.AddRoundedRect(data.RoundedRect);
      }

      void AddData(const PathDataLine &data) noexcept
      {
        _path.MoveTo(data.Start.ToVec2f());
        _path.LineTo(data.End.ToVec2f());
      }

      void AddData(const PathDataQuadCurve &data) noexcept
      {
        _path.MoveTo(data.Start.ToVec2f());
        _path.QuadTo(data.ControlPoint.ToVec2f(), data.EndPoint.ToVec2f());
      }

      void AddData(const PathDataBezierCurve &data) noexcept
      {
        _path.MoveTo(data.Start.ToVec2f());
        _path.CubicTo(data.ControlPoint1.ToVec2f(), data.ControlPoint2.ToVec2f(), data.EndPoint.ToVec2f());
      }

      void AddData(const PathDataArc &data) noexcept
      {
        _path.MoveTo(data.Start.ToVec2f());
        _path.AddArcTo(data.ControlPoint1.ToVec2f(), data.ControlPoint2.ToVec2f(), data.Radius);
      }

      void AddData(const PathCloseSubpath &) noexcept
      {
        _path.Close();
      }

      void AddEllipse(const PointF &centre, float radiusX, float radiusY, float rotation, float startAngle,
                      float endAngle, RotationDirection direction) noexcept
      {
        _path.AddArc(centre.ToVec2f(), {radiusX, radiusY}, startAngle, endAngle,
                     direction == RotationDirection::Counterclockwise, rotation);
      }
    };
  }

  Path::Path(const List<PointF> &points) noexcept : _data(DataRef<PathStream> {PathStream::Create(points)})
  {
  }

  Path::Path(List<PathSegment> &&segments) noexcept
  {
    if (segments.empty())
    {
      return;
    }

    if (segments.size() == 1)
    {
      _data = krys::move(segments[0]);
    }
    else
    {
      _data = DataRef<PathStream> {PathStream::Create(krys::move(segments))};
    }
  }

  bool Path::DefinitelyEqual(const Path &other) const noexcept
  {
    if (&other == this)
    {
      return true;
    }

    return krys::SwitchOn(
      _data, [&](std::monostate) { return other.IsEmpty(); },
      [&](const PathSegment &segment)
      {
        auto otherSegment = other.SingleSegment();
        return otherSegment && segment == otherSegment.value();
      },
      [&](const DataRef<PathStream> &impl)
      {
        if (auto singleSegment = impl->SingleSegment())
        {
          auto otherSegment = other.SingleSegment();
          return otherSegment && singleSegment == otherSegment.value();
        }

        return impl.get() && other.AsImpl() && impl->DefinitelyEqual(*other.AsImpl());
      });
  }

  PathStream &Path::SetImpl(Ref<PathStream> &&impl) noexcept
  {
    auto &pathImpl = *impl;
    _data = DataRef<PathStream> {krys::move(impl)};
    return pathImpl;
  }

  PathStream &Path::EnsureImpl() noexcept
  {
    if (auto segment = AsSingle())
    {
      return SetImpl(PathStream::Create(krys::move(*segment)));
    }

    if (auto *impl = AsImpl())
    {
      return *impl;
    }
    krys_debug_assert_msg(false, "Unreachable"); // Impl is never empty.
    return SetImpl(PathStream::Create());
  }

  PathStream *Path::AsImpl() noexcept
  {
    if (auto ref = std::get_if<DataRef<PathStream>>(&_data))
    {
      return &ref->Access();
    }
    return nullptr;
  }

  const PathStream *Path::AsImpl() const noexcept
  {
    if (auto ref = std::get_if<DataRef<PathStream>>(&_data))
    {
      return ref->get();
    }
    return nullptr;
  }

  KRYS_NODISCARD static RoundedRect CalculateEvenRoundedRect(const RectF &rect,
                                                             const SizeF &roundingRadii) noexcept
  {
    SizeF radius(roundingRadii);
    SizeF halfSize = rect.Size() / 2;

    // Apply the SVG corner radius constraints, per the rect section of the SVG shapes spec: if
    // one of rx,ry is negative, then the other corner radius value is used. If both values are
    // negative then rx = ry = 0. If rx is greater than half of the width of the rectangle
    // then set rx to half of the width; ry is handled similarly.

    if (radius.Width() < 0)
    {
      radius.SetWidth(std::max<float>(radius.Height(), 0));
    }

    if (radius.Height() < 0)
    {
      radius.SetHeight(radius.Width());
    }

    if (radius.Width() > halfSize.Width())
    {
      radius.SetWidth(halfSize.Width());
    }

    if (radius.Height() > halfSize.Height())
    {
      radius.SetHeight(halfSize.Height());
    }

    return RoundedRect(rect, radius, radius, radius, radius);
  }

  void Path::AddRoundedRect(const RoundedRect &roundedRect) noexcept
  {
    if (roundedRect.IsEmpty())
    {
      return;
    }

    if (!roundedRect.IsRenderable())
    {
      // If all the radii cannot be accommodated, return a rect.
      AddRect(roundedRect.Rect());
      return;
    }

    if (IsEmpty())
    {
      _data = PathSegment(PathRoundedRect {roundedRect});
    }
    else
    {
      EnsureImpl().Add(PathRoundedRect {roundedRect});
    }
  }

  void Path::AddRoundedRect(const RectF &rect, const SizeF &roundingRadii) noexcept
  {
    if (rect.IsEmpty())
    {
      return;
    }

    if (IsEmpty())
    {
      _data = PathSegment(PathRoundedRect {CalculateEvenRoundedRect(rect, roundingRadii)});
    }
    else
    {
      EnsureImpl().Add(PathRoundedRect {CalculateEvenRoundedRect(rect, roundingRadii)});
    }
  }

  void Path::AddRoundedRect(const LayoutRoundedRect &rect) noexcept
  {
    AddRoundedRect(RoundedRect(rect));
  }

  void Path::AddPath(const Path &path, const AffineTransform &transform) noexcept
  {
    if (path.IsEmpty() || !transform.IsInvertible())
    {
      return;
    }

    // FIXME: This should inspect the incoming path and add just the segments if possible.
    // Without a platform path, the path is transformed on its own (segments that can't be transformed become
    // their elements) and its segments added.
    Path transformed(path);
    transformed.Transform(transform);
    if (IsEmpty())
    {
      SetImpl(PathStream::Create());
    }
    for (auto segment : transformed.Segments())
    {
      EnsureImpl().AddSegment(krys::move(segment));
    }
  }

  void Path::ApplySegments(const PathSegmentApplier &applier) const noexcept
  {
    if (auto segment = AsSingle())
    {
      applier(*segment);
    }
    else if (auto *impl = AsImpl())
    {
      impl->ApplySegments(applier);
    }
  }

  bool Path::Contains(const PointF &point, WindRule rule) const noexcept
  {
    if (IsEmpty() || !FastBoundingRect().Contains(point))
    {
      return false;
    }

    return PaintPath().Contains(point.ToVec2f(), rule);
  }

  krys::Path Path::PaintPath() const noexcept
  {
    PaintPathBuilder builder;
    ApplySegments([&](const PathSegment &segment) { builder.Add(segment); });
    return builder.Take();
  }

  Path Path::FromPaintPath(const krys::Path &path) noexcept
  {
    Path result;
    const auto points = path.Points();
    size_t index = 0u;
    auto next = [&]
    {
      const auto point = points[index++];
      return PointF(point.x, point.y);
    };
    for (const auto verb : path.Verbs())
    {
      switch (verb)
      {
        case PathVerb::MoveTo: result.MoveTo(next()); break;
        case PathVerb::LineTo: result.AddLineTo(next()); break;
        case PathVerb::QuadTo:
        {
          const auto control = next();
          result.AddQuadCurveTo(control, next());
          break;
        }
        case PathVerb::CubicTo:
        {
          const auto control1 = next();
          const auto control2 = next();
          result.AddBezierCurveTo(control1, control2, next());
          break;
        }
        case PathVerb::Close: result.CloseSubpath(); break;
      }
    }
    return result;
  }

  namespace
  {
    /// @brief A rounded rect as a closed subpath of lines and quarter-ellipse beziers, clockwise from the end
    /// of its top left corner.
    KRYS_NODISCARD SmallList<PathSegment, 10> BeziersForRoundedRect(const RoundedRect &roundedRect) noexcept
    {
      const auto &radii = roundedRect.GetRadii();
      const auto &rect = roundedRect.Rect();

      const auto &topLeftRadius = radii.TopLeft();
      const auto &topRightRadius = radii.TopRight();
      const auto &bottomLeftRadius = radii.BottomLeft();
      const auto &bottomRightRadius = radii.BottomRight();

      SmallList<PathSegment, 10> segments;
      segments.push_back(PathSegment(PathMoveTo {PointF(rect.X() + topLeftRadius.Width(), rect.Y())}));

      segments.push_back(PathSegment(PathLineTo {PointF(rect.MaxX() - topRightRadius.Width(), rect.Y())}));
      if (topRightRadius.Width() > 0 || topRightRadius.Height() > 0)
      {
        segments.push_back(PathSegment(PathBezierCurveTo {
          PointF(rect.MaxX() - topRightRadius.Width() * Path::CircleControlPoint(), rect.Y()),
          PointF(rect.MaxX(), rect.Y() + topRightRadius.Height() * Path::CircleControlPoint()),
          PointF(rect.MaxX(), rect.Y() + topRightRadius.Height())}));
      }

      segments.push_back(
        PathSegment(PathLineTo {PointF(rect.MaxX(), rect.MaxY() - bottomRightRadius.Height())}));

      if (bottomRightRadius.Width() > 0 || bottomRightRadius.Height() > 0)
      {
        segments.push_back(PathSegment(PathBezierCurveTo {
          PointF(rect.MaxX(), rect.MaxY() - bottomRightRadius.Height() * Path::CircleControlPoint()),
          PointF(rect.MaxX() - bottomRightRadius.Width() * Path::CircleControlPoint(), rect.MaxY()),
          PointF(rect.MaxX() - bottomRightRadius.Width(), rect.MaxY())}));
      }

      segments.push_back(PathSegment(PathLineTo {PointF(rect.X() + bottomLeftRadius.Width(), rect.MaxY())}));
      if (bottomLeftRadius.Width() > 0 || bottomLeftRadius.Height() > 0)
      {
        segments.push_back(PathSegment(PathBezierCurveTo {
          PointF(rect.X() + bottomLeftRadius.Width() * Path::CircleControlPoint(), rect.MaxY()),
          PointF(rect.X(), rect.MaxY() - bottomLeftRadius.Height() * Path::CircleControlPoint()),
          PointF(rect.X(), rect.MaxY() - bottomLeftRadius.Height())}));
      }

      segments.push_back(PathSegment(PathLineTo {PointF(rect.X(), rect.Y() + topLeftRadius.Height())}));

      if (topLeftRadius.Width() > 0 || topLeftRadius.Height() > 0)
      {
        segments.push_back(PathSegment(
          PathBezierCurveTo {PointF(rect.X(), rect.Y() + topLeftRadius.Height() * Path::CircleControlPoint()),
                             PointF(rect.X() + topLeftRadius.Width() * Path::CircleControlPoint(), rect.Y()),
                             PointF(rect.X() + topLeftRadius.Width(), rect.Y())}));
      }

      segments.push_back(PathSegment(PathCloseSubpath {}));
      krys_debug_assert(segments.size()
                        <= 10); // Update the preallocated vector size and call sites if the amount changes.
      return segments;
    }
  }

  void Path::ApplyElements(const PathElementApplier &applier) const noexcept
  {
    if (IsEmpty())
    {
      return;
    }

    auto segment = AsSingle();
    if (segment && segment->ApplyElements(applier))
    {
      return;
    }

    auto *impl = AsImpl();
    if (impl && impl->ApplyElements(applier))
    {
      return;
    }

    // There's no platform path to flatten the segments that can't produce elements, so rects become lines,
    // rounded rects and ellipses become beziers (BeziersForRoundedRect), and arcs become beziers after the
    // current point.
    Maybe<PointF> currentPoint;
    PointF subpathStart;
    PathElementApplier tracking = [&](const PathElement &element)
    {
      switch (element.ElementType)
      {
        case PathElement::Type::MoveToPoint:
          subpathStart = element.Points[0];
          currentPoint = element.Points[0];
          break;
        case PathElement::Type::AddLineToPoint:      currentPoint = element.Points[0]; break;
        case PathElement::Type::AddQuadCurveToPoint: currentPoint = element.Points[1]; break;
        case PathElement::Type::AddCurveToPoint:     currentPoint = element.Points[2]; break;
        case PathElement::Type::CloseSubpath:        currentPoint = subpathStart; break;
      }
      applier(element);
    };
    ApplySegments(
      [&tracking, &currentPoint](const PathSegment &segment)
      {
        const auto &applier = tracking;
        if (segment.ApplyElements(applier))
        {
          return;
        }

        const bool flattened =
          SwitchOn(segment.GetData(),
                   [&]<typename TData>(const TData &data)
                   {
                     if constexpr (requires { data.ApplyFlattenedElements(currentPoint, applier); })
                     {
                       data.ApplyFlattenedElements(currentPoint, applier);
                       return true;
                     }
                     else
                     {
                       return false;
                     }
                   });
        if (flattened)
        {
          return;
        }

        auto applyBeziers = [&applier](const RoundedRect &roundedRect)
        {
          for (const auto &bezierSegment : BeziersForRoundedRect(roundedRect))
          {
            (void)bezierSegment.ApplyElements(applier);
          }
        };

        if (const auto *rect = std::get_if<PathRect>(&segment.GetData()))
        {
          // As a platform path adds a rect: a closed subpath clockwise from its top left corner.
          const auto &r = rect->Rect;
          applier({PathElement::Type::MoveToPoint, {r.MinXMinYCorner()}});
          applier({PathElement::Type::AddLineToPoint, {r.MaxXMinYCorner()}});
          applier({PathElement::Type::AddLineToPoint, {r.MaxXMaxYCorner()}});
          applier({PathElement::Type::AddLineToPoint, {r.MinXMaxYCorner()}});
          applier({PathElement::Type::CloseSubpath, {}});
        }
        else if (const auto *roundedRect = std::get_if<PathRoundedRect>(&segment.GetData()))
        {
          applyBeziers(roundedRect->RoundedRect);
        }
        else if (const auto *ellipse = std::get_if<PathEllipseInRect>(&segment.GetData()))
        {
          applyBeziers(RoundedRect(
            ellipse->Rect, RoundedRect::Radii(ellipse->Rect.Width() / 2, ellipse->Rect.Height() / 2)));
        }
      });
  }

  void Path::Clear() noexcept
  {
    _data = std::monostate {};
  }

  void Path::Translate(const SizeF &delta) noexcept
  {
    Transform(AffineTransform::CreateTranslation(delta));
  }

  void Path::Transform(const AffineTransform &transform) noexcept
  {
    if (transform.IsIdentity() || IsEmpty())
    {
      return;
    }

    auto segment = AsSingle();
    if (segment && segment->Transform(transform))
    {
      return;
    }

    auto *impl = AsImpl();
    if (impl && impl->Transform(transform))
    {
      return;
    }

    // There's no platform path to transform the segments that can't be transformed themselves, so the path is
    // rebuilt from its elements, transformed.
    // FIXME: The segments that can't produce elements either (see ApplyElements) need a platform path;
    // they're dropped.
    Path transformed;
    ApplyElements(
      [&](const PathElement &element)
      {
        const auto &points = element.Points;
        switch (element.ElementType)
        {
          case PathElement::Type::MoveToPoint:    transformed.MoveTo(transform.MapPoint(points[0])); break;
          case PathElement::Type::AddLineToPoint: transformed.AddLineTo(transform.MapPoint(points[0])); break;
          case PathElement::Type::AddQuadCurveToPoint:
            transformed.AddQuadCurveTo(transform.MapPoint(points[0]), transform.MapPoint(points[1]));
            break;
          case PathElement::Type::AddCurveToPoint:
            transformed.AddBezierCurveTo(transform.MapPoint(points[0]), transform.MapPoint(points[1]),
                                         transform.MapPoint(points[2]));
            break;
          case PathElement::Type::CloseSubpath: transformed.CloseSubpath(); break;
        }
      });
    *this = krys::move(transformed);
  }

  Maybe<PathSegment> Path::SingleSegment() const noexcept
  {
    if (auto segment = AsSingle())
    {
      return *segment;
    }

    if (auto *impl = AsImpl())
    {
      return impl->SingleSegment();
    }

    return std::nullopt;
  }

  Maybe<PathDataLine> Path::SingleDataLine() const noexcept
  {
    if (auto segment = SingleSegment())
    {
      if (auto *line = std::get_if<PathDataLine>(&segment->GetData()))
      {
        return *line;
      }
    }
    return std::nullopt;
  }

  bool Path::DefinitelySingleLine() const noexcept
  {
    return !!SingleDataLine();
  }

  List<PathSegment> Path::Segments() const noexcept
  {
    if (const auto *impl = AsImpl())
    {
      return impl->Segments();
    }
    List<PathSegment> segments;
    if (const auto *segment = AsSingle())
    {
      segments.push_back(*segment);
    }
    return segments;
  }

  float Path::Length() const noexcept
  {
    PathTraversalState traversalState(PathTraversalState::Action::TotalLength);

    ApplyElements([&traversalState](const PathElement &element)
                  { (void)traversalState.ProcessPathElement(element); });

    return traversalState.TotalLength();
  }

  bool Path::IsClosed() const noexcept
  {
    if (auto segment = AsSingle())
    {
      return segment->ClosesSubpath();
    }

    if (auto *impl = AsImpl())
    {
      return impl->IsClosed();
    }

    return false;
  }

  PathTraversalState Path::TraversalStateAtLength(float length) const noexcept
  {
    PathTraversalState traversalState(PathTraversalState::Action::VectorAtLength, length);

    ApplyElements([&traversalState](const PathElement &element)
                  { (void)traversalState.ProcessPathElement(element); });

    return traversalState;
  }

  PointF Path::PointAtLength(float length) const noexcept
  {
    return TraversalStateAtLength(length).Current();
  }

  bool Path::HasSubpaths() const noexcept
  {
    // Whether it covers any extent.
    const auto rect = FastBoundingRect();
    return rect.Width() || rect.Height();
  }

  RectF Path::FastBoundingRect() const noexcept
  {
    if (auto *segment = AsSingle())
    {
      return segment->FastBoundingRect();
    }

    if (auto *impl = AsImpl())
    {
      return impl->FastBoundingRect();
    }

    return {};
  }

  RectF Path::BoundingRect() const noexcept
  {
    if (auto *segment = AsSingle())
    {
      return PathStream::ComputeBoundingRect(std::span<const PathSegment> {segment, 1});
    }

    if (auto *impl = AsImpl())
    {
      return impl->BoundingRect();
    }

    return {};
  }

  namespace
  {
    // The stroke style a stroke style applier sets, 1 wide unless it says otherwise.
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
  }

  bool Path::StrokeContains(const PointF &point,
                            const Func<void(GraphicsContext &)> &strokeStyleApplier) const noexcept
  {
    krys_debug_assert(strokeStyleApplier);

    if (IsEmpty())
    {
      return false;
    }

    PathStroker stroker;
    return stroker.Stroke(PaintPath(), CollectStrokeStyle(strokeStyleApplier), {})
      .Contains(point.ToVec2f(), WindRule::NonZero);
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

  TextStream &operator<<(TextStream &ts, const Path &path) noexcept
  {
    bool isFirst = true;
    path.ApplySegments(
      [&ts, &isFirst](const PathSegment &segment)
      {
        if (!isFirst)
        {
          ts << ", ";
        }
        else
        {
          isFirst = false;
        }
        ts << segment;
      });
    return ts;
  }
}
