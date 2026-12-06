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

#include "Krystal.Web/Css/Modules/Easing/EasingParsing.hpp"
#include "Krystal.Web/Css/Modules/Easing/Computed/EasingFunction.hpp"
#include "Krystal.Web/Css/Modules/Easing/Specified/EasingFunction.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/IntegerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/EasingFunctionValue.hpp"

namespace krys::web::css::parse_property
{
  // MARK: - <steps()>

  KRYS_NODISCARD static Maybe<css::specified::EasingFunction>
    ConsumeUnresolvedStepsEasingFunction(TokenRange &tokens, PropertyParserState &state) noexcept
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

    krys_debug_assert(tokens.Peek().FunctionId() == ValueId::Steps);
    auto rangeCopy = tokens;
    auto args = ConsumeFunction(rangeCopy);

    // Stash args so we can re-parse if we get `jump-none`.
    auto stashedArgs = args;

    auto steps = MetaConsumer<css::specified::Integer<Range {1, Range::Inf}>>::Consume(args, state);
    if (!steps)
    {
      return {};
    }

    Maybe<css::specified::StepsEasingParameters> parameters;

    if (ConsumeComma(args))
    {
      switch (args.ConsumeIncludingWhitespace().ValueId())
      {
        case ValueId::JumpStart:
        {
          parameters = {css::specified::StepsEasingParameters::JumpStart {krys::move(*steps)}};
          break;
        }
        case ValueId::JumpEnd:
        {
          parameters = {css::specified::StepsEasingParameters::JumpEnd {krys::move(*steps)}};
          break;
        }
        case ValueId::JumpNone:
        {
          // "The first parameter specifies the number of intervals in the function. It must be a
          //  positive integer greater than 0 unless the second parameter is jump-none in which
          //  case it must be a positive integer greater than 1."

          // Re-parse `steps` to account for different type requirement.
          auto stepsJumpNone =
            MetaConsumer<css::specified::Integer<Range {2, Range::Inf}>>::Consume(stashedArgs, state);
          if (!stepsJumpNone)
          {
            return {};
          }

          parameters = {css::specified::StepsEasingParameters::JumpNone {krys::move(*stepsJumpNone)}};
          break;
        }

        case ValueId::JumpBoth:
        {
          parameters = {css::specified::StepsEasingParameters::JumpBoth {krys::move(*steps)}};
          break;
        }
        case ValueId::Start:
        {
          parameters = {css::specified::StepsEasingParameters::Start {krys::move(*steps)}};
          break;
        }
        case ValueId::End:
        {
          parameters = {css::specified::StepsEasingParameters::End {krys::move(*steps)}};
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
      parameters = {css::specified::StepsEasingParameters::End {krys::move(*steps)}};
    }

    if (!args.IsAtEnd())
    {
      return {};
    }

    tokens = rangeCopy;

    return css::specified::EasingFunction {
      css::specified::StepsEasingFunction {.Parameters = krys::move(*parameters)}};
  }

  // MARK: - <linear()>

  KRYS_NODISCARD static Maybe<css::specified::LinearEasingParameters::Stop::Length>
    ConsumeUnresolvedLinearEasingFunctionStopLength(TokenRange &args, PropertyParserState &state) noexcept
  {
    // <linear-easing-function-stop-length> = <percentage>{0,2}

    auto input = MetaConsumer<css::specified::Percentage<>>::Consume(args, state);
    if (!input)
    {
      return {};
    }

    auto extra = MetaConsumer<css::specified::Percentage<>>::Consume(args, state);

    return css::specified::LinearEasingParameters::Stop::Length {.Input = krys::move(*input),
                                                                 .Extra = krys::move(extra)};
  }

  KRYS_NODISCARD static Maybe<css::specified::LinearEasingParameters::Stop>
    ConsumeUnresolvedLinearEasingFunctionStop(TokenRange &args, PropertyParserState &state) noexcept
  {
    // <linear-easing-function-stop> = <number> && <percentage>{0,2}

    auto output = MetaConsumer<css::specified::Number<>>::Consume(args, state);
    if (!output)
    {
      return {};
    }

    auto input = ConsumeUnresolvedLinearEasingFunctionStopLength(args, state);
    return css::specified::LinearEasingParameters::Stop {.Output = krys::move(*output),
                                                         .Input = krys::move(input)};
  }

  KRYS_NODISCARD static Maybe<css::specified::EasingFunction>
    ConsumeUnresolvedLinearEasingFunction(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <linear()> = linear( [ <number> && <percentage>{0,2} ]# )
    // https://drafts.csswg.org/css-easing-2/#funcdef-linear

    krys_debug_assert(tokens.Peek().FunctionId() == ValueId::Linear);
    auto rangeCopy = tokens;
    auto args = ConsumeFunction(rangeCopy);

    SmallList<css::specified::LinearEasingParameters::Stop> stops;

    while (true)
    {
      auto stop = ConsumeUnresolvedLinearEasingFunctionStop(args, state);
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

    return css::specified::EasingFunction {
      css::specified::LinearEasingFunction {.Parameters = {.Stops = {krys::move(stops)}}}};
  }

  // MARK: - <cubic-bezier()>

  KRYS_NODISCARD static Maybe<css::specified::EasingFunction>
    ConsumeUnresolvedCubicBezierEasingFunction(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <cubic-bezier()> = cubic-bezier( [ <number [0,1]>, <number> ]#{2} )
    // https://drafts.csswg.org/css-easing-2/#funcdef-cubic-bezier

    krys_debug_assert(tokens.Peek().FunctionId() == ValueId::CubicBezier);
    auto rangeCopy = tokens;
    auto args = ConsumeFunction(rangeCopy);

    auto x1 = MetaConsumer<css::specified::Number<ClosedUnitRange>>::Consume(args, state);
    if (!x1)
    {
      return {};
    }

    if (!ConsumeComma(args))
    {
      return {};
    }

    auto y1 = MetaConsumer<css::specified::Number<>>::Consume(args, state);
    if (!y1)
    {
      return {};
    }

    if (!ConsumeComma(args))
    {
      return {};
    }

    auto x2 = MetaConsumer<css::specified::Number<ClosedUnitRange>>::Consume(args, state);
    if (!x2)
    {
      return {};
    }

    if (!ConsumeComma(args))
    {
      return {};
    }

    auto y2 = MetaConsumer<css::specified::Number<>>::Consume(args, state);
    if (!y2)
    {
      return {};
    }

    if (!args.IsAtEnd())
    {
      return {};
    }

    tokens = rangeCopy;

    return css::specified::EasingFunction {css::specified::CubicBezierEasingFunction {
      .Parameters = {
        .Value = {
          css::specified::CubicBezierEasingParameters::Coordinate {krys::move(*x1), krys::move(*y1)},
          css::specified::CubicBezierEasingParameters::Coordinate {krys::move(*x2), krys::move(*y2)},
        }}}};
  }

  // MARK: - <spring()>

  KRYS_NODISCARD static Maybe<css::specified::EasingFunction>
    ConsumeUnresolvedSpringEasingFunction(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <spring()> = spring( <number [>0,∞]> <number [>0,∞]> <number [0,∞]> <number> )
    // Non-standard

    krys_debug_assert(tokens.Peek().FunctionId() == ValueId::Spring);

    if (!state.Context.springTimingFunctionEnabled)
    {
      return {};
    }

    auto rangeCopy = tokens;
    auto args = ConsumeFunction(rangeCopy);

    auto mass =
      MetaConsumer<css::specified::Number<css::specified::SpringEasingParameters::Positive>>::Consume(args,
                                                                                                      state);
    if (!mass)
    {
      return {};
    }

    auto stiffness =
      MetaConsumer<css::specified::Number<css::specified::SpringEasingParameters::Positive>>::Consume(args,
                                                                                                      state);
    if (!stiffness)
    {
      return {};
    }

    auto damping = MetaConsumer<css::specified::Number<NonNegative>>::Consume(args, state);
    if (!damping)
    {
      return {};
    }

    auto initialVelocity = MetaConsumer<css::specified::Number<>>::Consume(args, state);
    if (!initialVelocity)
    {
      return {};
    }

    if (!args.IsAtEnd())
    {
      return {};
    }

    tokens = rangeCopy;

    return css::specified::EasingFunction {
      css::specified::SpringEasingFunction {.Parameters = {
                                              .Mass = krys::move(*mass),
                                              .Stiffness = krys::move(*stiffness),
                                              .Damping = krys::move(*damping),
                                              .InitialVelocity = krys::move(*initialVelocity),
                                            }}};
  }

  // MARK: - <easing-function>

  Maybe<css::specified::EasingFunction> ConsumeUnresolvedEasingFunction(TokenRange &tokens,
                                                                        PropertyParserState &state) noexcept
  {
    // <easing-function> = linear | ease | ease-in | ease-out | ease-in-out | step-start | step-end |
    // <linear()> | <cubic-bezier()> | <steps()> NOTE: also includes non-standard <spring()>.
    // https://drafts.csswg.org/css-easing/#typedef-easing-function

    switch (tokens.Peek().ValueId())
    {
      case ValueId::Linear:
      {
        tokens.Discard();
        tokens.DiscardWhitespace();
        return css::specified::EasingFunction {keywords::Linear {}};
      }
      case ValueId::Ease:
      {
        tokens.Discard();
        tokens.DiscardWhitespace();
        return css::specified::EasingFunction {keywords::Ease {}};
      }
      case ValueId::EaseIn:
      {
        tokens.Discard();
        tokens.DiscardWhitespace();
        return css::specified::EasingFunction {keywords::EaseIn {}};
      }
      case ValueId::EaseOut:
      {
        tokens.Discard();
        tokens.DiscardWhitespace();
        return css::specified::EasingFunction {keywords::EaseOut {}};
      }
      case ValueId::EaseInOut:
      {
        tokens.Discard();
        tokens.DiscardWhitespace();
        return css::specified::EasingFunction {keywords::EaseInOut {}};
      }
      case ValueId::StepStart:
      {
        tokens.Discard();
        tokens.DiscardWhitespace();
        return css::specified::EasingFunction {
          css::specified::StepsEasingFunction {.Parameters = {css::specified::StepsEasingParameters::Start {
                                                 css::specified::Integer<Range {1, Range::Inf}> {1}}}}};
      }
      case ValueId::StepEnd:
      {
        tokens.Discard();
        tokens.DiscardWhitespace();
        return css::specified::EasingFunction {
          css::specified::StepsEasingFunction {.Parameters = {css::specified::StepsEasingParameters::End {
                                                 css::specified::Integer<Range {1, Range::Inf}> {1}}}}};
      }
      default:
      {
        break;
      }
    }

    switch (tokens.Peek().FunctionId())
    {
      case ValueId::Linear:
      {
        return ConsumeUnresolvedLinearEasingFunction(tokens, state);
      }
      case ValueId::CubicBezier:
      {
        return ConsumeUnresolvedCubicBezierEasingFunction(tokens, state);
      }
      case ValueId::Steps:
      {
        return ConsumeUnresolvedStepsEasingFunction(tokens, state);
      }
      case ValueId::Spring:
      {
        return ConsumeUnresolvedSpringEasingFunction(tokens, state);
      }
      default:
      {
        break;
      }
    }

    return {};
  }

  RefPtr<Value> ConsumeEasingFunction(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // Avoid allocation of a EasingFunctionValue when the result is a just a value ID.
    switch (tokens.Peek().ValueId())
    {
      case ValueId::Linear:
      case ValueId::Ease:
      case ValueId::EaseIn:
      case ValueId::EaseOut:
      case ValueId::EaseInOut:
      {
        return ConsumeIdent(tokens);
      }
      default:
      {
        break;
      }
    }

    if (auto value = ConsumeUnresolvedEasingFunction(tokens, state))
    {
      return EasingFunctionValue::Create(krys::move(*value));
    }

    return {};
  }

  Maybe<TimingFunction> ParseEasingFunctionDeprecated(const CSSOMString &string,
                                                      const ParserContext &context) noexcept
  {
    InputStream inputStream {string};
    Tokenizer tokenizer(inputStream);
    std::ignore = tokenizer.PumpTokenizer();
    auto range = tokenizer.Tokens();

    // Handle leading whitespace.
    range.DiscardWhitespace();

    auto state = PropertyParserState {.Context = context};
    auto result = ConsumeUnresolvedEasingFunction(range, state);
    if (!result)
    {
      return null;
    }

    // Handle trailing whitespace.
    range.DiscardWhitespace();

    if (!range.IsAtEnd())
    {
      return null;
    }

    return style::CreateTimingFunctionDeprecated(*result);
  }
}
