/*
 * Copyright (C) 2016-2023 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Modules/Shapes/ShapesParsing.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/BackgroundsParsing.hpp"
#include "Krystal.Web/Css/Modules/Borders/BordersParsing.hpp"
#include "Krystal.Web/Css/Modules/Images/ImagesParsing.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Specified/BasicShape.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Specified/ShapeOutside.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AngleDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Position.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Quads.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Values/BasicShapeValue.hpp"
#include "Krystal.Web/Css/Values/PathValue.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Css/Values/ValueListBuilder.hpp"
#include "Krystal.Web/Svg/Internals/SVGPathByteStream.hpp"
#include "Krystal.Web/Svg/Internals/SVGPathUtilities.hpp"

namespace krys::web::css::parse_property
{
  using namespace css::literals;

  template <ValueId Name, typename T>
  KRYS_NODISCARD static css::specified::BasicShape ToBasicShape(T parameters) noexcept
  {
    return css::specified::BasicShape {FunctionNotation<Name, T> {krys::move(parameters)}};
  }

  template <ValueId Name, typename T>
  KRYS_NODISCARD static Maybe<css::specified::BasicShape> ToBasicShape(Maybe<T> parameters) noexcept
  {
    if (!parameters)
    {
      return null;
    }

    return ToBasicShape<Name>(krys::move(*parameters));
  }

  KRYS_NODISCARD static Maybe<css::specified::FillRule> FillRuleFromValueId(ValueId id) noexcept
  {
    switch (id)
    {
      case ValueId::Nonzero:
      {
        return css::specified::FillRule {keywords::Nonzero {}};
      }
      case ValueId::Evenodd:
      {
        return css::specified::FillRule {keywords::Evenodd {}};
      }
      default:
      {
        return null;
      }
    }
  }

  KRYS_NODISCARD static Maybe<css::specified::FillRule> PeekFillRule(TokenRange &tokens) noexcept
  {
    // <'fill-rule'> = nonzero | evenodd
    // https://svgwg.org/svg2-draft/painting.html#FillRuleProperty

    return PeekIdentUsingMapping(tokens, FillRuleFromValueId);
  }

  KRYS_NODISCARD static Maybe<css::specified::FillRule> ConsumeFillRule(TokenRange &tokens) noexcept
  {
    auto result = PeekFillRule(tokens);
    if (result)
    {
      tokens.Discard();
      tokens.DiscardWhitespace();
    }
    return result;
  }

  template <typename Container>
  KRYS_NODISCARD static Maybe<Container> ConsumePair(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    auto tokensCopy = tokens;

    auto p1 = MetaConsumer<typename Container::value_type>::Consume(tokensCopy, state);
    if (!p1)
    {
      return null;
    }
    auto p2 = MetaConsumer<typename Container::value_type>::Consume(tokensCopy, state);
    if (!p2)
    {
      return null;
    }

    tokens = tokensCopy;
    return Container {krys::move(*p1), krys::move(*p2)};
  }

  KRYS_NODISCARD static Maybe<css::specified::CoordinatePair>
    ConsumeCoordinatePair(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <coordinate-pair> = <length-percentage>{2}
    // https://drafts.csswg.org/css-shapes-2/#typedef-shape-coordinate-pair

    return ConsumePair<css::specified::CoordinatePair>(tokens, state);
  }

  KRYS_NODISCARD static Maybe<css::specified::ControlPointAnchor>
    ControlPointAnchorFromValueId(ValueId id) noexcept
  {
    switch (id)
    {
      case ValueId::Start:
      {
        return css::specified::ControlPointAnchor {keywords::Start {}};
      }
      case ValueId::End:
      {
        return css::specified::ControlPointAnchor {keywords::End {}};
      }
      case ValueId::Origin:
      {
        return css::specified::ControlPointAnchor {keywords::Origin {}};
      }
      default:
      {
        return null;
      }
    }
  }

  KRYS_NODISCARD static Maybe<css::specified::RelativeControlPoint>
    ConsumeRelativeControlPoint(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <relative-control-point> = [<coordinate-pair> [from [start | end | origin]]?]
    // Specified https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773

    auto tokensCopy = tokens;

    auto offset = ConsumeCoordinatePair(tokensCopy, state);
    if (!offset)
    {
      return null;
    }

    Maybe<css::specified::ControlPointAnchor> anchor;
    if (ConsumeIdentRaw<ValueId::From>(tokensCopy))
    {
      anchor = ConsumeIdentUsingMapping(tokensCopy, ControlPointAnchorFromValueId);
      if (!anchor)
      {
        return null;
      }
    }

    tokens = tokensCopy;

    return css::specified::RelativeControlPoint {.Offset = krys::move(*offset), .Anchor = krys::move(anchor)};
  }

  KRYS_NODISCARD static Maybe<css::specified::AbsoluteControlPoint>
    ConsumeAbsoluteControlPoint(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <to-control-point> = [<position> | <relative-control-point>]
    // Specified https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773

    // FIXME: [<length-percentage> <length-percentage>] is valid for both <position> and
    // <relative-control-point>. We currently try <relative-control-point> first, but this ambiguity should
    // probably be explicitly resolved in the spec.

    if (auto relativeControlPoint = ConsumeRelativeControlPoint(tokens, state))
    {
      return css::specified::AbsoluteControlPoint {
        .Offset = css::specified::Position {css::specified::TwoComponentPositionHorizontalVertical {
          css::specified::TwoComponentPositionHorizontal {relativeControlPoint->Offset.x()},
          css::specified::TwoComponentPositionVertical {relativeControlPoint->Offset.y()}}},
        .Anchor = relativeControlPoint->Anchor};
    }
    if (auto position = ConsumePositionUnresolved(tokens, state))
    {
      return css::specified::AbsoluteControlPoint {.Offset = krys::move(*position), .Anchor = null};
    }
    return null;
  }

  template <typename TExtent>
  KRYS_NODISCARD static Maybe<TExtent> RadialExtentFromValueId(ValueId id) noexcept
  {
    switch (id)
    {
      case ValueId::ClosestSide:
      {
        return TExtent {keywords::ClosestSide {}};
      }
      case ValueId::ClosestCorner:
      {
        return TExtent {keywords::ClosestCorner {}};
      }
      case ValueId::FarthestSide:
      {
        return TExtent {keywords::FarthestSide {}};
      }
      case ValueId::FarthestCorner:
      {
        return TExtent {keywords::FarthestCorner {}};
      }
      default:
      {
        return null;
      }
    }
  }

  KRYS_NODISCARD static css::specified::Circle::RadialSize
    ConsumeCircleRadialSize(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // NOTE: For circle(), it uses a modified <radial-size> as the two `length-percentage` values are invalid
    // as expressed in the text.
    // <radial-size>    = <radial-extent> | <length [0,∞]>
    // <radial-extent>  = closest-corner | closest-side | farthest-corner | farthest-side
    // Default to `farthest-corner` if no radial-size is provided.
    // https://drafts.csswg.org/css-images-3/#typedef-radial-size

    // FIXME: The above text is what the spec says, but the current implementation uses the following grammar:
    // <radial-size>    = <radial-extent> | <length-percentage [0,∞]>
    // <radial-extent>  = closest-corner | closest-side | farthest-corner | farthest-side
    // Default to `closest-side` if no radial-size is provided.

    // Default to `closest-side` if no radial-size is provided.
    // FIXME: The spec says that `farthest-corner` should be the default, but this does not match the tests.
    auto DefaultValue = []
    {
      return css::specified::Circle::RadialSize {css::specified::Circle::Extent {keywords::ClosestSide {}}};
    };

    if (tokens.Peek().Type() == TokenType::Ident)
    {
      if (auto extent =
            ConsumeIdentUsingMapping(tokens, RadialExtentFromValueId<css::specified::Circle::Extent>))
      {
        return css::specified::Circle::RadialSize {*extent};
      }
      return DefaultValue();
    }

    auto length = MetaConsumer<css::specified::LengthPercentage<NonNegative>>::Consume(tokens, state);
    if (!length)
    {
      return DefaultValue();
    }

    return css::specified::Circle::RadialSize {*length};
  }

  KRYS_NODISCARD static Maybe<css::specified::Circle>
    ConsumeBasicShapeCircleFunctionParameters(TokenRange &args, PropertyParserState &state) noexcept
  {
    // <circle()> = circle( <radial-size>? [ at <position> ]? )
    // https://drafts.csswg.org/css-shapes/#funcdef-basic-shape-circle

    auto radius = ConsumeCircleRadialSize(args, state);

    Maybe<css::specified::Position> position;
    if (ConsumeIdentRaw<ValueId::At>(args))
    {
      position = ConsumePositionUnresolved(args, state);
      if (!position)
      {
        return null;
      }
    }

    return css::specified::Circle {.Radius = krys::move(radius), .Position = krys::move(position)};
  }

  KRYS_NODISCARD static Maybe<css::specified::Ellipse::RadialSize>
    ConsumeEllipseRadialSize(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <radial-size>    = <radial-extent> | <length [0,∞]> | <length-percentage [0,∞]>{2}
    // <radial-extent>  = closest-corner | closest-side | farthest-corner | farthest-side
    // Default to `farthest-corner` if no radial-size is provided.
    // https://drafts.csswg.org/css-images-3/#typedef-radial-size

    // FIXME: The above text is what the spec says, but the current implementation uses the following grammar:
    // <radial-size>    = <radial-extent> | <length-percentage [0,∞]>
    // <radial-extent>  = closest-corner | closest-side | farthest-corner | farthest-side
    // Default to `closest-side` if no radial-size is provided.

    if (tokens.Peek().Type() == TokenType::Ident)
    {
      if (auto extent =
            ConsumeIdentUsingMapping(tokens, RadialExtentFromValueId<css::specified::Ellipse::Extent>))
      {
        return css::specified::Ellipse::RadialSize {*extent};
      }
      return null;
    }

    auto length = MetaConsumer<css::specified::LengthPercentage<NonNegative>>::Consume(tokens, state);
    if (!length)
    {
      return null;
    }

    return css::specified::Ellipse::RadialSize {*length};
  }

  KRYS_NODISCARD static Maybe<css::specified::Ellipse>
    ConsumeBasicShapeEllipseFunctionParameters(TokenRange &args, PropertyParserState &state) noexcept
  {
    // <ellipse()>      = ellipse( <radial-size>? [ at <position> ]? )
    // <radial-size>    = <radial-extent> | <length [0,∞]> | <length-percentage [0,∞]>{2}
    // <radial-extent>  = closest-corner | closest-side | farthest-corner | farthest-side
    // Default to `farthest-corner` if no radial-size is provided.
    // https://drafts.csswg.org/css-shapes/#funcdef-basic-shape-ellipse

    // FIXME: The above text is what the spec says, but the current implementation uses the following grammar:
    // <ellipse()>      = ellipse( [<shape-radius>{2}]? [at <position>]? )
    // <radial-size>    = <radial-extent> | <length-percentage [0,∞]>
    // <radial-extent>  = closest-corner | closest-side | farthest-corner | farthest-side
    // Default to `closest-side closest-side` if no radial-size is provided.

    auto ConsumeRadialSizePair = [&] -> Maybe<SpaceSeparatedPair<css::specified::Ellipse::RadialSize>>
    {
      if (auto radiusX = ConsumeEllipseRadialSize(args, state))
      {
        auto radiusY = ConsumeEllipseRadialSize(args, state);
        if (!radiusY)
        {
          return null;
        }
        return SpaceSeparatedPair<css::specified::Ellipse::RadialSize> {krys::move(*radiusX),
                                                                        krys::move(*radiusY)};
      }

      return SpaceSeparatedPair<css::specified::Ellipse::RadialSize> {
        css::specified::Ellipse::RadialSize {css::specified::Ellipse::Extent {keywords::ClosestSide {}}},
        css::specified::Ellipse::RadialSize {css::specified::Ellipse::Extent {keywords::ClosestSide {}}}};
    };
    auto radii = ConsumeRadialSizePair();
    if (!radii)
    {
      return null;
    }

    Maybe<css::specified::Position> position;
    if (ConsumeIdentRaw<ValueId::At>(args))
    {
      position = ConsumePositionUnresolved(args, state);
      if (!position)
      {
        return null;
      }
    }

    return css::specified::Ellipse {.Radii = krys::move(*radii), .Position = krys::move(position)};
  }

  KRYS_NODISCARD static Maybe<css::specified::Polygon>
    ConsumeBasicShapePolygonFunctionParameters(TokenRange &args, PropertyParserState &state) noexcept
  {
    // <polygon()> = polygon( <'fill-rule'>? [ round <length> ]? , [<length-percentage> <length-percentage>]#
    // ) https://drafts.csswg.org/css-shapes/#funcdef-basic-shape-polygon

    // FIXME: The above text is what the spec says, but the current implementation does not support the
    // "round" clause.

    auto fillRule = ConsumeFillRule(args);

    // FIXME: Consume optional `round` clause here.

    if (fillRule)
    {
      if (!ConsumeComma(args))
      {
        return null;
      }
    }

    css::specified::Polygon::VerticesType::Container vertices;
    do
    {
      auto vertex = ConsumePair<css::specified::Polygon::Vertex>(args, state);
      if (!vertex)
      {
        return null;
      }
      vertices.push_back(krys::move(*vertex));
    } while (ConsumeComma(args));

    return css::specified::Polygon {.FillRule = krys::move(fillRule), .Vertices = {krys::move(vertices)}};
  }

  KRYS_NODISCARD static Maybe<css::specified::Path>
    ConsumeBasicShapePathFunctionParameters(TokenRange &args, EnumSet<PathParsingOption> options) noexcept
  {
    // <path()> = path( <'fill-rule'>? , <string> )
    // https://drafts.csswg.org/css-shapes/#funcdef-basic-shape-path

    if (options.contains(PathParsingOption::RejectPath))
    {
      return null;
    }

    auto fillRule = PeekFillRule(args);
    if (fillRule)
    {
      if (options.contains(PathParsingOption::RejectPathFillRule))
      {
        return null;
      }

      args.Discard();
      args.DiscardWhitespace();
      if (!ConsumeComma(args))
      {
        return null;
      }
    }

    if (args.Peek().Type() != TokenType::String)
    {
      return null;
    }

    SVGPathByteStream byteStream;
    if (!svg::BuildSVGPathByteStreamFromString(args.ConsumeIncludingWhitespace().IdentCodePoints(),
                                               byteStream, svg::PathParsingMode::UnalteredParsing)
        || byteStream.IsEmpty())
    {
      return null;
    }

    return css::specified::Path {.FillRule = krys::move(fillRule),
                                 .Data = {.ByteStream = krys::move(byteStream)}};
  }

  KRYS_NODISCARD static Maybe<css::specified::CommandAffinity> CommandAffinityFromValueId(ValueId id) noexcept
  {
    switch (id)
    {
      case ValueId::To:
      {
        return css::specified::CommandAffinity {keywords::To {}};
      }
      case ValueId::By:
      {
        return css::specified::CommandAffinity {keywords::By {}};
      }
      default:
      {
        return null;
      }
    }
  }

  KRYS_NODISCARD static Maybe<css::specified::CommandAffinity>
    ConsumeShapeCommandAffinity(TokenRange &tokens) noexcept
  {
    // <by-to> = by | to
    // https://drafts.csswg.org/css-shapes-2/#typedef-shape-by-to

    return ConsumeIdentUsingMapping(tokens, CommandAffinityFromValueId);
  }

  KRYS_NODISCARD static Maybe<css::specified::MoveCommand>
    ConsumeShapeMoveCommand(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <move-command> = move [to <position>] | [by <coordinate-pair>]
    // https://drafts.csswg.org/css-shapes-2/#typedef-shape-move-command
    // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773

    auto affinity = ConsumeShapeCommandAffinity(tokens);
    if (!affinity)
    {
      return null;
    }

    return std::visit(CreateVisitor(
                        [&](keywords::To) -> Maybe<css::specified::MoveCommand>
                        {
                          auto position = ConsumePositionUnresolved(tokens, state);
                          if (!position)
                          {
                            return null;
                          }
                          return css::specified::MoveCommand {
                            .ToBy = css::specified::MoveCommand::To {.Offset = krys::move(*position)}};
                        },
                        [&](keywords::By) -> Maybe<css::specified::MoveCommand>
                        {
                          auto coordinatePair = ConsumeCoordinatePair(tokens, state);
                          if (!coordinatePair)
                          {
                            return null;
                          }
                          return css::specified::MoveCommand {
                            .ToBy = css::specified::MoveCommand::By {.Offset = krys::move(*coordinatePair)}};
                        }),
                      *affinity);
  }

  KRYS_NODISCARD static Maybe<css::specified::LineCommand>
    ConsumeShapeLineCommand(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <line-command> = line [to <position>] | [by <coordinate-pair>]
    // https://drafts.csswg.org/css-shapes-2/#typedef-shape-line-command
    // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773

    auto affinity = ConsumeShapeCommandAffinity(tokens);
    if (!affinity)
    {
      return null;
    }

    return std::visit(CreateVisitor(
                        [&](keywords::To) -> Maybe<css::specified::LineCommand>
                        {
                          auto position = ConsumePositionUnresolved(tokens, state);
                          if (!position)
                          {
                            return null;
                          }
                          return css::specified::LineCommand {
                            .ToBy = css::specified::LineCommand::To {.Offset = krys::move(*position)}};
                        },
                        [&](keywords::By) -> Maybe<css::specified::LineCommand>
                        {
                          auto coordinatePair = ConsumeCoordinatePair(tokens, state);
                          if (!coordinatePair)
                          {
                            return null;
                          }
                          return css::specified::LineCommand {
                            .ToBy = css::specified::LineCommand::By {.Offset = krys::move(*coordinatePair)}};
                        }),
                      *affinity);
  }

  KRYS_NODISCARD static Maybe<css::specified::HLineCommand>
    ConsumeShapeHLineCommand(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <horizontal-line-command> = hline [ to [ <length-percentage> | left | center | right | x-start | x-end
    // ] | by <length-percentage> ] https://drafts.csswg.org/css-shapes-2/#typedef-shape-hv-line-command
    // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2426552611
    auto affinity = ConsumeShapeCommandAffinity(tokens);
    if (!affinity)
    {
      return null;
    }

    return std::visit(CreateVisitor(
                        [&](keywords::To) -> Maybe<css::specified::HLineCommand>
                        {
                          auto offset = ConsumeTwoComponentPositionHorizontalUnresolved(tokens, state);
                          if (!offset)
                          {
                            return null;
                          }
                          return css::specified::HLineCommand {
                            .ToBy = css::specified::HLineCommand::To {.Offset = krys::move(*offset)}};
                        },
                        [&](keywords::By) -> Maybe<css::specified::HLineCommand>
                        {
                          auto offset =
                            MetaConsumer<css::specified::LengthPercentage<>>::Consume(tokens, state);
                          if (!offset)
                          {
                            return null;
                          }
                          return css::specified::HLineCommand {
                            .ToBy = css::specified::HLineCommand::By {.Offset = krys::move(*offset)}};
                        }),
                      *affinity);
  }

  KRYS_NODISCARD static Maybe<css::specified::VLineCommand>
    ConsumeShapeVLineCommand(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <hv-line-command> = [... | vline] <by-to> <length-percentage>
    // https://drafts.csswg.org/css-shapes-2/#typedef-shape-hv-line-command

    auto affinity = ConsumeShapeCommandAffinity(tokens);
    if (!affinity)
    {
      return null;
    }

    return std::visit(CreateVisitor(
                        [&](keywords::To) -> Maybe<css::specified::VLineCommand>
                        {
                          auto offset = ConsumeTwoComponentPositionVerticalUnresolved(tokens, state);
                          if (!offset)
                          {
                            return null;
                          }
                          return css::specified::VLineCommand {
                            .ToBy = css::specified::VLineCommand::To {.Offset = krys::move(*offset)}};
                        },
                        [&](keywords::By) -> Maybe<css::specified::VLineCommand>
                        {
                          auto offset =
                            MetaConsumer<css::specified::LengthPercentage<>>::Consume(tokens, state);
                          if (!offset)
                          {
                            return null;
                          }
                          return css::specified::VLineCommand {
                            .ToBy = css::specified::VLineCommand::By {.Offset = krys::move(*offset)}};
                        }),
                      *affinity);
  }

  KRYS_NODISCARD static Maybe<css::specified::CurveCommand>
    ConsumeShapeCurveCommand(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <curve-command> = curve [to <position> with <to-control-point> [/ <to-control-point>]?]
    //                       | [by <coordinate-pair> with <relative-control-point> [/
    //                       <relative-control-point>]?]
    // https://drafts.csswg.org/css-shapes-2/#typedef-shape-curve-command
    // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773

    auto affinity = ConsumeShapeCommandAffinity(tokens);
    if (!affinity)
    {
      return null;
    }

    return std::visit(CreateVisitor(
                        [&](keywords::To) -> Maybe<css::specified::CurveCommand>
                        {
                          auto position = ConsumePositionUnresolved(tokens, state);
                          if (!position)
                          {
                            return null;
                          }

                          if (!ConsumeIdentRaw<ValueId::With>(tokens))
                          {
                            return null;
                          }

                          auto controlPoint1 = ConsumeAbsoluteControlPoint(tokens, state);
                          if (!controlPoint1)
                          {
                            return null;
                          }

                          Maybe<css::specified::AbsoluteControlPoint> controlPoint2;
                          if (ConsumeSlash(tokens))
                          {
                            controlPoint2 = ConsumeAbsoluteControlPoint(tokens, state);
                            if (!controlPoint2)
                            {
                              return null;
                            }
                          }

                          return css::specified::CurveCommand {.ToBy = css::specified::CurveCommand::To {
                                                                 .Offset = krys::move(*position),
                                                                 .ControlPoint1 = krys::move(*controlPoint1),
                                                                 .ControlPoint2 = krys::move(controlPoint2)}};
                        },
                        [&](keywords::By) -> Maybe<css::specified::CurveCommand>
                        {
                          auto coordinatePair = ConsumeCoordinatePair(tokens, state);
                          if (!coordinatePair)
                          {
                            return null;
                          }

                          if (!ConsumeIdentRaw<ValueId::With>(tokens))
                          {
                            return null;
                          }

                          auto controlPoint1 = ConsumeRelativeControlPoint(tokens, state);
                          if (!controlPoint1)
                          {
                            return null;
                          }

                          Maybe<css::specified::RelativeControlPoint> controlPoint2;
                          if (ConsumeSlash(tokens))
                          {
                            controlPoint2 = ConsumeRelativeControlPoint(tokens, state);
                            if (!controlPoint2)
                            {
                              return null;
                            }
                          }

                          return css::specified::CurveCommand {.ToBy = css::specified::CurveCommand::By {
                                                                 .Offset = krys::move(*coordinatePair),
                                                                 .ControlPoint1 = krys::move(*controlPoint1),
                                                                 .ControlPoint2 = krys::move(controlPoint2)}};
                        }),
                      *affinity);
  }

  KRYS_NODISCARD static Maybe<css::specified::SmoothCommand>
    ConsumeShapeSmoothCommand(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <smooth-command> = smooth [to <position> [with <to-control-point>]?]
    //                         | [by <coordinate-pair> [with <relative-control-point>]?]
    // https://drafts.csswg.org/css-shapes-2/#typedef-shape-smooth-command
    // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773

    auto affinity = ConsumeShapeCommandAffinity(tokens);
    if (!affinity)
    {
      return null;
    }

    return std::visit(CreateVisitor(
                        [&](keywords::To) -> Maybe<css::specified::SmoothCommand>
                        {
                          auto position = ConsumePositionUnresolved(tokens, state);
                          if (!position)
                          {
                            return null;
                          }

                          Maybe<css::specified::AbsoluteControlPoint> controlPoint;
                          if (ConsumeIdentRaw<ValueId::With>(tokens))
                          {
                            controlPoint = ConsumeAbsoluteControlPoint(tokens, state);
                            if (!controlPoint)
                            {
                              return null;
                            }
                          }

                          return css::specified::SmoothCommand {
                            .ToBy = css::specified::SmoothCommand::To {
                              .Offset = krys::move(*position), .ControlPoint = krys::move(controlPoint)}};
                        },
                        [&](keywords::By) -> Maybe<css::specified::SmoothCommand>
                        {
                          auto coordinatePair = ConsumeCoordinatePair(tokens, state);
                          if (!coordinatePair)
                          {
                            return null;
                          }

                          Maybe<css::specified::RelativeControlPoint> controlPoint;
                          if (ConsumeIdentRaw<ValueId::With>(tokens))
                          {
                            controlPoint = ConsumeRelativeControlPoint(tokens, state);
                            if (!controlPoint)
                            {
                              return null;
                            }
                          }

                          return css::specified::SmoothCommand {.ToBy = css::specified::SmoothCommand::By {
                                                                  .Offset = krys::move(*coordinatePair),
                                                                  .ControlPoint = krys::move(controlPoint)}};
                        }),
                      *affinity);
  }

  KRYS_NODISCARD static Maybe<css::specified::ArcCommand>
    ConsumeShapeArcCommand(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <arc-command> = arc [to <position>] | [by <coordinate-pair>] of <length-percentage>{1,2} [<arc-sweep>?
    // || <arc-size>? || [rotate <angle>]?] https://drafts.csswg.org/css-shapes-2/#typedef-shape-arc-command
    // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773

    auto affinity = ConsumeShapeCommandAffinity(tokens);
    if (!affinity)
    {
      return null;
    }

    using ToBy = Variant<css::specified::ArcCommand::To, css::specified::ArcCommand::By>;
    auto toBy = std::visit(CreateVisitor(
                             [&](keywords::To) -> Maybe<ToBy>
                             {
                               auto position = ConsumePositionUnresolved(tokens, state);
                               if (!position)
                               {
                                 return null;
                               }
                               return ToBy {css::specified::ArcCommand::To {krys::move(*position)}};
                             },
                             [&](keywords::By) -> Maybe<ToBy>
                             {
                               auto coordinatePair = ConsumeCoordinatePair(tokens, state);
                               if (!coordinatePair)
                               {
                                 return null;
                               }
                               return ToBy {css::specified::ArcCommand::By {krys::move(*coordinatePair)}};
                             }),
                           *affinity);
    if (!toBy)
    {
      return null;
    }

    if (!ConsumeIdentRaw<ValueId::Of>(tokens))
    {
      return null;
    }

    auto length1 = MetaConsumer<css::specified::LengthPercentage<>>::Consume(tokens, state);
    if (!length1)
    {
      return null;
    }
    auto length2 = MetaConsumer<css::specified::LengthPercentage<>>::Consume(tokens, state);
    if (!length2)
    {
      length2 = length1; // Copy `length1` to `length2` if there is only one length consumed.
    }

    Maybe<css::specified::ArcSweep> arcSweep;
    Maybe<css::specified::ArcSize> arcSize;
    Maybe<css::specified::Angle<>> angle;

    auto AtEndOfCommand = [&]
    {
      return tokens.IsAtEnd() || tokens.Peek().Type() == TokenType::Comma;
    };

    while (!AtEndOfCommand())
    {
      auto ident =
        ConsumeIdentRaw<ValueId::Cw, ValueId::Ccw, ValueId::Large, ValueId::Small, ValueId::Rotate>(tokens);
      if (!ident)
      {
        return null;
      }

      switch (*ident)
      {
        case ValueId::Cw:
        {
          if (arcSweep)
          {
            return null;
          }
          arcSweep = keywords::Cw {};
          break;
        }
        case ValueId::Ccw:
        {
          if (arcSweep)
          {
            return null;
          }
          arcSweep = keywords::Ccw {};
          break;
        }
        case ValueId::Large:
        {
          if (arcSize)
          {
            return null;
          }
          arcSize = keywords::Large {};
          break;
        }
        case ValueId::Small:
        {
          if (arcSize)
          {
            return null;
          }
          arcSize = keywords::Small {};
          break;
        }
        case ValueId::Rotate:
        {
          if (angle)
          {
            return null;
          }

          angle = MetaConsumer<css::specified::Angle<>>::Consume(tokens, state);
          if (!angle)
          {
            return null;
          }
          break;
        }
        default:
        {
          break;
        }
      }
    }

    return css::specified::ArcCommand {
      .ToBy = krys::move(*toBy),
      .Size = {krys::move(*length1), krys::move(*length2)},
      .ArcSweep = arcSweep.value_or(css::specified::ArcSweep {keywords::Ccw {}}),
      .ArcSize = arcSize.value_or(css::specified::ArcSize {keywords::Small {}}),
      .Rotation = angle.value_or(css::specified::Angle<> {0_css_deg})};
  }

  KRYS_NODISCARD static Maybe<css::specified::ShapeCommand>
    ConsumeShapeCommand(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    if (tokens.Peek().Type() != TokenType::Ident)
    {
      return null;
    }

    auto id = tokens.ConsumeIncludingWhitespace().ValueId();
    switch (id)
    {
      case ValueId::Move:
      {
        if (auto command = ConsumeShapeMoveCommand(tokens, state))
        {
          return css::specified::ShapeCommand {krys::move(*command)};
        }
        break;
      }
      case ValueId::Line:
      {
        if (auto command = ConsumeShapeLineCommand(tokens, state))
        {
          return css::specified::ShapeCommand {krys::move(*command)};
        }
        break;
      }
      case ValueId::Hline:
      {
        if (auto command = ConsumeShapeHLineCommand(tokens, state))
        {
          return css::specified::ShapeCommand {krys::move(*command)};
        }
        break;
      }
      case ValueId::Vline:
      {
        if (auto command = ConsumeShapeVLineCommand(tokens, state))
        {
          return css::specified::ShapeCommand {krys::move(*command)};
        }
        break;
      }
      case ValueId::Curve:
      {
        if (auto command = ConsumeShapeCurveCommand(tokens, state))
        {
          return css::specified::ShapeCommand {krys::move(*command)};
        }
        break;
      }
      case ValueId::Smooth:
      {
        if (auto command = ConsumeShapeSmoothCommand(tokens, state))
        {
          return css::specified::ShapeCommand {krys::move(*command)};
        }
        break;
      }
      case ValueId::Arc:
      {
        if (auto command = ConsumeShapeArcCommand(tokens, state))
        {
          return css::specified::ShapeCommand {krys::move(*command)};
        }
        break;
      }
      case ValueId::Close:
      {
        return css::specified::ShapeCommand {css::specified::CloseCommand {}};
      }
      default:
      {
        break;
      }
    }

    return null;
  }

  KRYS_NODISCARD static Maybe<css::specified::Shape>
    ConsumeBasicShapeShapeFunctionParameters(TokenRange &args, PropertyParserState &state) noexcept
  {
    // shape() = shape( <'fill-rule'>? from <coordinate-pair>, <shape-command># )
    // https://drafts.csswg.org/css-shapes-2/#shape-function

    auto fillRule = ConsumeFillRule(args);

    if (!ConsumeIdentRaw<ValueId::From>(args))
    {
      return null;
    }

    // FIXME: The spec says this should be a <coordinate-pair>, but the tests and some comments indicate it
    // has changed to position.
    auto startingPoint = ConsumePositionUnresolved(args, state);
    if (!startingPoint)
    {
      return null;
    }

    if (!ConsumeComma(args))
    {
      return null;
    }

    css::specified::Shape::CommandsType::Container commands;
    do
    {
      auto command = ConsumeShapeCommand(args, state);
      if (!command)
      {
        return null;
      }

      commands.push_back(krys::move(*command));
    } while (ConsumeComma(args));

    return css::specified::Shape {.FillRule = krys::move(fillRule),
                                  .StartingPoint = krys::move(*startingPoint),
                                  .Commands = {krys::move(commands)}};
  }

  // MARK: - <rect()>

  KRYS_NODISCARD static Maybe<css::specified::RectShape::Edge>
    ConsumeBasicShapeRectEdge(TokenRange &args, PropertyParserState &state) noexcept
  {
    // <rect-edge> = [ <length-percentage> | auto ]

    if (args.Peek().Type() == TokenType::Ident)
    {
      if (args.Peek().ValueId() == ValueId::Auto)
      {
        args.Discard();
        args.DiscardWhitespace();
        return css::specified::RectShape::Edge {keywords::Auto {}};
      }
      return null;
    }

    if (auto edge = MetaConsumer<css::specified::LengthPercentage<>>::Consume(args, state))
    {
      return css::specified::RectShape::Edge {krys::move(*edge)};
    }

    return null;
  }

  KRYS_NODISCARD static Maybe<SpaceSeparatedRectEdges<css::specified::RectShape::Edge>>
    ConsumeBasicShapeRectEdges(TokenRange &args, PropertyParserState &state) noexcept
  {
    // <rect-edges> = <rect-edge>{4}

    auto top = ConsumeBasicShapeRectEdge(args, state);
    if (!top)
    {
      return null;
    }
    auto right = ConsumeBasicShapeRectEdge(args, state);
    if (!right)
    {
      return null;
    }
    auto bottom = ConsumeBasicShapeRectEdge(args, state);
    if (!bottom)
    {
      return null;
    }
    auto left = ConsumeBasicShapeRectEdge(args, state);
    if (!left)
    {
      return null;
    }
    return SpaceSeparatedRectEdges<css::specified::RectShape::Edge> {krys::move(*top), krys::move(*right),
                                                                     krys::move(*bottom), krys::move(*left)};
  }

  KRYS_NODISCARD static Maybe<css::specified::RectShape>
    ConsumeBasicShapeRectFunctionParameters(TokenRange &args, PropertyParserState &state) noexcept
  {
    // <rect()> = rect( [ <length-percentage> | auto ]{4} [ round <'border-radius'> ]? )
    // https://drafts.csswg.org/css-shapes-1/#funcdef-basic-shape-rect

    auto edges = ConsumeBasicShapeRectEdges(args, state);
    if (!edges)
    {
      return null;
    }

    Maybe<css::specified::BorderRadius> radii;
    if (ConsumeIdentRaw<ValueId::Round>(args))
    {
      radii = ConsumeUnresolvedBorderRadius(args, state);
      if (!radii)
      {
        return null;
      }
    }

    return css::specified::RectShape {.Edges = krys::move(*edges),
                                      .Radii = radii.value_or(css::specified::BorderRadius::DefaultValue())};
  }

  // MARK: - <xywh()>

  KRYS_NODISCARD static Maybe<css::specified::Xywh>
    ConsumeBasicShapeXywhFunctionParameters(TokenRange &args, PropertyParserState &state) noexcept
  {
    // <xywh()> = xywh( <length-percentage>{2} <length-percentage [0,∞]>{2} [ round <'border-radius'> ]? )
    // https://drafts.csswg.org/css-shapes-1/#funcdef-basic-shape-xywh

    auto location = ConsumePair<css::specified::Xywh::LocationType>(args, state);
    if (!location)
    {
      return null;
    }
    auto size = ConsumePair<css::specified::Xywh::SizeType>(args, state);
    if (!size)
    {
      return null;
    }

    Maybe<css::specified::BorderRadius> radii;
    if (ConsumeIdentRaw<ValueId::Round>(args))
    {
      radii = ConsumeUnresolvedBorderRadius(args, state);
      if (!radii)
      {
        return null;
      }
    }

    return css::specified::Xywh {.Location = krys::move(*location),
                                 .Size = krys::move(*size),
                                 .Radii = radii.value_or(css::specified::BorderRadius::DefaultValue())};
  }

  // MARK: - <inset()>

  KRYS_NODISCARD static Maybe<css::specified::Inset::InsetsType>
    ConsumeBasicShapeInsetInsets(TokenRange &args, PropertyParserState &state) noexcept
  {
    // <insets> = <length-percentage>{1,4}

    auto inset1 = MetaConsumer<css::specified::LengthPercentage<>>::Consume(args, state);
    if (!inset1)
    {
      return null;
    }

    auto inset2 = MetaConsumer<css::specified::LengthPercentage<>>::Consume(args, state);
    if (!inset2)
    {
      return CompleteQuad<css::specified::Inset::InsetsType>(krys::move(*inset1));
    }

    auto inset3 = MetaConsumer<css::specified::LengthPercentage<>>::Consume(args, state);
    if (!inset3)
    {
      return CompleteQuad<css::specified::Inset::InsetsType>(krys::move(*inset1), krys::move(*inset2));
    }

    auto inset4 = MetaConsumer<css::specified::LengthPercentage<>>::Consume(args, state);
    if (!inset4)
    {
      return CompleteQuad<css::specified::Inset::InsetsType>(krys::move(*inset1), krys::move(*inset2),
                                                             krys::move(*inset3));
    }

    return css::specified::Inset::InsetsType {krys::move(*inset1), krys::move(*inset2), krys::move(*inset3),
                                              krys::move(*inset4)};
  }

  KRYS_NODISCARD static Maybe<css::specified::Inset>
    ConsumeBasicShapeInsetFunctionParameters(TokenRange &args, PropertyParserState &state) noexcept
  {
    // <inset()> = inset( <length-percentage>{1,4} [ round <'border-radius'> ]? )
    // https://drafts.csswg.org/css-shapes-1/#funcdef-basic-shape-inset

    auto insets = ConsumeBasicShapeInsetInsets(args, state);
    if (!insets)
    {
      return null;
    }

    Maybe<css::specified::BorderRadius> radii;
    if (ConsumeIdentRaw<ValueId::Round>(args))
    {
      radii = ConsumeUnresolvedBorderRadius(args, state);
      if (!radii)
      {
        return null;
      }
    }

    return css::specified::Inset {.Insets = krys::move(*insets),
                                  .Radii = radii.value_or(css::specified::BorderRadius::DefaultValue())};
  }

  // MARK: - <basic-shape>

  namespace
  {
    /// @brief Consumes a `<basic-shape>` as its specified type.
    KRYS_NODISCARD Maybe<css::specified::BasicShape>
      ConsumeBasicShapeRaw(TokenRange &tokens, PropertyParserState &state,
                           EnumSet<PathParsingOption> options) noexcept
    {
      // <basic-shape> = <circle()> | <ellipse() | <inset()> | <path()> | <polygon()> | <rect()> | <shape()> |
      // <xywh()>
      // https://drafts.csswg.org/css-shapes/#typedef-basic-shape

      auto tokensCopy = tokens;

      if (tokensCopy.Peek().Type() != TokenType::Function)
      {
        return {};
      }

      auto id = tokensCopy.Peek().FunctionId();
      auto args = ConsumeFunction(tokensCopy);

      Maybe<css::specified::BasicShape> result;
      if (id == ValueId::Circle)
      {
        result = ToBasicShape<ValueId::Circle>(ConsumeBasicShapeCircleFunctionParameters(args, state));
      }
      else if (id == ValueId::Ellipse)
      {
        result = ToBasicShape<ValueId::Ellipse>(ConsumeBasicShapeEllipseFunctionParameters(args, state));
      }
      else if (id == ValueId::Polygon)
      {
        result = ToBasicShape<ValueId::Polygon>(ConsumeBasicShapePolygonFunctionParameters(args, state));
      }
      else if (id == ValueId::Inset)
      {
        result = ToBasicShape<ValueId::Inset>(ConsumeBasicShapeInsetFunctionParameters(args, state));
      }
      else if (id == ValueId::Rect)
      {
        result = ToBasicShape<ValueId::Rect>(ConsumeBasicShapeRectFunctionParameters(args, state));
      }
      else if (id == ValueId::Xywh)
      {
        result = ToBasicShape<ValueId::Xywh>(ConsumeBasicShapeXywhFunctionParameters(args, state));
      }
      else if (id == ValueId::Path)
      {
        result = ToBasicShape<ValueId::Path>(ConsumeBasicShapePathFunctionParameters(args, options));
      }
      else if (id == ValueId::Shape)
      {
        result = ToBasicShape<ValueId::Shape>(ConsumeBasicShapeShapeFunctionParameters(args, state));
      }

      if (!result || !args.IsAtEnd())
      {
        return {};
      }

      tokens = tokensCopy;
      return result;
    }
  }

  RefPtr<Value> ConsumeBasicShape(TokenRange &tokens, PropertyParserState &state,
                                  EnumSet<PathParsingOption> options) noexcept
  {
    auto shape = ConsumeBasicShapeRaw(tokens, state, options);
    if (!shape)
    {
      return nullptr;
    }
    return BasicShapeValue::Create(krys::move(*shape));
  }

  RefPtr<Value> ConsumePath(TokenRange &tokens, PropertyParserState &) noexcept
  {
    // <path()> = path( <'fill-rule'>? , <string> )
    // https://drafts.csswg.org/css-shapes/#funcdef-basic-shape-path

    if (tokens.Peek().Type() != TokenType::Function)
    {
      return nullptr;
    }
    if (tokens.Peek().FunctionId() != ValueId::Path)
    {
      return nullptr;
    }

    auto args = ConsumeFunction(tokens);
    auto result = ConsumeBasicShapePathFunctionParameters(args, {});
    if (!result || !args.IsAtEnd())
    {
      return nullptr;
    }

    return PathValue::Create(css::specified::PathFunction {.Parameters = krys::move(*result)});
  }

  namespace
  {
    // <shape-box> = <visual-box> | margin-box
    // <visual-box> = content-box | padding-box | border-box
    // https://drafts.csswg.org/css-shapes-1/#typedef-shape-box
    KRYS_NODISCARD Maybe<css::specified::ShapeBox> ConsumeShapeBoxRaw(TokenRange &tokens) noexcept
    {
      auto keyword =
        ConsumeIdentRaw<ValueId::ContentBox, ValueId::PaddingBox, ValueId::BorderBox, ValueId::MarginBox>(
          tokens);
      if (!keyword)
      {
        return null;
      }
      switch (*keyword)
      {
        case ValueId::ContentBox: return css::specified::ShapeBox {keywords::ContentBox {}};
        case ValueId::PaddingBox: return css::specified::ShapeBox {keywords::PaddingBox {}};
        case ValueId::BorderBox:  return css::specified::ShapeBox {keywords::BorderBox {}};
        default:                  return css::specified::ShapeBox {keywords::MarginBox {}};
      }
    }
  }

  RefPtr<Value> ConsumeShapeOutside(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'shape-outside'> = none | [ <basic-shape> || <shape-box> ] | <image>
    // https://drafts.csswg.org/css-shapes-1/#propdef-shape-outside
    using ShapeOutsideValue = TypedValue<css::specified::ShapeOutside>;

    if (auto imageOrNone = ConsumeImageOrNone(tokens, state))
    {
      if (imageOrNone->ValueId() == ValueId::None)
      {
        return ShapeOutsideValue::Create({keywords::None {}});
      }
      Ref<Value> image = krys::move(imageOrNone);
      return ShapeOutsideValue::Create({css::specified::ShapeOutside::Image {krys::move(image)}});
    }

    auto box = ConsumeShapeBoxRaw(tokens);
    // FIXME: The spec says we should allows `path()` functions.
    auto shape = ConsumeBasicShapeRaw(tokens, state, PathParsingOption::RejectPath);
    if (!box)
    {
      box = ConsumeShapeBoxRaw(tokens);
    }
    if (!shape && !box)
    {
      return nullptr;
    }

    // margin-box is the default beside a shape.
    if (shape && box && HoldsAlternative<keywords::MarginBox>(*box))
    {
      box = null;
    }
    return ShapeOutsideValue::Create(
      {css::specified::ShapeOutside::ShapeAndBox {.Shape = krys::move(shape), .Box = krys::move(box)}});
  }
}
