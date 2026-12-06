/*
 * Copyright (C) 2016-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Modules/FilterEffects/FilterEffectsParsing.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Color/ColorParsing.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/FilterFunctionDescriptor.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Specified/Filter.hpp"
#include "Krystal.Web/Css/Modules/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AngleDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Url.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/FilterValue.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"

namespace krys::web::css::parse_property
{
  template <ValueId FilterFunction>
  KRYS_NODISCARD static decltype(auto)
    ConsumeNumberOrPercentFilterParameter(TokenRange &args, PropertyParserState &state) noexcept
  {
    if constexpr (FilterFunctionAllowsValuesGreaterThanOne<FilterFunction>())
    {
      return MetaConsumer<css::specified::Number<NonNegative>,
                          css::specified::Percentage<NonNegative>>::Consume(args, state, {});
    }
    else
    {
      return MetaConsumer<css::specified::Number<ClosedUnitRangeClampUpper>,
                          css::specified::Percentage<ClosedPercentageRangeClampUpper>>::Consume(args, state,
                                                                                                {});
    }
  }

  KRYS_NODISCARD static Maybe<css::specified::BlurFunction>
    ConsumeFilterBlur(TokenRange &range, PropertyParserState &state) noexcept
  {
    // blur() = blur( <length [0,∞]>? )
    // https://drafts.csswg.org/filter-effects-1/#funcdef-filter-blur

    auto args = ConsumeFunction(range);
    if (args.IsAtEnd())
    {
      return {css::specified::BlurFunction {.Parameters = {}}};
    }

    auto parsedValue = MetaConsumer<css::specified::Length<NonNegative>>::Consume(args, state);
    if (!parsedValue || !args.IsAtEnd())
    {
      return {};
    }

    return css::specified::BlurFunction {
      .Parameters = {css::specified::Blur::Parameter {krys::move(*parsedValue)}}};
  }

  KRYS_NODISCARD static Maybe<css::specified::BrightnessFunction>
    ConsumeFilterBrightness(TokenRange &range, PropertyParserState &state) noexcept
  {
    // brightness() = brightness( [ <number [0,∞]> | <percentage [0,∞]> ]? )
    // https://drafts.csswg.org/filter-effects-1/#funcdef-filter-brightness

    auto args = ConsumeFunction(range);
    if (args.IsAtEnd())
    {
      return css::specified::BrightnessFunction {.Parameters = {}};
    }

    auto parsedValue =
      ConsumeNumberOrPercentFilterParameter<css::specified::BrightnessFunction::Name>(args, state);
    if (!parsedValue || !args.IsAtEnd())
    {
      return {};
    }

    return css::specified::BrightnessFunction {
      .Parameters = {css::specified::Brightness::Parameter {krys::move(*parsedValue)}}};
  }

  KRYS_NODISCARD static Maybe<css::specified::ContrastFunction>
    ConsumeFilterContrast(TokenRange &range, PropertyParserState &state) noexcept
  {
    // contrast() = contrast( [ <number [0,∞]> | <percentage [0,∞]> ]? )
    // https://drafts.csswg.org/filter-effects-1/#funcdef-filter-contrast

    auto args = ConsumeFunction(range);
    if (args.IsAtEnd())
    {
      return css::specified::ContrastFunction {.Parameters = {}};
    }

    auto parsedValue =
      ConsumeNumberOrPercentFilterParameter<css::specified::ContrastFunction::Name>(args, state);
    if (!parsedValue || !args.IsAtEnd())
    {
      return {};
    }

    return css::specified::ContrastFunction {
      .Parameters = {css::specified::Contrast::Parameter {krys::move(*parsedValue)}}};
  }

  KRYS_NODISCARD static Maybe<css::specified::DropShadowFunction>
    ConsumeFilterDropShadow(TokenRange &range, PropertyParserState &state) noexcept
  {
    // drop-shadow() = drop-shadow( [ <color>? && [<length>{2} <length [0,∞]>?] ] )
    // https://drafts.csswg.org/filter-effects-1/#funcdef-filter-drop-shadow

    auto args = ConsumeFunction(range);

    Maybe<css::specified::Color> color;
    Maybe<css::specified::Length<AllUnzoomed>> x;
    Maybe<css::specified::Length<AllUnzoomed>> y;
    Maybe<css::specified::Length<NonNegativeUnzoomed>> stdDeviation;

    auto ConsumeOptionalColor = [&] -> bool
    {
      if (color)
      {
        return false;
      }

      auto maybeColor = ConsumeUnresolvedColor(args, state);
      if (!maybeColor)
      {
        return false;
      }

      color = krys::move(*maybeColor);
      return true;
    };

    auto ConsumeLengths = [&] -> bool
    {
      if (x)
      {
        return false;
      }

      x = MetaConsumer<css::specified::Length<AllUnzoomed>>::Consume(args, state);
      if (!x)
      {
        return false;
      }

      y = MetaConsumer<css::specified::Length<AllUnzoomed>>::Consume(args, state);
      if (!y)
      {
        return false;
      }

      stdDeviation = MetaConsumer<css::specified::Length<NonNegativeUnzoomed>>::Consume(args, state);
      return true;
    };

    while (!args.IsAtEnd())
    {
      if (ConsumeOptionalColor() || ConsumeLengths())
      {
        continue;
      }

      break;
    }

    if (!y || !args.IsAtEnd())
    {
      return {};
    }

    return css::specified::DropShadowFunction {.Parameters = {.Color = krys::move(color),
                                                              .Location = {krys::move(*x), krys::move(*y)},
                                                              .StdDeviation = krys::move(stdDeviation)}};
  }

  KRYS_NODISCARD static Maybe<css::specified::GrayscaleFunction>
    ConsumeFilterGrayscale(TokenRange &range, PropertyParserState &state) noexcept
  {
    // grayscale() = grayscale( [ <number [0,1(clamp upper)] > | <percentage [0,100(clamp upper)]> ]? )
    // https://drafts.csswg.org/filter-effects-1/#funcdef-filter-grayscale

    auto args = ConsumeFunction(range);
    if (args.IsAtEnd())
    {
      return css::specified::GrayscaleFunction {.Parameters = {}};
    }

    auto parsedValue =
      ConsumeNumberOrPercentFilterParameter<css::specified::GrayscaleFunction::Name>(args, state);
    if (!parsedValue || !args.IsAtEnd())
    {
      return {};
    }

    return css::specified::GrayscaleFunction {
      .Parameters = {css::specified::Grayscale::Parameter {krys::move(*parsedValue)}}};
  }

  KRYS_NODISCARD static Maybe<css::specified::HueRotateFunction>
    ConsumeFilterHueRotate(TokenRange &range, PropertyParserState &state) noexcept
  {
    // hue-rotate() = hue-rotate( [ <angle> | <zero> ]? )
    // https://drafts.csswg.org/filter-effects-1/#funcdef-filter-hue-rotate

    auto args = ConsumeFunction(range);
    if (args.IsAtEnd())
    {
      return css::specified::HueRotateFunction {.Parameters = {}};
    }

    auto parsedValue = MetaConsumer<css::specified::Angle<>>::Consume(
      args, state, {.UnitlessZeroAngle = AllowUnitlessZero::Yes});
    if (!parsedValue || !args.IsAtEnd())
    {
      return {};
    }

    return css::specified::HueRotateFunction {
      .Parameters = {css::specified::HueRotate::Parameter {krys::move(*parsedValue)}}};
  }

  KRYS_NODISCARD static Maybe<css::specified::InvertFunction>
    ConsumeFilterInvert(TokenRange &range, PropertyParserState &state) noexcept
  {
    // invert() = invert( [ <number [0,1(clamp upper)] > | <percentage [0,100(clamp upper)]> ]? )
    // https://drafts.csswg.org/filter-effects-1/#funcdef-filter-invert

    auto args = ConsumeFunction(range);
    if (args.IsAtEnd())
    {
      return css::specified::InvertFunction {.Parameters = {}};
    }

    auto parsedValue =
      ConsumeNumberOrPercentFilterParameter<css::specified::InvertFunction::Name>(args, state);
    if (!parsedValue || !args.IsAtEnd())
    {
      return {};
    }

    return css::specified::InvertFunction {
      .Parameters = {css::specified::Invert::Parameter {krys::move(*parsedValue)}}};
  }

  KRYS_NODISCARD static Maybe<css::specified::OpacityFunction>
    ConsumeFilterOpacity(TokenRange &range, PropertyParserState &state) noexcept
  {
    // opacity() = opacity( [ <number [0,1(clamp upper)] > | <percentage [0,100(clamp upper)]> ]? )
    // https://drafts.csswg.org/filter-effects-1/#funcdef-filter-opacity

    auto args = ConsumeFunction(range);
    if (args.IsAtEnd())
    {
      return css::specified::OpacityFunction {.Parameters = {}};
    }

    auto parsedValue =
      ConsumeNumberOrPercentFilterParameter<css::specified::OpacityFunction::Name>(args, state);
    if (!parsedValue || !args.IsAtEnd())
    {
      return {};
    }

    return css::specified::OpacityFunction {
      .Parameters = {css::specified::Opacity::Parameter {krys::move(*parsedValue)}}};
  }

  KRYS_NODISCARD static Maybe<css::specified::SaturateFunction>
    ConsumeFilterSaturate(TokenRange &range, PropertyParserState &state) noexcept
  {
    // saturate() = saturate( [ <number [0,∞]> | <percentage [0,∞]> ]? )
    // https://drafts.csswg.org/filter-effects-1/#funcdef-filter-saturate

    auto args = ConsumeFunction(range);
    if (args.IsAtEnd())
    {
      return css::specified::SaturateFunction {.Parameters = {}};
    }

    auto parsedValue =
      ConsumeNumberOrPercentFilterParameter<css::specified::SaturateFunction::Name>(args, state);
    if (!parsedValue || !args.IsAtEnd())
    {
      return {};
    }

    return css::specified::SaturateFunction {
      .Parameters = {css::specified::Saturate::Parameter {krys::move(*parsedValue)}}};
  }

  KRYS_NODISCARD static Maybe<css::specified::SepiaFunction>
    ConsumeFilterSepia(TokenRange &range, PropertyParserState &state) noexcept
  {
    // sepia() = sepia( [ <number [0,1(clamp upper)] > | <percentage [0,100(clamp upper)]> ]? )
    // https://drafts.csswg.org/filter-effects-1/#funcdef-filter-sepia

    auto args = ConsumeFunction(range);
    if (args.IsAtEnd())
    {
      return css::specified::SepiaFunction {.Parameters = {}};
    }

    auto parsedValue =
      ConsumeNumberOrPercentFilterParameter<css::specified::SepiaFunction::Name>(args, state);
    if (!parsedValue || !args.IsAtEnd())
    {
      return {};
    }

    return css::specified::SepiaFunction {
      .Parameters = {css::specified::Sepia::Parameter {krys::move(*parsedValue)}}};
  }

  KRYS_NODISCARD static Maybe<css::specified::FilterValueList>
    ConsumeUnresolvedFilterValueList(TokenRange &range, PropertyParserState &state) noexcept
  {
    // <filter-value-list> = [ <filter-function> | <url> ]+
    // <filter-function> = <blur()> | <brightness()> | <contrast()> | <drop-shadow()> | <grayscale()> |
    // <hue-rotate()> | <invert()> | <opacity()> | <sepia()> | <saturate()>
    // https://drafts.csswg.org/filter-effects-1/#typedef-filter-value-list

    auto rangeCopy = range;

    css::specified::FilterValueList list;

    auto AppendOnSuccess = [&](auto &&value) -> bool
    {
      if (!value)
      {
        return false;
      }

      list.Value.push_back(krys::move(*value));
      return true;
    };

    do
    {
      if (auto url = ConsumeUrlRaw(rangeCopy, state, {}))
      {
        list.Value.push_back(css::specified::FilterReference {krys::move(*url)});
        continue;
      }

      switch (rangeCopy.Peek().FunctionId())
      {
        case ValueId::Blur:
        {
          if (!AppendOnSuccess(ConsumeFilterBlur(rangeCopy, state)))
          {
            return {};
          }

          break;
        }
        case ValueId::Brightness:
        {
          if (!AppendOnSuccess(ConsumeFilterBrightness(rangeCopy, state)))
          {
            return {};
          }

          break;
        }
        case ValueId::Contrast:
        {
          if (!AppendOnSuccess(ConsumeFilterContrast(rangeCopy, state)))
          {
            return {};
          }

          break;
        }
        case ValueId::DropShadow:
        {
          if (!AppendOnSuccess(ConsumeFilterDropShadow(rangeCopy, state)))
          {
            return {};
          }

          break;
        }
        case ValueId::Grayscale:
        {
          if (!AppendOnSuccess(ConsumeFilterGrayscale(rangeCopy, state)))
          {
            return {};
          }

          break;
        }
        case ValueId::HueRotate:
        {
          if (!AppendOnSuccess(ConsumeFilterHueRotate(rangeCopy, state)))
          {
            return {};
          }

          break;
        }
        case ValueId::Invert:
        {
          if (!AppendOnSuccess(ConsumeFilterInvert(rangeCopy, state)))
          {
            return {};
          }

          break;
        }
        case ValueId::Opacity:
        {
          if (!AppendOnSuccess(ConsumeFilterOpacity(rangeCopy, state)))
          {
            return {};
          }

          break;
        }
        case ValueId::Saturate:
        {
          if (!AppendOnSuccess(ConsumeFilterSaturate(rangeCopy, state)))
          {
            return {};
          }

          break;
        }
        case ValueId::Sepia:
        {
          if (!AppendOnSuccess(ConsumeFilterSepia(rangeCopy, state)))
          {
            return {};
          }

          break;
        }
        default:
        {
          return {};
        }
      }
    } while (!rangeCopy.IsAtEnd());

    range = rangeCopy;

    return {krys::move(list)};
  }

  Maybe<css::specified::Filter> ConsumeUnresolvedFilter(TokenRange &tokens,
                                                        PropertyParserState &state) noexcept
  {
    if (tokens.Peek().ValueId() == ValueId::None)
    {
      tokens.Discard();
      tokens.DiscardWhitespace();
      return css::specified::Filter {keywords::None {}};
    }

    if (auto filterValueList = ConsumeUnresolvedFilterValueList(tokens, state))
    {
      return css::specified::Filter {krys::move(*filterValueList)};
    }

    return {};
  }

  RefPtr<Value> ConsumeFilter(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    if (auto property = ConsumeUnresolvedFilter(tokens, state))
    {
      return FilterValue::Create({krys::move(*property)});
    }

    return nullptr;
  }

  // MARK: <'filter'> parsing (raw)

  Maybe<css::computed::Filter> ParseFilterValueListOrNoneRaw(const CSSOMString &string,
                                                             const ParserContext &context,
                                                             const Document &document,
                                                             RenderStyle &style) noexcept
  {
    InputStream inputStream {string};
    Tokenizer tokenizer(inputStream);
    std::ignore = tokenizer.PumpTokenizer();
    auto range = tokenizer.Tokens();

    // Handle leading whitespace.
    range.DiscardWhitespace();

    auto state = PropertyParserState {.Context = context};
    auto filter = ConsumeUnresolvedFilter(range, state);
    if (!filter)
    {
      return {};
    }

    // Handle trailing whitespace.
    range.DiscardWhitespace();

    if (!range.IsAtEnd())
    {
      return {};
    }

    // A builder state can't live on the stack.
    auto builderState =
      CreateUnique<style::BuilderState>(style, style::BuilderContext {.Document = ShareRefPtr(&document)});
    return style::ConvertToStyle(*filter, *builderState);
  }
}
