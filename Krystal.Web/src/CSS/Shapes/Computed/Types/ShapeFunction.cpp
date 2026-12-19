/*
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/CSS/Shapes/Computed/Types/ShapeFunction.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Used/WidthAndHeight.hpp"
#include "Krystal.Web/CSS/Values/Used/XAndY.hpp"

#include "Krystal.Core/Move.hpp"
#include "Krystal.Maths/Geometry/GeometryUtilities.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/Types/PathFunction.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/SVG/PathData.hpp"

namespace krys::web::css
{
  // MARK: - Control Point Evaluation
  template <typename ControlPoint>
  KRYS_NODISCARD static computed::ControlPointAnchor
    EvaluateControlPointAnchoring(const ControlPoint &value,
                                  computed::ControlPointAnchor defaultValue) noexcept
  {
    if (value.Anchor)
    {
      return *value.Anchor;
    }
    return defaultValue;
  }

  template <typename ControlPoint>
  KRYS_NODISCARD static PointF EvaluateControlPointOffset(const ControlPoint &value, const SizeF &boxSize,
                                                          ZoomFactor zoom) noexcept
  {
    return css::ToUsed<PointF>(value.Offset, boxSize, zoom);
  }

  template <typename ControlPoint>
  KRYS_NODISCARD static PointF ResolveControlPoint(computed::CommandAffinity affinity, PointF currentPosition,
                                                   PointF segmentOffset, const ControlPoint &controlPoint,
                                                   const SizeF &boxSize, ZoomFactor zoom) noexcept
  {
    auto controlPointOffset = EvaluateControlPointOffset(controlPoint, boxSize, zoom);

    auto DefaultAnchor = affinity == computed::CommandAffinity::By
                           ? computed::RelativeControlPoint::DefaultAnchor
                           : computed::AbsoluteControlPoint::DefaultAnchor;
    auto controlPointAnchoring = EvaluateControlPointAnchoring(controlPoint, DefaultAnchor);

    auto absoluteControlPoint = [&]
    {
      switch (controlPointAnchoring)
      {
        case computed::ControlPointAnchor::Start:
        {
          auto absoluteStartPoint = currentPosition;
          return absoluteStartPoint + controlPointOffset;
        }
        case computed::ControlPointAnchor::End:
        {
          auto absoluteEndPoint = affinity == computed::CommandAffinity::By
                                    ? currentPosition + ToSizeF(segmentOffset)
                                    : segmentOffset;
          return absoluteEndPoint + controlPointOffset;
        }
        case computed::ControlPointAnchor::Origin: return controlPointOffset;
      }
      krys_unreachable();
    }();

    if (affinity == computed::CommandAffinity::By)
    {
      return absoluteControlPoint - ToSizeF(currentPosition);
    }
    return absoluteControlPoint;
  }

  // MARK: - Shape to path data
  /// @brief The path data segments a `shape()` draws in a box of @p boxSize, starting with a moveto to its
  /// starting point.
  KRYS_NODISCARD static List<svg::PathSegment>
    PathSegmentsForShape(const computed::Shape &shape, const SizeF &boxSize, ZoomFactor zoom) noexcept
  {
    List<svg::PathSegment> segments;
    segments.reserve(shape.Commands.size() + 1);
    segments.push_back({.Command = svg::PathCommand::MoveTo,
                        .Point = css::ToUsed<PointF>(shape.StartingPoint, boxSize, zoom)});

    svg::PathCursor cursor;
    cursor.Advance(segments.back());
    for (const auto &shapeCommand : shape.Commands)
    {
      auto current = cursor.CurrentPoint();
      auto segment = krys::SwitchOn(
        shapeCommand,
        [&](const computed::MoveCommand &command)
        {
          return svg::PathSegment {.Command = svg::PathCommand::MoveTo,
                                   .Relative =
                                     !std::holds_alternative<computed::MoveCommand::To>(command.ToBy),
                                   .Point = css::ToUsed<PointF>(command.ToBy, boxSize, zoom)};
        },
        [&](const computed::LineCommand &command)
        {
          return svg::PathSegment {.Command = svg::PathCommand::LineTo,
                                   .Relative =
                                     !std::holds_alternative<computed::LineCommand::To>(command.ToBy),
                                   .Point = css::ToUsed<PointF>(command.ToBy, boxSize, zoom)};
        },
        [&](const computed::HLineCommand &command)
        {
          return svg::PathSegment {.Command = svg::PathCommand::HorizontalLineTo,
                                   .Relative =
                                     !std::holds_alternative<computed::HLineCommand::To>(command.ToBy),
                                   .Point = {css::ToUsed<float>(command.ToBy, boxSize.Width(), zoom), 0}};
        },
        [&](const computed::VLineCommand &command)
        {
          return svg::PathSegment {.Command = svg::PathCommand::VerticalLineTo,
                                   .Relative =
                                     !std::holds_alternative<computed::VLineCommand::To>(command.ToBy),
                                   .Point = {0, css::ToUsed<float>(command.ToBy, boxSize.Height(), zoom)}};
        },
        [&](const computed::CurveCommand &command)
        {
          return krys::SwitchOn(
            command.ToBy,
            [&](const auto &value)
            {
              auto offset = css::ToUsed<PointF>(value.Offset, boxSize, zoom);
              svg::PathSegment segment {
                .Command = value.ControlPoint2 ? svg::PathCommand::CubicTo : svg::PathCommand::QuadraticTo,
                .Relative = value.Affinity == computed::CommandAffinity::By,
                .Point = offset,
                .Control1 =
                  ResolveControlPoint(value.Affinity, current, offset, value.ControlPoint1, boxSize, zoom)};
              if (value.ControlPoint2)
              {
                segment.Control2 =
                  ResolveControlPoint(value.Affinity, current, offset, *value.ControlPoint2, boxSize, zoom);
              }
              return segment;
            });
        },
        [&](const computed::SmoothCommand &command)
        {
          return krys::SwitchOn(
            command.ToBy,
            [&](const auto &value)
            {
              auto offset = css::ToUsed<PointF>(value.Offset, boxSize, zoom);
              svg::PathSegment segment {.Command = value.ControlPoint ? svg::PathCommand::SmoothCubicTo
                                                                      : svg::PathCommand::SmoothQuadraticTo,
                                        .Relative = value.Affinity == computed::CommandAffinity::By,
                                        .Point = offset};
              if (value.ControlPoint)
              {
                segment.Control2 =
                  ResolveControlPoint(value.Affinity, current, offset, *value.ControlPoint, boxSize, zoom);
              }
              return segment;
            });
        },
        [&](const computed::ArcCommand &command)
        {
          auto radius = css::ToUsed<SizeF>(command.Size, boxSize, zoom);
          return svg::PathSegment {.Command = svg::PathCommand::ArcTo,
                                   .Relative =
                                     !std::holds_alternative<computed::ArcCommand::To>(command.ToBy),
                                   .LargeArc = command.ArcSize == computed::ArcSize::Large,
                                   .Sweep = command.ArcSweep == computed::ArcSweep::Cw,
                                   .Point = css::ToUsed<PointF>(command.ToBy, boxSize, zoom),
                                   .Control1 = {radius.Width(), radius.Height()},
                                   .Angle = static_cast<float>(command.Rotation.Value)};
        },
        [&](const computed::CloseCommand &)
        { return svg::PathSegment {.Command = svg::PathCommand::ClosePath}; });
      cursor.Advance(segment);
      segments.push_back(segment);
    }
    return segments;
  }

  // MARK: - Path data to shape
  KRYS_NODISCARD static computed::Position ShapePosition(PointF point) noexcept
  {
    return {point};
  }

  KRYS_NODISCARD static computed::CoordinatePair ShapeCoordinatePair(PointF point) noexcept
  {
    return {computed::LengthPercentage<>::Dimension {point.X()},
            computed::LengthPercentage<>::Dimension {point.Y()}};
  }

  KRYS_NODISCARD static Variant<computed::ToPosition, computed::ByCoordinatePair>
    ShapeEndPoint(const svg::PathSegment &segment) noexcept
  {
    if (segment.Relative)
    {
      return computed::ByCoordinatePair {ShapeCoordinatePair(segment.Point)};
    }
    return computed::ToPosition {ShapePosition(segment.Point)};
  }

  template <typename Command>
  KRYS_NODISCARD static Variant<typename Command::To, typename Command::By>
    ShapeEndLength(float offset, bool relative) noexcept
  {
    if (relative)
    {
      return typename Command::By {.Offset = computed::LengthPercentage<>::Dimension {offset}};
    }
    return typename Command::To {.Offset = {computed::LengthPercentage<>::Dimension {offset}}};
  }

  /// @brief The `shape()` command for a segment of path data.
  KRYS_NODISCARD static computed::ShapeCommand
    ShapeCommandForPathSegment(const svg::PathSegment &segment) noexcept
  {
    auto curve =
      [&](Maybe<PointF> control1,
          Maybe<PointF> control2) -> Variant<computed::CurveCommand::To, computed::CurveCommand::By>
    {
      if (segment.Relative)
      {
        return computed::CurveCommand::By {
          .Offset = ShapeCoordinatePair(segment.Point),
          .ControlPoint1 = computed::RelativeControlPoint {ShapeCoordinatePair(*control1), null},
          .ControlPoint2 = control2 ? Maybe<computed::RelativeControlPoint>(
                                        computed::RelativeControlPoint {ShapeCoordinatePair(*control2), null})
                                    : null};
      }
      return computed::CurveCommand::To {
        .Offset = ShapePosition(segment.Point),
        .ControlPoint1 = computed::AbsoluteControlPoint {ShapePosition(*control1), null},
        .ControlPoint2 = control2 ? Maybe<computed::AbsoluteControlPoint>(
                                      computed::AbsoluteControlPoint {ShapePosition(*control2), null})
                                  : null};
    };
    auto smooth =
      [&](Maybe<PointF> control) -> Variant<computed::SmoothCommand::To, computed::SmoothCommand::By>
    {
      if (segment.Relative)
      {
        return computed::SmoothCommand::By {
          .Offset = ShapeCoordinatePair(segment.Point),
          .ControlPoint = control ? Maybe<computed::RelativeControlPoint>(
                                      computed::RelativeControlPoint {ShapeCoordinatePair(*control), null})
                                  : null};
      }
      return computed::SmoothCommand::To {
        .Offset = ShapePosition(segment.Point),
        .ControlPoint = control ? Maybe<computed::AbsoluteControlPoint>(
                                    computed::AbsoluteControlPoint {ShapePosition(*control), null})
                                : null};
    };

    switch (segment.Command)
    {
      case svg::PathCommand::ClosePath: return computed::CloseCommand {};
      case svg::PathCommand::MoveTo:    return computed::MoveCommand {.ToBy = ShapeEndPoint(segment)};
      case svg::PathCommand::LineTo:    return computed::LineCommand {.ToBy = ShapeEndPoint(segment)};
      case svg::PathCommand::HorizontalLineTo:
        return computed::HLineCommand {
          .ToBy = ShapeEndLength<computed::HLineCommand>(segment.Point.X(), segment.Relative)};
      case svg::PathCommand::VerticalLineTo:
        return computed::VLineCommand {
          .ToBy = ShapeEndLength<computed::VLineCommand>(segment.Point.Y(), segment.Relative)};
      case svg::PathCommand::CubicTo:
        return computed::CurveCommand {.ToBy = curve(segment.Control1, segment.Control2)};
      case svg::PathCommand::QuadraticTo:
        return computed::CurveCommand {.ToBy = curve(segment.Control1, null)};
      case svg::PathCommand::SmoothCubicTo:     return computed::SmoothCommand {.ToBy = smooth(segment.Control2)};
      case svg::PathCommand::SmoothQuadraticTo: return computed::SmoothCommand {.ToBy = smooth(null)};
      case svg::PathCommand::ArcTo:
        return computed::ArcCommand {
          .ToBy = ShapeEndPoint(segment),
          .Size = {computed::LengthPercentage<>::Dimension {segment.Control1.X()},
                   computed::LengthPercentage<>::Dimension {segment.Control1.Y()}},
          .ArcSweep = segment.Sweep ? computed::ArcSweep::Cw : computed::ArcSweep::Ccw,
          .ArcSize = segment.LargeArc ? computed::ArcSize::Large : computed::ArcSize::Small,
          .Rotation = {segment.Angle},
        };
    }
    krys_unreachable();
  }

  template <typename T>
  KRYS_NODISCARD T BlendWithPreferredValue(const T &from, const T &to, const T &preferredValue,
                                           const BlendingContext &context) noexcept
  {
    if (context.Progress <= 0)
    {
      return from;
    }

    if (context.Progress >= 1)
    {
      return to;
    }

    if (from == to)
    {
      return from;
    }

    return preferredValue;
  }

  // MARK: - Shape (path conversion)
  web::Path PathComputation<computed::Shape>::operator()(const computed::Shape &value,
                                                         const RectF &boundingBox, ZoomFactor zoom) noexcept
  {
    // FIXME: We should do some caching here.
    auto path = svg::BuildPath(PathSegmentsForShape(value, boundingBox.Size(), zoom));

    path.Translate(ToSizeF(boundingBox.Location()));

    return path;
  }

  WindRule WindRuleComputation<computed::Shape>::operator()(const computed::Shape &value) noexcept
  {
    return (!value.FillRule || *value.FillRule == computed::FillRule::Nonzero) ? WindRule::NonZero
                                                                               : WindRule::EvenOdd;
  }

  KRYS_NODISCARD bool CanBlendShapeWithPath(const computed::Shape &shape, const computed::Path &path) noexcept
  {
    if (ComputeWindRule(shape) != ComputeWindRule(path))
    {
      return false;
    }

    // FIXME: This can be made less expensive by specializing a path
    // consumer to check validity, rather than fully constructing the
    // shape just for the canBlend check.
    //
    // Alternatively, the css::CanBlend() and Blend() functions could be
    // merged, allowing for only a single traversal.

    auto shapeFromPath = MakeShapeFromPath(path);
    return shapeFromPath && css::CanBlend(shape, *shapeFromPath);
  }

  KRYS_NODISCARD Maybe<computed::Shape> MakeShapeFromPath(const computed::Path &path) noexcept
  {
    // FIXME: Not clear how to convert a initial Move command to the Shape's "from" parameter.
    // @see https://github.com/w3c/csswg-drafts/issues/10740

    CommaSeparated<SmallList<computed::ShapeCommand, 0>>::Container shapeCommands;
    Maybe<computed::Position> initialMove;
    for (const auto &segment : path.Data.Value.Segments())
    {
      // The initial absolute moveto is the shape's starting point.
      if (shapeCommands.empty() && !initialMove && segment.Command == svg::PathCommand::MoveTo
          && !segment.Relative)
      {
        initialMove = ShapePosition(segment.Point);
        continue;
      }
      shapeCommands.push_back(ShapeCommandForPathSegment(segment));
    }

    return computed::Shape {
      .FillRule = path.FillRule,
      .StartingPoint = initialMove.value_or(computed::Position {computed::LengthPercentage<>::Dimension {0},
                                                                computed::LengthPercentage<>::Dimension {0}}),
      .Commands = {krys::move(shapeCommands)}};
  }
}

namespace krys::web::css::traits
{
  // MARK: - RelativeControlPoint (blending)
  bool Blend<computed::RelativeControlPoint>::CanBlend(const computed::RelativeControlPoint &a,
                                                       const computed::RelativeControlPoint &b) noexcept
  {
    return css::CanBlend(a.Offset, b.Offset)
           && a.Anchor.value_or(computed::RelativeControlPoint::DefaultAnchor)
                == b.Anchor.value_or(computed::RelativeControlPoint::DefaultAnchor);
  }

  computed::RelativeControlPoint
    Blend<computed::RelativeControlPoint>::operator()(const computed::RelativeControlPoint &a,
                                                      const computed::RelativeControlPoint &b,
                                                      const BlendingContext &context) noexcept
  {
    return {.Offset = css::Blend(a.Offset, b.Offset, context),
            .Anchor = a.Anchor.has_value() && b.Anchor.has_value() ? a.Anchor : null};
  }

  // MARK: - AbsoluteControlPoint (blending)
  bool Blend<computed::AbsoluteControlPoint>::CanBlend(const computed::AbsoluteControlPoint &a,
                                                       const computed::AbsoluteControlPoint &b) noexcept
  {
    return css::CanBlend(a.Offset, b.Offset)
           && a.Anchor.value_or(computed::AbsoluteControlPoint::DefaultAnchor)
                == b.Anchor.value_or(computed::AbsoluteControlPoint::DefaultAnchor);
  }

  computed::AbsoluteControlPoint
    Blend<computed::AbsoluteControlPoint>::operator()(const computed::AbsoluteControlPoint &a,
                                                      const computed::AbsoluteControlPoint &b,
                                                      const BlendingContext &context) noexcept
  {
    return {.Offset = css::Blend(a.Offset, b.Offset, context),
            .Anchor = a.Anchor.has_value() && b.Anchor.has_value() ? a.Anchor : null};
  }

  // MARK: - ArcCommand (blending)
  bool Blend<computed::ArcCommand>::CanBlend(const computed::ArcCommand &a,
                                             const computed::ArcCommand &b) noexcept
  {
    return css::CanBlend(a.ToBy, b.ToBy);
  }

  computed::ArcCommand Blend<computed::ArcCommand>::operator()(const computed::ArcCommand &a,
                                                               const computed::ArcCommand &b,
                                                               const BlendingContext &context) noexcept
  {
    return {
      .ToBy = css::Blend(a.ToBy, b.ToBy, context),
      .Size = css::Blend(a.Size, b.Size, context),
      .ArcSweep = css::BlendWithPreferredValue(a.ArcSweep, b.ArcSweep, computed::ArcSweep::Cw, context),
      .ArcSize = css::BlendWithPreferredValue(a.ArcSize, b.ArcSize, computed::ArcSize::Large, context),
      .Rotation = css::Blend(a.Rotation, b.Rotation, context),
    };
  }

  // MARK: - Shape (blending)
  bool Blend<computed::Shape>::CanBlend(const computed::Shape &a, const computed::Shape &b) noexcept
  {
    return css::ComputeWindRule(a) == css::ComputeWindRule(b) && css::CanBlend(a.Commands, b.Commands);
  }

  computed::Shape Blend<computed::Shape>::operator()(const computed::Shape &a, const computed::Shape &b,
                                                     const BlendingContext &context) noexcept
  {
    return {.FillRule = a.FillRule,
            .StartingPoint = css::Blend(a.StartingPoint, b.StartingPoint, context),
            .Commands = css::Blend(a.Commands, b.Commands, context)};
  }
}
