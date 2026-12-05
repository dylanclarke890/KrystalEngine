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

#include "Krystal.Web/Css/Modules/Shapes/Computed/ShapeFunction.hpp"

#include "Krystal.Core/Move.hpp"
#include "Krystal.Maths/Geometry/GeometryUtilities.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Computed/PathFunction.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesEvaluation.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Svg/Internals/SVGPathBuilder.hpp"
#include "Krystal.Web/Svg/Internals/SVGPathByteStreamSource.hpp"
#include "Krystal.Web/Svg/Internals/SVGPathParser.hpp"
#include "Krystal.Web/Svg/Internals/SVGPathSource.hpp"

namespace krys::web::style
{
  // MARK: - Control Point Evaluation
  template <typename ControlPoint>
  KRYS_NODISCARD static css::computed::ControlPointAnchor
    EvaluateControlPointAnchoring(const ControlPoint &value,
                                  css::computed::ControlPointAnchor defaultValue) noexcept
  {
    if (value.Anchor)
    {
      return *value.Anchor;
    }
    return defaultValue;
  }

  template <typename ControlPoint>
  KRYS_NODISCARD static PointF EvaluateControlPointOffset(const ControlPoint &value,
                                                          const SizeF &boxSize) noexcept
  {
    return Evaluate<PointF>(value.Offset, boxSize, style::ZoomNeeded {});
  }

  template <typename ControlPoint>
  KRYS_NODISCARD static PointF
    ResolveControlPoint(css::computed::CommandAffinity affinity, PointF currentPosition, PointF segmentOffset,
                        const ControlPoint &controlPoint, const SizeF &boxSize) noexcept
  {
    auto controlPointOffset = EvaluateControlPointOffset(controlPoint, boxSize);

    auto DefaultAnchor = (std::holds_alternative<css::keywords::By>(affinity))
                           ? css::computed::RelativeControlPoint::DefaultAnchor
                           : css::computed::AbsoluteControlPoint::DefaultAnchor;
    auto controlPointAnchoring = EvaluateControlPointAnchoring(controlPoint, DefaultAnchor);

    auto absoluteControlPoint = krys::SwitchOn(
      controlPointAnchoring,
      [&](css::keywords::Start)
      {
        auto absoluteStartPoint = currentPosition;
        return absoluteStartPoint + controlPointOffset;
      },
      [&](css::keywords::End)
      {
        auto absoluteEndPoint = (std::holds_alternative<css::keywords::By>(affinity))
                                  ? currentPosition + ToSizeF(segmentOffset)
                                  : segmentOffset;
        return absoluteEndPoint + controlPointOffset;
      },
      [&](css::keywords::Origin) { return controlPointOffset; });

    if (std::holds_alternative<css::keywords::By>(affinity))
    {
      return absoluteControlPoint - ToSizeF(currentPosition);
    }
    return absoluteControlPoint;
  }

  // MARK: - ShapeSVGPathSource
  class ShapeSVGPathSource final : public SVGPathSource
  {
  public:
    explicit ShapeSVGPathSource(css::computed::Position startPoint, const css::computed::Shape &shape,
                                const SizeF &boxSize) noexcept
        : _start(krys::move(startPoint)), _shape(shape), _boxSize(boxSize), _endIndex(shape.Commands.size())
    {
    }

  private:
    KRYS_NODISCARD bool HasMoreData() const noexcept override
    {
      return _nextIndex < _endIndex;
    }

    bool MoveToNextToken() noexcept override
    {
      return true;
    }

    KRYS_NODISCARD SVGPathSegType NextCommand(SVGPathSegType) noexcept override
    {
      auto type = SegmentTypeAtIndex(_nextIndex);
      ++_nextIndex;
      return type;
    }

    KRYS_NODISCARD Maybe<SVGPathSegType> ParseSVGSegmentType() noexcept override
    {
      // This represents the initial move to to set the "from" position.
      krys_debug_assert(!_nextIndex);
      return SVGPathSegType::MoveToAbs;
    }

    KRYS_NODISCARD Maybe<MoveToSegment> ParseMoveToSegment(PointF) noexcept override
    {
      if (!_nextIndex)
      {
        return MoveToSegment {Evaluate<PointF>(_start, _boxSize, style::ZoomNeeded {})};
      }

      auto &moveCommand = CurrentValue<css::computed::MoveCommand>();

      return MoveToSegment {Evaluate<PointF>(moveCommand.ToBy, _boxSize, style::ZoomNeeded {})};
    }

    KRYS_NODISCARD Maybe<LineToSegment> ParseLineToSegment(PointF) noexcept override
    {
      auto &lineCommand = CurrentValue<css::computed::LineCommand>();

      return LineToSegment {Evaluate<PointF>(lineCommand.ToBy, _boxSize, style::ZoomNeeded {})};
    }

    KRYS_NODISCARD Maybe<LineToHorizontalSegment> ParseLineToHorizontalSegment(PointF) noexcept override
    {
      auto &lineCommand = CurrentValue<css::computed::HLineCommand>();

      return LineToHorizontalSegment {
        Evaluate<float>(lineCommand.ToBy, _boxSize.Width(), style::ZoomNeeded {})};
    }

    KRYS_NODISCARD Maybe<LineToVerticalSegment> ParseLineToVerticalSegment(PointF) noexcept override
    {
      auto &lineCommand = CurrentValue<css::computed::VLineCommand>();

      return LineToVerticalSegment {
        Evaluate<float>(lineCommand.ToBy, _boxSize.Height(), style::ZoomNeeded {})};
    }

    KRYS_NODISCARD Maybe<CurveToCubicSegment>
      ParseCurveToCubicSegment(PointF currentPosition) noexcept override
    {
      auto &curveCommand = CurrentValue<css::computed::CurveCommand>();

      return krys::SwitchOn(
        curveCommand.ToBy,
        [&](const auto &value)
        {
          auto offset = Evaluate<PointF>(value.Offset, _boxSize, style::ZoomNeeded {});
          return CurveToCubicSegment {
            ResolveControlPoint(value.Affinity, currentPosition, offset, value.ControlPoint1, _boxSize),
            ResolveControlPoint(value.Affinity, currentPosition, offset, value.ControlPoint2.value(),
                                _boxSize),
            offset};
        });
    }

    KRYS_NODISCARD Maybe<CurveToQuadraticSegment>
      ParseCurveToQuadraticSegment(PointF currentPosition) noexcept override
    {
      auto &curveCommand = CurrentValue<css::computed::CurveCommand>();

      return krys::SwitchOn(
        curveCommand.ToBy,
        [&](const auto &value)
        {
          auto offset = Evaluate<PointF>(value.Offset, _boxSize, style::ZoomNeeded {});
          return CurveToQuadraticSegment {
            ResolveControlPoint(value.Affinity, currentPosition, offset, value.ControlPoint1, _boxSize),
            offset};
        });
    }

    KRYS_NODISCARD Maybe<CurveToCubicSmoothSegment>
      ParseCurveToCubicSmoothSegment(PointF currentPosition) noexcept override
    {
      auto &smoothCommand = CurrentValue<css::computed::SmoothCommand>();

      return krys::SwitchOn(smoothCommand.ToBy,
                            [&](const auto &value)
                            {
                              krys_debug_assert(value.ControlPoint);
                              auto offset = Evaluate<PointF>(value.Offset, _boxSize, style::ZoomNeeded {});
                              return CurveToCubicSmoothSegment {
                                ResolveControlPoint(value.Affinity, currentPosition, offset,
                                                    value.ControlPoint.value(), _boxSize),
                                offset};
                            });
    }

    KRYS_NODISCARD Maybe<CurveToQuadraticSmoothSegment>
      ParseCurveToQuadraticSmoothSegment(PointF) noexcept override
    {
      auto &smoothCommand = CurrentValue<css::computed::SmoothCommand>();

      return krys::SwitchOn(smoothCommand.ToBy,
                            [&](const auto &value)
                            {
                              return CurveToQuadraticSmoothSegment {
                                Evaluate<PointF>(value.Offset, _boxSize, style::ZoomNeeded {})};
                            });
    }

    KRYS_NODISCARD Maybe<ArcToSegment> ParseArcToSegment(PointF) noexcept override
    {
      auto &arcCommand = CurrentValue<css::computed::ArcCommand>();

      auto radius = Evaluate<SizeF>(arcCommand.Size, _boxSize, style::ZoomNeeded {});
      return ArcToSegment {.Rx = radius.Width(),
                           .Ry = radius.Height(),
                           .Angle = static_cast<float>(arcCommand.Rotation.Value),
                           .LargeArc = std::holds_alternative<css::keywords::Large>(arcCommand.ArcSize),
                           .Sweep = std::holds_alternative<css::keywords::Cw>(arcCommand.ArcSweep),
                           .TargetPoint = Evaluate<PointF>(arcCommand.ToBy, _boxSize, style::ZoomNeeded {})};
    }

    KRYS_NODISCARD SVGPathSegType SegmentTypeAtIndex(size_t index) const noexcept
    {
      if (index >= _shape.Commands.size())
      {
        return SVGPathSegType::Unknown;
      }

      return krys::SwitchOn(
        _shape.Commands[index],
        [&](const css::computed::MoveCommand &command)
        {
          return std::holds_alternative<css::computed::MoveCommand::To>(command.ToBy)
                   ? SVGPathSegType::MoveToAbs
                   : SVGPathSegType::MoveToRel;
        },
        [&](const css::computed::LineCommand &command)
        {
          return std::holds_alternative<css::computed::LineCommand::To>(command.ToBy)
                   ? SVGPathSegType::LineToAbs
                   : SVGPathSegType::LineToRel;
        },
        [&](const css::computed::HLineCommand &command)
        {
          return std::holds_alternative<css::computed::HLineCommand::To>(command.ToBy)
                   ? SVGPathSegType::LineToHorizontalAbs
                   : SVGPathSegType::LineToHorizontalRel;
        },
        [&](const css::computed::VLineCommand &command)
        {
          return std::holds_alternative<css::computed::VLineCommand::To>(command.ToBy)
                   ? SVGPathSegType::LineToVerticalAbs
                   : SVGPathSegType::LineToVerticalRel;
        },
        [&](const css::computed::CurveCommand &command)
        {
          return krys::SwitchOn(command.ToBy,
                                [](const auto &value)
                                {
                                  if (value.ControlPoint2)
                                  {
                                    return std::holds_alternative<css::keywords::To>(value.Affinity)
                                             ? SVGPathSegType::CurveToCubicAbs
                                             : SVGPathSegType::CurveToCubicRel;
                                  }
                                  return std::holds_alternative<css::keywords::To>(value.Affinity)
                                           ? SVGPathSegType::CurveToQuadraticAbs
                                           : SVGPathSegType::CurveToQuadraticRel;
                                });
        },
        [&](const css::computed::SmoothCommand &command)
        {
          return krys::SwitchOn(command.ToBy,
                                [](const auto &value)
                                {
                                  if (value.ControlPoint)
                                  {
                                    return std::holds_alternative<css::keywords::To>(value.Affinity)
                                             ? SVGPathSegType::CurveToCubicSmoothAbs
                                             : SVGPathSegType::CurveToCubicSmoothRel;
                                  }
                                  return std::holds_alternative<css::keywords::To>(value.Affinity)
                                           ? SVGPathSegType::CurveToQuadraticSmoothAbs
                                           : SVGPathSegType::CurveToQuadraticSmoothRel;
                                });
        },
        [&](const css::computed::ArcCommand &command)
        {
          return std::holds_alternative<css::computed::ArcCommand::To>(command.ToBy) ? SVGPathSegType::ArcAbs
                                                                                     : SVGPathSegType::ArcRel;
        },
        [&](const css::computed::CloseCommand &) { return SVGPathSegType::ClosePath; });
    }

    template <typename T>
    const T &CurrentValue() const
    {
      krys_debug_assert(_nextIndex);
      krys_debug_assert(_nextIndex <= _shape.Commands.size());
      return std::get<T>(_shape.Commands[_nextIndex - 1]);
    }

    css::computed::Position _start;
    const css::computed::Shape &_shape;
    SizeF _boxSize;
    size_t _endIndex {0};
    size_t _nextIndex {0};
  };

  // MARK: - ShapeConversionPathConsumer
  class ShapeConversionPathConsumer final : public SVGPathConsumer
  {
  public:
    explicit ShapeConversionPathConsumer(
      css::CommaSeparatedList<css::computed::ShapeCommand>::Container &commands) noexcept
        : _commands(commands)
    {
    }

    KRYS_NODISCARD const Maybe<css::computed::Position> &InitialMove() const noexcept
    {
      return _initialMove;
    }

  private:
    KRYS_NODISCARD static css::computed::Position MakePosition(PointF p) noexcept
    {
      return {p};
    }

    KRYS_NODISCARD static css::computed::CoordinatePair MakeCoordinatePair(PointF p) noexcept
    {
      return {css::computed::LengthPercentage<>::Dimension {p.X()},
              css::computed::LengthPercentage<>::Dimension {p.Y()}};
    }

    KRYS_NODISCARD static css::computed::Position AbsoluteOffsetPoint(PointF p) noexcept
    {
      return MakePosition(p);
    }

    KRYS_NODISCARD static css::computed::CoordinatePair RelativeOffsetPoint(PointF p) noexcept
    {
      return MakeCoordinatePair(p);
    }

    KRYS_NODISCARD static Variant<css::computed::ToPosition, css::computed::ByCoordinatePair>
      FromOffsetPoint(const PointF &offsetPoint, svg::PathCoordinateMode mode) noexcept
    {
      switch (mode)
      {
        case svg::PathCoordinateMode::AbsoluteCoordinates:
          return css::computed::ToPosition {AbsoluteOffsetPoint(offsetPoint)};
        case svg::PathCoordinateMode::RelativeCoordinates:
          return css::computed::ByCoordinatePair {RelativeOffsetPoint(offsetPoint)};
      }
      krys_unreachable();
    }

    template <typename Command>
    KRYS_NODISCARD static Variant<typename Command::To, typename Command::By>
      FromOffsetLength(float offset, svg::PathCoordinateMode mode) noexcept
    {
      switch (mode)
      {
        case svg::PathCoordinateMode::AbsoluteCoordinates:
          return typename Command::To {.Offset = {css::computed::LengthPercentage<>::Dimension {offset}}};
        case svg::PathCoordinateMode::RelativeCoordinates:
          return typename Command::By {.Offset = css::computed::LengthPercentage<>::Dimension {offset}};
      }
      krys_unreachable();
    }

    KRYS_NODISCARD static css::computed::AbsoluteControlPoint
      MakeAbsoluteControlPoint(const PointF &controlPoint) noexcept
    {
      return {MakePosition(controlPoint), std::nullopt};
    }

    KRYS_NODISCARD static css::computed::RelativeControlPoint
      MakeRelativeControlPoint(const PointF &controlPoint) noexcept
    {
      return {MakeCoordinatePair(controlPoint), std::nullopt};
    }

    KRYS_NODISCARD bool ContinueConsuming() noexcept override
    {
      return true;
    }

    void MoveTo(const PointF &offsetPoint, bool, svg::PathCoordinateMode mode) noexcept override
    {
      if (_commands.empty() && mode == svg::PathCoordinateMode::AbsoluteCoordinates && !_initialMove)
      {
        _initialMove = MakePosition(offsetPoint);
        return;
      }

      _commands.push_back(css::computed::MoveCommand {.ToBy = FromOffsetPoint(offsetPoint, mode)});
    }

    void LineTo(const PointF &offsetPoint, svg::PathCoordinateMode mode) noexcept override
    {
      _commands.push_back(css::computed::LineCommand {.ToBy = FromOffsetPoint(offsetPoint, mode)});
    }

    void LineToHorizontal(float length, svg::PathCoordinateMode mode) noexcept override
    {
      _commands.push_back(
        css::computed::HLineCommand {.ToBy = FromOffsetLength<css::computed::HLineCommand>(length, mode)});
    }

    void LineToVertical(float length, svg::PathCoordinateMode mode) noexcept override
    {
      _commands.push_back(
        css::computed::VLineCommand {.ToBy = FromOffsetLength<css::computed::VLineCommand>(length, mode)});
    }

    void CurveToCubic(const PointF &controlPoint1, const PointF &controlPoint2, const PointF &offsetPoint,
                      svg::PathCoordinateMode mode) noexcept override
    {
      switch (mode)
      {
        case svg::PathCoordinateMode::AbsoluteCoordinates:
          _commands.push_back(
            css::computed::CurveCommand {.ToBy = css::computed::CurveCommand::To {
                                           .Offset = AbsoluteOffsetPoint(offsetPoint),
                                           .ControlPoint1 = MakeAbsoluteControlPoint(controlPoint1),
                                           .ControlPoint2 = MakeAbsoluteControlPoint(controlPoint2),
                                         }});
          break;
        case svg::PathCoordinateMode::RelativeCoordinates:
          _commands.push_back(
            css::computed::CurveCommand {.ToBy = css::computed::CurveCommand::By {
                                           .Offset = RelativeOffsetPoint(offsetPoint),
                                           .ControlPoint1 = MakeRelativeControlPoint(controlPoint1),
                                           .ControlPoint2 = MakeRelativeControlPoint(controlPoint2),
                                         }});
          break;
      }
    }

    void CurveToQuadratic(const PointF &controlPoint, const PointF &offsetPoint,
                          svg::PathCoordinateMode mode) noexcept override
    {
      switch (mode)
      {
        case svg::PathCoordinateMode::AbsoluteCoordinates:
          _commands.push_back(
            css::computed::CurveCommand {.ToBy = css::computed::CurveCommand::To {
                                           .Offset = AbsoluteOffsetPoint(offsetPoint),
                                           .ControlPoint1 = MakeAbsoluteControlPoint(controlPoint),
                                           .ControlPoint2 = null,
                                         }});
          break;
        case svg::PathCoordinateMode::RelativeCoordinates:
          _commands.push_back(
            css::computed::CurveCommand {.ToBy = css::computed::CurveCommand::By {
                                           .Offset = RelativeOffsetPoint(offsetPoint),
                                           .ControlPoint1 = MakeRelativeControlPoint(controlPoint),
                                           .ControlPoint2 = null,
                                         }});
          break;
      }
    }

    void CurveToCubicSmooth(const PointF &controlPoint, const PointF &offsetPoint,
                            svg::PathCoordinateMode mode) noexcept override
    {
      switch (mode)
      {
        case svg::PathCoordinateMode::AbsoluteCoordinates:
          _commands.push_back(
            css::computed::SmoothCommand {.ToBy = css::computed::SmoothCommand::To {
                                            .Offset = AbsoluteOffsetPoint(offsetPoint),
                                            .ControlPoint = MakeAbsoluteControlPoint(controlPoint),
                                          }});
          break;
        case svg::PathCoordinateMode::RelativeCoordinates:
          _commands.push_back(
            css::computed::SmoothCommand {.ToBy = css::computed::SmoothCommand::By {
                                            .Offset = RelativeOffsetPoint(offsetPoint),
                                            .ControlPoint = MakeRelativeControlPoint(controlPoint),
                                          }});
          break;
      }
    }

    void CurveToQuadraticSmooth(const PointF &offsetPoint, svg::PathCoordinateMode mode) noexcept override
    {
      switch (mode)
      {
        case svg::PathCoordinateMode::AbsoluteCoordinates:
          _commands.push_back(css::computed::SmoothCommand {.ToBy = css::computed::SmoothCommand::To {
                                                              .Offset = AbsoluteOffsetPoint(offsetPoint),
                                                              .ControlPoint = null,
                                                            }});
          break;
        case svg::PathCoordinateMode::RelativeCoordinates:
          _commands.push_back(css::computed::SmoothCommand {.ToBy = css::computed::SmoothCommand::By {
                                                              .Offset = RelativeOffsetPoint(offsetPoint),
                                                              .ControlPoint = null,
                                                            }});
          break;
      }
    }

    void ArcTo(float r1, float r2, float angle, bool largeArcFlag, bool sweepFlag, const PointF &offsetPoint,
               svg::PathCoordinateMode mode) noexcept override
    {
      _commands.push_back(css::computed::ArcCommand {
        .ToBy = FromOffsetPoint(offsetPoint, mode),
        .Size = {css::computed::LengthPercentage<>::Dimension {r1},
                 css::computed::LengthPercentage<>::Dimension {r2}},
        .ArcSweep = sweepFlag ? css::computed::ArcSweep {css::keywords::Cw {}}
                              : css::computed::ArcSweep {css::keywords::Ccw {}},
        .ArcSize = largeArcFlag ? css::computed::ArcSize {css::keywords::Large {}}
                                : css::computed::ArcSize {css::keywords::Small {}},
        .Rotation = {angle},
      });
    }

    void ClosePath() noexcept override
    {
      _commands.push_back(css::computed::CloseCommand {});
    }

    css::CommaSeparatedList<css::computed::ShapeCommand>::Container &_commands;
    Maybe<css::computed::Position> _initialMove;
  };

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

  // MARK: - RelativeControlPoint (blending)
  bool Blending<css::computed::RelativeControlPoint>::CanBlend(
    const css::computed::RelativeControlPoint &a, const css::computed::RelativeControlPoint &b) noexcept
  {
    return style::CanBlend(a.Offset, b.Offset)
           && a.Anchor.value_or(css::computed::RelativeControlPoint::DefaultAnchor)
                == b.Anchor.value_or(css::computed::RelativeControlPoint::DefaultAnchor);
  }

  css::computed::RelativeControlPoint
    Blending<css::computed::RelativeControlPoint>::Blend(const css::computed::RelativeControlPoint &a,
                                                         const css::computed::RelativeControlPoint &b,
                                                         const BlendingContext &context) noexcept
  {
    return {.Offset = krys::web::style::Blend(a.Offset, b.Offset, context),
            .Anchor = a.Anchor.has_value() && b.Anchor.has_value() ? a.Anchor : null};
  }

  // MARK: - AbsoluteControlPoint (blending)
  bool Blending<css::computed::AbsoluteControlPoint>::CanBlend(
    const css::computed::AbsoluteControlPoint &a, const css::computed::AbsoluteControlPoint &b) noexcept
  {
    return style::CanBlend(a.Offset, b.Offset)
           && a.Anchor.value_or(css::computed::AbsoluteControlPoint::DefaultAnchor)
                == b.Anchor.value_or(css::computed::AbsoluteControlPoint::DefaultAnchor);
  }

  css::computed::AbsoluteControlPoint
    Blending<css::computed::AbsoluteControlPoint>::Blend(const css::computed::AbsoluteControlPoint &a,
                                                         const css::computed::AbsoluteControlPoint &b,
                                                         const BlendingContext &context) noexcept
  {
    return {.Offset = krys::web::style::Blend(a.Offset, b.Offset, context),
            .Anchor = a.Anchor.has_value() && b.Anchor.has_value() ? a.Anchor : null};
  }

  // MARK: - ArcCommand (blending)
  bool Blending<css::computed::ArcCommand>::CanBlend(const css::computed::ArcCommand &a,
                                                     const css::computed::ArcCommand &b) noexcept
  {
    return style::CanBlend(a.ToBy, b.ToBy);
  }

  css::computed::ArcCommand
    Blending<css::computed::ArcCommand>::Blend(const css::computed::ArcCommand &a,
                                               const css::computed::ArcCommand &b,
                                               const BlendingContext &context) noexcept
  {
    return {
      .ToBy = krys::web::style::Blend(a.ToBy, b.ToBy, context),
      .Size = krys::web::style::Blend(a.Size, b.Size, context),
      .ArcSweep = BlendWithPreferredValue(a.ArcSweep, b.ArcSweep,
                                          css::computed::ArcSweep {css::keywords::Cw {}}, context),
      .ArcSize = BlendWithPreferredValue(a.ArcSize, b.ArcSize,
                                         css::computed::ArcSize {css::keywords::Large {}}, context),
      .Rotation = krys::web::style::Blend(a.Rotation, b.Rotation, context),
    };
  }

  // MARK: - Shape (path conversion)
  web::Path PathComputation<css::computed::Shape>::operator()(const css::computed::Shape &value,
                                                              const RectF &boundingBox) noexcept
  {
    // FIXME: We should do some caching here.
    auto pathSource = ShapeSVGPathSource(value.StartingPoint, value, boundingBox.Size());

    web::Path path;
    SVGPathBuilder builder(path);
    (void)SVGPathParser::Parse(pathSource, builder);

    path.Translate(ToSizeF(boundingBox.Location()));

    return path;
  }

  // MARK: - Wind Rule
  WindRule WindRuleComputation<css::computed::Shape>::operator()(const css::computed::Shape &value) noexcept
  {
    return (!value.FillRule || std::holds_alternative<css::keywords::Nonzero>(*value.FillRule))
             ? WindRule::NonZero
             : WindRule::EvenOdd;
  }

  // MARK: - Shape (blending)
  bool Blending<css::computed::Shape>::CanBlend(const css::computed::Shape &a,
                                                const css::computed::Shape &b) noexcept
  {
    return ComputeWindRule(a) == ComputeWindRule(b) && style::CanBlend(a.Commands, b.Commands);
  }

  css::computed::Shape Blending<css::computed::Shape>::Blend(const css::computed::Shape &a,
                                                             const css::computed::Shape &b,
                                                             const BlendingContext &context) noexcept
  {
    return {.FillRule = a.FillRule,
            .StartingPoint = krys::web::style::Blend(a.StartingPoint, b.StartingPoint, context),
            .Commands = krys::web::style::Blend(a.Commands, b.Commands, context)};
  }

  KRYS_NODISCARD bool CanBlendShapeWithPath(const css::computed::Shape &shape,
                                            const css::computed::Path &path) noexcept
  {
    if (ComputeWindRule(shape) != ComputeWindRule(path))
    {
      return false;
    }

    // FIXME: This can be made less expensive by specializing a path
    // consumer to check validity, rather than fully constructing the
    // shape just for the canBlend check.
    //
    // Alternatively, the style::CanBlend() and Blend() functions could be
    // merged, allowing for only a single traversal.

    auto shapeFromPath = MakeShapeFromPath(path);
    return shapeFromPath && style::CanBlend(shape, *shapeFromPath);
  }

  KRYS_NODISCARD Maybe<css::computed::Shape> MakeShapeFromPath(const css::computed::Path &path) noexcept
  {
    // FIXME: Not clear how to convert a initial Move command to the Shape's "from" parameter.
    // https://github.com/w3c/csswg-drafts/issues/10740

    css::CommaSeparatedList<css::computed::ShapeCommand>::Container shapeCommands;
    ShapeConversionPathConsumer converter(shapeCommands);
    SVGPathByteStreamSource source(path.Data.ByteStream);

    if (!SVGPathParser::Parse(source, converter, svg::PathParsingMode::UnalteredParsing))
    {
      return {};
    }

    return css::computed::Shape {
      .FillRule = path.FillRule,
      .StartingPoint = converter.InitialMove().value_or(css::computed::Position {
        css::computed::LengthPercentage<>::Dimension {0}, css::computed::LengthPercentage<>::Dimension {0}}),
      .Commands = {krys::move(shapeCommands)}};
  }
}
