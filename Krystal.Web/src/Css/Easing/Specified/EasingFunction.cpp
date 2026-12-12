/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Easing/Specified/EasingFunction.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::parse_property
{
  KRYS_NODISCARD static Maybe<specified::EasingFunction>
    ConsumeStepsEasingFunction(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <steps-easing-function> = steps( <integer>, <steps-easing-function-position>? )
    // <steps-easing-function-position> = jump-start | jump-end | jump-none | jump-both | start | end
    //
    // with range constraints, this is:
    //
    // <steps-easing-function> = steps( <integer [1,∞]>, jump-start )
    //                         | steps( <integer [1,∞]>, jump-end )
    //                         | steps( <integer [1,∞]>, jump-both )
    //                         | steps( <integer [1,∞]>, start )
    //                         | steps( <integer [1,∞]>, end )
    //                         | steps( <integer [2,∞]>, jump-none )
    // https://drafts.csswg.org/css-easing-2/#funcdef-steps

    krys_debug_assert(tokens.Peek().FunctionId() == KeywordId::Steps);
    auto rangeCopy = tokens;
    auto args = ConsumeFunction(rangeCopy);

    // Stash args so we can re-parse if we get `jump-none`.
    auto stashedArgs = args;

    auto steps = Parse<specified::Integer<Positive>>(args, state);
    if (!steps)
    {
      return {};
    }

    Maybe<specified::StepsEasingParameters> parameters;

    if (ConsumeComma(args))
    {
      switch (args.ConsumeIncludingWhitespace().KeywordId())
      {
        case KeywordId::JumpStart:
        {
          parameters = {specified::StepsEasingParameters::JumpStart {krys::move(*steps)}};
          break;
        }
        case KeywordId::JumpEnd:
        {
          parameters = {specified::StepsEasingParameters::JumpEnd {krys::move(*steps)}};
          break;
        }
        case KeywordId::JumpNone:
        {
          // "The first parameter specifies the number of intervals in the function. It must be a
          //  positive integer greater than 0 unless the second parameter is jump-none in which
          //  case it must be a positive integer greater than 1."

          // Re-parse `steps` to account for different type requirement.
          auto stepsJumpNone =
            Parse<specified::Integer<NumericRange {2, NumericRange::Inf}>>(stashedArgs, state);
          if (!stepsJumpNone)
          {
            return {};
          }

          parameters = {specified::StepsEasingParameters::JumpNone {krys::move(*stepsJumpNone)}};
          break;
        }

        case KeywordId::JumpBoth:
        {
          parameters = {specified::StepsEasingParameters::JumpBoth {krys::move(*steps)}};
          break;
        }
        case KeywordId::Start:
        {
          parameters = {specified::StepsEasingParameters::Start {krys::move(*steps)}};
          break;
        }
        case KeywordId::End:
        {
          parameters = {specified::StepsEasingParameters::End {krys::move(*steps)}};
          break;
        }
        default:
        {
          return {};
        }
      }
    }
    else
    {
      parameters = {specified::StepsEasingParameters::End {krys::move(*steps)}};
    }

    if (!args.IsAtEnd())
    {
      return {};
    }

    tokens = rangeCopy;

    return specified::EasingFunction {specified::StepsEasingFunction {.Parameters = krys::move(*parameters)}};
  }

  KRYS_NODISCARD static Maybe<specified::LinearEasingParameters::Stop::Length>
    ConsumeLinearEasingFunctionStopLength(TokenRange &args, PropertyParserState &state) noexcept
  {
    // <linear-easing-function-stop-length> = <percentage>{0,2}

    auto input = Parse<specified::Percentage<>>(args, state);
    if (!input)
    {
      return {};
    }

    auto extra = Parse<specified::Percentage<>>(args, state);

    return specified::LinearEasingParameters::Stop::Length {.Input = krys::move(*input),
                                                            .Extra = krys::move(extra)};
  }

  KRYS_NODISCARD static Maybe<specified::LinearEasingParameters::Stop>
    ConsumeLinearEasingFunctionStop(TokenRange &args, PropertyParserState &state) noexcept
  {
    // <linear-easing-function-stop> = <number> && <percentage>{0,2}

    auto output = Parse<specified::Number<>>(args, state);
    if (!output)
    {
      return {};
    }

    auto input = ConsumeLinearEasingFunctionStopLength(args, state);
    return specified::LinearEasingParameters::Stop {.Output = krys::move(*output),
                                                    .Input = krys::move(input)};
  }

  KRYS_NODISCARD static Maybe<specified::EasingFunction>
    ConsumeLinearEasingFunction(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <linear()> = linear( [ <number> && <percentage>{0,2} ]# )
    // https://drafts.csswg.org/css-easing-2/#funcdef-linear

    krys_debug_assert(tokens.Peek().FunctionId() == KeywordId::Linear);
    auto rangeCopy = tokens;
    auto args = ConsumeFunction(rangeCopy);

    SmallList<specified::LinearEasingParameters::Stop> stops;

    while (true)
    {
      auto stop = ConsumeLinearEasingFunctionStop(args, state);
      if (!stop)
      {
        // A comma must be followed by another stop.
        if (!stops.empty())
        {
          return {};
        }

        break;
      }

      stops.push_back(krys::move(*stop));

      if (!ConsumeComma(args))
      {
        break;
      }
    }

    if (!args.IsAtEnd() || stops.size() < 2)
    {
      return {};
    }

    tokens = rangeCopy;

    return specified::EasingFunction {
      specified::LinearEasingFunction {.Parameters = {.Stops = {krys::move(stops)}}}};
  }

  KRYS_NODISCARD static Maybe<specified::EasingFunction>
    ConsumeCubicBezierEasingFunction(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <cubic-bezier()> = cubic-bezier( [ <number [0,1]>, <number> ]#{2} )
    // https://drafts.csswg.org/css-easing-2/#funcdef-cubic-bezier

    krys_debug_assert(tokens.Peek().FunctionId() == KeywordId::CubicBezier);
    auto rangeCopy = tokens;
    auto args = ConsumeFunction(rangeCopy);

    auto x1 = Parse<specified::Number<ClosedUnitRange>>(args, state);
    if (!x1)
    {
      return {};
    }

    if (!ConsumeComma(args))
    {
      return {};
    }

    auto y1 = Parse<specified::Number<>>(args, state);
    if (!y1)
    {
      return {};
    }

    if (!ConsumeComma(args))
    {
      return {};
    }

    auto x2 = Parse<specified::Number<ClosedUnitRange>>(args, state);
    if (!x2)
    {
      return {};
    }

    if (!ConsumeComma(args))
    {
      return {};
    }

    auto y2 = Parse<specified::Number<>>(args, state);
    if (!y2)
    {
      return {};
    }

    if (!args.IsAtEnd())
    {
      return {};
    }

    tokens = rangeCopy;

    return specified::EasingFunction {specified::CubicBezierEasingFunction {
      .Parameters = {.Value = {
                       specified::CubicBezierEasingParameters::Coordinate {krys::move(*x1), krys::move(*y1)},
                       specified::CubicBezierEasingParameters::Coordinate {krys::move(*x2), krys::move(*y2)},
                     }}}};
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::EasingFunction>
    Parse<specified::EasingFunction>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                 const NumberParsingOptions &) noexcept
  {
    switch (tokens.Peek().KeywordId())
    {
      case KeywordId::Linear:
      {
        tokens.DiscardIncludingWhitespace();
        return specified::EasingFunction {keywords::Linear {}};
      }
      case KeywordId::Ease:
      {
        tokens.DiscardIncludingWhitespace();
        return specified::EasingFunction {keywords::Ease {}};
      }
      case KeywordId::EaseIn:
      {
        tokens.DiscardIncludingWhitespace();
        return specified::EasingFunction {keywords::EaseIn {}};
      }
      case KeywordId::EaseOut:
      {
        tokens.DiscardIncludingWhitespace();
        return specified::EasingFunction {keywords::EaseOut {}};
      }
      case KeywordId::EaseInOut:
      {
        tokens.DiscardIncludingWhitespace();
        return specified::EasingFunction {keywords::EaseInOut {}};
      }
      case KeywordId::StepStart:
      {
        tokens.DiscardIncludingWhitespace();
        return specified::EasingFunction {specified::StepsEasingFunction {
          .Parameters = {specified::StepsEasingParameters::Start {specified::Integer<Positive> {1}}}}};
      }
      case KeywordId::StepEnd:
      {
        tokens.DiscardIncludingWhitespace();
        return specified::EasingFunction {specified::StepsEasingFunction {
          .Parameters = {specified::StepsEasingParameters::End {specified::Integer<Positive> {1}}}}};
      }
      default:
      {
        break;
      }
    }

    switch (tokens.Peek().FunctionId())
    {
      case KeywordId::Linear:
      {
        return parse_property::ConsumeLinearEasingFunction(tokens, state);
      }
      case KeywordId::CubicBezier:
      {
        return parse_property::ConsumeCubicBezierEasingFunction(tokens, state);
      }
      case KeywordId::Steps:
      {
        return parse_property::ConsumeStepsEasingFunction(tokens, state);
      }
      default:
      {
        break;
      }
    }

    return {};
  }
}
