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

namespace krys::web::css::traits
{
  Maybe<specified::StepsEasingParameters>
    Parse<specified::StepsEasingParameters>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                        const NumberParsingOptions &options) noexcept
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

    auto args = tokens;
    // Stash args so we can re-parse if we get `jump-none`.
    auto stashedArgs = args;

    auto steps = css::Parse<specified::Integer<Positive>>(args, state, options);
    if (!steps)
    {
      return null;
    }

    Maybe<specified::StepsEasingParameters> parameters;

    if (parse_property::ConsumeComma(args))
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
            css::Parse<specified::Integer<NumericRange {2, NumericRange::Inf}>>(stashedArgs, state, options);
          if (!stepsJumpNone)
          {
            return null;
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
          return null;
        }
      }
    }
    else
    {
      parameters = {specified::StepsEasingParameters::End {krys::move(*steps)}};
    }

    tokens = args;
    return parameters;
  }

  Maybe<specified::LinearEasingParameters>
    Parse<specified::LinearEasingParameters>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                         const NumberParsingOptions &options) noexcept
  {
    auto stops = css::Parse<decltype(specified::LinearEasingParameters::Stops)>(tokens, state, options);
    if (!stops || stops->size() < 2uz)
    {
      return null;
    }
    return specified::LinearEasingParameters {krys::move(*stops)};
  }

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
        return specified::EasingFunction {specified::StepsEasingFunction {{specified::StepsEasingParameters {
          specified::StepsEasingParameters::Start {specified::Integer<Positive> {1}}}}}};
      }
      case KeywordId::StepEnd:
      {
        tokens.DiscardIncludingWhitespace();
        return specified::EasingFunction {specified::StepsEasingFunction {{specified::StepsEasingParameters {
          specified::StepsEasingParameters::End {specified::Integer<Positive> {1}}}}}};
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
        auto function = css::Parse<specified::LinearEasingFunction>(tokens, state);
        return function ? Maybe<specified::EasingFunction> {krys::move(*function)} : null;
      }
      case KeywordId::CubicBezier:
      {
        auto function = css::Parse<specified::CubicBezierEasingFunction>(tokens, state);
        return function ? Maybe<specified::EasingFunction> {krys::move(*function)} : null;
      }
      case KeywordId::Steps:
      {
        auto function = css::Parse<specified::StepsEasingFunction>(tokens, state);
        return function ? Maybe<specified::EasingFunction> {krys::move(*function)} : null;
      }
      default:
      {
        break;
      }
    }

    return {};
  }
}
