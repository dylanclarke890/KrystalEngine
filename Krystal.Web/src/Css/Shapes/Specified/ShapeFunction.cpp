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

#include "Krystal.Web/Css/Shapes/Specified/ShapeFunction.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css
{
  /// @brief The `to` or `by` of a `curve`.
  // [ to | by ] <end> with <control-point> [ / <control-point> ]?
  template <typename T>
  KRYS_NODISCARD static Maybe<T> ParseCurve(TokenRange &tokens, PropertyParserState &state,
                                            const NumberParsingOptions &options) noexcept
  {
    auto copy = tokens;
    if (!Parse<remove_cvref_t<decltype(T::Affinity)>>(copy, state, options))
    {
      return null;
    }
    auto offset = Parse<decltype(T::Offset)>(copy, state, options);
    if (!offset || !parse_property::ConsumeIdent<ValueId::With>(copy))
    {
      return null;
    }

    using ControlPoint = decltype(T::ControlPoint1);
    auto first = Parse<ControlPoint>(copy, state, options);
    if (!first)
    {
      return null;
    }
    Maybe<ControlPoint> second;
    if (parse_property::ConsumeSlash(copy))
    {
      second = Parse<ControlPoint>(copy, state, options);
      if (!second)
      {
        return null;
      }
    }

    tokens = copy;
    return T {.Offset = krys::move(*offset),
              .ControlPoint1 = krys::move(*first),
              .ControlPoint2 = krys::move(second)};
  }

  /// @brief The `to` or `by` of a `smooth`.
  // [ to | by ] <end> [ with <control-point> ]?
  template <typename T>
  KRYS_NODISCARD static Maybe<T> ParseSmooth(TokenRange &tokens, PropertyParserState &state,
                                             const NumberParsingOptions &options) noexcept
  {
    auto copy = tokens;
    if (!Parse<remove_cvref_t<decltype(T::Affinity)>>(copy, state, options))
    {
      return null;
    }
    auto offset = Parse<decltype(T::Offset)>(copy, state, options);
    if (!offset)
    {
      return null;
    }

    decltype(T::ControlPoint) controlPoint;
    if (parse_property::ConsumeIdent<ValueId::With>(copy))
    {
      controlPoint = Parse<typename decltype(T::ControlPoint)::value_type>(copy, state, options);
      if (!controlPoint)
      {
        return null;
      }
    }

    tokens = copy;
    return T {.Offset = krys::move(*offset), .ControlPoint = krys::move(controlPoint)};
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::RelativeControlPoint>
    Parse<specified::RelativeControlPoint>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                       const NumberParsingOptions &options) noexcept
  {
    auto copy = tokens;
    auto offset = css::Parse<specified::CoordinatePair>(copy, state, options);
    if (!offset)
    {
      return null;
    }

    Maybe<specified::ControlPointAnchor> anchor;
    if (parse_property::ConsumeIdent<ValueId::From>(copy))
    {
      anchor = css::Parse<specified::ControlPointAnchor>(copy, state, options);
      if (!anchor)
      {
        return null;
      }
    }

    tokens = copy;
    return specified::RelativeControlPoint {.Offset = krys::move(*offset), .Anchor = krys::move(anchor)};
  }

  Maybe<specified::AbsoluteControlPoint>
    Parse<specified::AbsoluteControlPoint>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                       const NumberParsingOptions &options) noexcept
  {
    // FIXME: [<length-percentage> <length-percentage>] is valid for both <position> and
    // <relative-control-point>. We currently try <relative-control-point> first, but this ambiguity should
    // probably be explicitly resolved in the spec.
    if (auto relative = css::Parse<specified::RelativeControlPoint>(tokens, state, options))
    {
      return specified::AbsoluteControlPoint {
        .Offset = specified::Position {specified::TwoComponentPositionHorizontalVertical {
          specified::TwoComponentPositionHorizontal {relative->Offset->x()},
          specified::TwoComponentPositionVertical {relative->Offset->y()}}},
        .Anchor = relative->Anchor};
    }

    auto position = css::Parse<specified::Position>(tokens, state, options);
    return position ? Maybe<specified::AbsoluteControlPoint> {specified::AbsoluteControlPoint {
                        .Offset = krys::move(*position), .Anchor = null}}
                    : null;
  }

  Maybe<specified::CurveCommand::To>
    Parse<specified::CurveCommand::To>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                   const NumberParsingOptions &options) noexcept
  {
    return ParseCurve<specified::CurveCommand::To>(tokens, state, options);
  }

  Maybe<specified::CurveCommand::By>
    Parse<specified::CurveCommand::By>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                   const NumberParsingOptions &options) noexcept
  {
    return ParseCurve<specified::CurveCommand::By>(tokens, state, options);
  }

  Maybe<specified::SmoothCommand::To>
    Parse<specified::SmoothCommand::To>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                    const NumberParsingOptions &options) noexcept
  {
    return ParseSmooth<specified::SmoothCommand::To>(tokens, state, options);
  }

  Maybe<specified::SmoothCommand::By>
    Parse<specified::SmoothCommand::By>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                    const NumberParsingOptions &options) noexcept
  {
    return ParseSmooth<specified::SmoothCommand::By>(tokens, state, options);
  }

  Maybe<specified::ArcCommand>
    Parse<specified::ArcCommand>::operator()(TokenRange &tokens, PropertyParserState &state,
                                             const NumberParsingOptions &options) noexcept
  {
    auto copy = tokens;
    if (!parse_property::ConsumeIdent<ValueId::Arc>(copy))
    {
      return null;
    }
    auto toBy = css::Parse<decltype(specified::ArcCommand::ToBy)>(copy, state, options);
    if (!toBy || !parse_property::ConsumeIdent<ValueId::Of>(copy))
    {
      return null;
    }
    auto size = css::Parse<specified::ArcCommand::SizeOfEllipse>(copy, state, options);
    if (!size)
    {
      return null;
    }

    Maybe<specified::ArcSweep> arcSweep;
    Maybe<specified::ArcSize> arcSize;
    Maybe<specified::Angle<>> rotation;
    while (true)
    {
      if (!arcSweep && (arcSweep = css::Parse<specified::ArcSweep>(copy, state, options)))
      {
        continue;
      }
      if (!arcSize && (arcSize = css::Parse<specified::ArcSize>(copy, state, options)))
      {
        continue;
      }
      if (!rotation && parse_property::ConsumeIdent<ValueId::Rotate>(copy))
      {
        rotation = css::Parse<specified::Angle<>>(copy, state, options);
        if (!rotation)
        {
          return null;
        }
        continue;
      }
      break;
    }

    tokens = copy;
    return specified::ArcCommand {.ToBy = krys::move(*toBy),
                                  .Size = krys::move(*size),
                                  .ArcSweep = arcSweep.value_or(specified::ArcSweep {keywords::Ccw {}}),
                                  .ArcSize = arcSize.value_or(specified::ArcSize {keywords::Small {}}),
                                  .Rotation = rotation.value_or(specified::Angle<> {0_css_deg})};
  }

  Maybe<specified::Shape> Parse<specified::Shape>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                              const NumberParsingOptions &options) noexcept
  {
    auto copy = tokens;
    auto fillRule = css::Parse<specified::FillRule>(copy, state, options);
    if (!parse_property::ConsumeIdent<ValueId::From>(copy))
    {
      return null;
    }
    auto startingPoint = css::Parse<specified::Position>(copy, state, options);
    if (!startingPoint || !parse_property::ConsumeComma(copy))
    {
      return null;
    }
    auto commands = css::Parse<specified::Shape::CommandsType>(copy, state, options);
    if (!commands)
    {
      return null;
    }

    tokens = copy;
    return specified::Shape {.FillRule = krys::move(fillRule),
                             .StartingPoint = krys::move(*startingPoint),
                             .Commands = krys::move(*commands)};
  }
}
