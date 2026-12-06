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

#include "Krystal.Web/Css/Modules/Grid/GridParsing.hpp"
#include "Krystal.Text/Encodings/Decode.hpp"
#include "Krystal.Text/Encodings/Encode.hpp"
#include "Krystal.Text/Encodings/UTF.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/ParserIdioms.hpp"
#include "Krystal.Web/Css/Modules/Grid/Computed/GridPosition.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridAutoFlow.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridNamedAreaMap.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridTemplateAreas.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AnyOrder.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/IntegerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Values/FunctionValue.hpp"
#include "Krystal.Web/Css/Values/GridAutoRepeatValue.hpp"
#include "Krystal.Web/Css/Values/GridIntegerRepeatValue.hpp"
#include "Krystal.Web/Css/Values/GridLineNamesValue.hpp"
#include "Krystal.Web/Css/Values/GridLineValue.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/SubgridValue.hpp"

namespace krys::web::css::parse_property
{
  KRYS_NODISCARD bool IsGridBreadthIdent(ValueId id) noexcept
  {
    return IdentMatches<ValueId::MinContent, ValueId::MaxContent, ValueId::Auto>(id);
  }

  KRYS_NODISCARD static RefPtr<PrimitiveValue> ConsumeCustomIdentForGridLine(TokenRange &tokens) noexcept
  {
    if (tokens.Peek().ValueId() == ValueId::Auto || tokens.Peek().ValueId() == ValueId::Span)
    {
      return nullptr;
    }

    return ConsumeCustomIdent(tokens);
  }

  Maybe<css::specified::GridNamedAreaMapRow>
    ConsumeUnresolvedGridTemplateAreasRow(TokenRange &tokens, PropertyParserState &) noexcept
  {
    // Utilize the NRVO by having all paths return this one `row` instance to avoid unnecessary copies.
    Maybe<css::specified::GridNamedAreaMapRow> row;

    if (tokens.Peek().Type() != TokenType::String)
    {
      return row;
    }

    auto rowText = tokens.ConsumeIncludingWhitespace().IdentCodePoints();
    if (std::ranges::all_of(rowText, IsCSSSpace<char8_t>))
    {
      return row;
    }

    auto decodeResult = krys::text::Decode<krys::text::UTF8>(rowText);
    krys_debug_assert(decodeResult.Error == krys::text::DecodeError::None);
    auto &rowString = decodeResult.Output;

    // Once initial checks are completed, the value can be `emplaced` into the `Maybe` to initialize
    // it in-place.
    row.emplace();

    CSSOMString areaName;
    for (auto character : rowString)
    {
      if (IsCSSSpace(character))
      {
        if (!areaName.empty())
        {
          row->push_back(areaName);
          areaName.clear();
        }
        continue;
      }
      if (character == '.')
      {
        if (areaName == u8".")
        {
          continue;
        }

        if (!areaName.empty())
        {
          row->push_back(areaName);
          areaName.clear();
        }
      }
      else
      {
        if (!IsNameCodePoint(character))
        {
          // In this error case, we simply destroy the row in-place, and return it its now `std::nullopt`
          // state.
          row = {};
          return row;
        }
        if (areaName == u8".")
        {
          row->push_back(u8".");
          areaName.clear();
        }
      }

      auto encodeResult = krys::text::Encode<krys::text::UTF8>(Span<const char32>(&character, 1));
      krys_debug_assert(encodeResult.Error == krys::text::EncodeError::None);
      areaName.append_range(encodeResult.Output);
    }

    if (!areaName.empty())
    {
      row->push_back(areaName);
    }

    return row;
  }

  RefPtr<Value> ConsumeGridLine(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <grid-line> = auto
    //             | <custom-ident>
    //             | [ [ <integer [-∞,-1]> | <integer [1,∞]> ] && <custom-ident>? ]
    //             | [ span && [ <integer [1,∞]> || <custom-ident> ] ]
    //
    // https://drafts.csswg.org/css-grid/#typedef-grid-row-start-grid-line

    if (tokens.Peek().ValueId() == ValueId::Auto)
    {
      return ConsumeIdent(tokens);
    }

    RefPtr<PrimitiveValue> spanValue;
    RefPtr<PrimitiveValue> gridLineName;
    RefPtr<PrimitiveValue> numericValue =
      PrimitiveValueResolver<css::specified::Integer<>>::ConsumeAndResolve(tokens, state);

    if (numericValue)
    {
      gridLineName = ConsumeCustomIdentForGridLine(tokens);
      spanValue = ConsumeIdent<ValueId::Span>(tokens);
    }
    else
    {
      spanValue = ConsumeIdent<ValueId::Span>(tokens);
      if (spanValue)
      {
        numericValue = PrimitiveValueResolver<css::specified::Integer<>>::ConsumeAndResolve(tokens, state);
        gridLineName = ConsumeCustomIdentForGridLine(tokens);
        if (!numericValue)
        {
          numericValue = PrimitiveValueResolver<css::specified::Integer<>>::ConsumeAndResolve(tokens, state);
        }
      }
      else
      {
        gridLineName = ConsumeCustomIdentForGridLine(tokens);
        if (gridLineName)
        {
          numericValue = PrimitiveValueResolver<css::specified::Integer<>>::ConsumeAndResolve(tokens, state);
          spanValue = ConsumeIdent<ValueId::Span>(tokens);
          if (!spanValue && !numericValue)
          {
            return gridLineName;
          }
        }
        else
        {
          return nullptr;
        }
      }
    }

    if (spanValue && !numericValue && !gridLineName)
    {
      return nullptr; // "span" keyword alone is invalid.
    }
    if (spanValue && numericValue && numericValue->IsNegative().value_or(false))
    {
      return nullptr; // Negative numbers are not allowed for span.
    }
    if (numericValue && numericValue->IsZero().value_or(false))
    {
      return nullptr; // An <integer> value of zero makes the declaration invalid.
    }

    return GridLineValue::Create(krys::move(spanValue), krys::move(numericValue), krys::move(gridLineName));
  }

  KRYS_NODISCARD static bool IsGridTrackFixedSized(const PrimitiveValue &primitiveValue) noexcept
  {
    switch (primitiveValue.ValueId())
    {
      case ValueId::MinContent:
      case ValueId::MaxContent:
      case ValueId::Auto:
      {
        return false;
      }
      default:
      {
        return !primitiveValue.IsFlex();
      }
    }
  }

  KRYS_NODISCARD static bool IsGridTrackFixedSized(const Value &value) noexcept
  {
    if (auto *primitiveValue = DynamicDowncast<PrimitiveValue>(value))
    {
      return IsGridTrackFixedSized(*primitiveValue);
    }

    auto &function = Downcast<FunctionValue>(value);
    if (function.Name() == ValueId::FitContent || function.size() < 2)
    {
      return false;
    }

    return IsGridTrackFixedSized(Downcast<PrimitiveValue>(function[0u]))
           || IsGridTrackFixedSized(Downcast<PrimitiveValue>(function[1u]));
  }

  KRYS_NODISCARD static RefPtr<PrimitiveValue> ConsumeGridBreadth(TokenRange &tokens,
                                                                  PropertyParserState &state) noexcept
  {
    // <track-breadth>       = <length-percentage [0,∞]> | <flex [0,∞]> | min-content | max-content | auto
    // https://drafts.csswg.org/css-grid/#typedef-track-breadth

    const Token &token = tokens.Peek();
    if (IsGridBreadthIdent(token.ValueId()))
    {
      return ConsumeIdent(tokens);
    }

    if (token.Type() == TokenType::Dimension && ParseUnitType(token.Unit()) == UnitType::fr)
    {
      auto numericValue = tokens.Peek().NumericValue();
      if (numericValue < 0)
      {
        return nullptr;
      }

      tokens.Discard();
      tokens.DiscardWhitespace();

      return PrimitiveValue::Create(numericValue, UnitType::fr);
    }

    return PrimitiveValueResolver<css::specified::LengthPercentage<NonNegative>>::ConsumeAndResolve(tokens,
                                                                                                    state);
  }

  KRYS_NODISCARD static RefPtr<Value> ConsumeFitContent(TokenRange &tokens,
                                                        PropertyParserState &state) noexcept
  {
    TokenRange rangeCopy = tokens;
    TokenRange args = ConsumeFunction(rangeCopy);

    auto length =
      PrimitiveValueResolver<css::specified::LengthPercentage<NonNegative>>::ConsumeAndResolve(args, state);
    if (!length || !args.IsAtEnd())
    {
      return nullptr;
    }

    tokens = rangeCopy;
    return FunctionValue::Create(ValueId::FitContent, krys::move(length));
  }

  RefPtr<Value> ConsumeGridTrackSize(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <track-size>          = <track-breadth> | minmax( <inflexible-breadth> , <track-breadth> ) |
    // fit-content( <length-percentage [0,∞]> ) <track-breadth>       = <length-percentage [0,∞]> | <flex
    // [0,∞]> | min-content | max-content | auto <inflexible-breadth>  = <length-percentage [0,∞]> |
    // min-content | max-content | auto
    //
    // https://drafts.csswg.org/css-grid/#typedef-track-size

    const Token &token = tokens.Peek();
    if (IdentMatches<ValueId::Auto>(token.ValueId()))
    {
      return ConsumeIdent(tokens);
    }

    if (token.FunctionId() == ValueId::Minmax)
    {
      TokenRange rangeCopy = tokens;
      TokenRange args = ConsumeFunction(rangeCopy);

      auto minTrackBreadth = ConsumeGridBreadth(args, state);
      if (!minTrackBreadth || minTrackBreadth->IsFlex() || !ConsumeComma(args))
      {
        return nullptr;
      }

      auto maxTrackBreadth = ConsumeGridBreadth(args, state);
      if (!maxTrackBreadth || !args.IsAtEnd())
      {
        return nullptr;
      }

      tokens = rangeCopy;

      return FunctionValue::Create(ValueId::Minmax, krys::move(minTrackBreadth), krys::move(maxTrackBreadth));
    }

    if (token.FunctionId() == ValueId::FitContent)
    {
      return ConsumeFitContent(tokens, state);
    }

    return ConsumeGridBreadth(tokens, state);
  }

  RefPtr<GridLineNamesValue> ConsumeGridLineNames(TokenRange &tokens, PropertyParserState &,
                                                  AllowEmpty allowEmpty) noexcept
  {
    TokenRange rangeCopy = tokens;
    if (rangeCopy.ConsumeIncludingWhitespace().Type() != TokenType::OpenSquare)
    {
      return nullptr;
    }

    SmallList<CSSOMString, 4> lineNames;
    while (auto lineName = ConsumeCustomIdentForGridLine(rangeCopy))
    {
      lineNames.push_back(lineName->StringValue());
    }

    if (rangeCopy.ConsumeIncludingWhitespace().Type() != TokenType::CloseSquare)
    {
      return nullptr;
    }

    tokens = rangeCopy;
    if (allowEmpty == AllowEmpty::No && lineNames.empty())
    {
      return nullptr;
    }

    return GridLineNamesValue::Create(lineNames);
  }

  KRYS_NODISCARD static bool ConsumeGridTrackRepeatFunction(TokenRange &tokens, PropertyParserState &state,
                                                            ValueListBuilder &list, bool &isAutoRepeat,
                                                            bool &allTracksAreFixedSized) noexcept
  {
    TokenRange args = ConsumeFunction(tokens);
    ValueListBuilder repeatedValues;

    RefPtr<PrimitiveValue> repetitions;
    auto autoRepeatType = ConsumeIdentRaw<ValueId::AutoFill, ValueId::AutoFit>(args);
    isAutoRepeat = autoRepeatType.has_value();
    if (!isAutoRepeat)
    {
      repetitions =
        PrimitiveValueResolver<css::specified::Integer<Range {1, Range::Inf}, uint32>>::ConsumeAndResolve(
          args, state);
      if (!repetitions)
      {
        return false;
      }
    }

    if (!ConsumeComma(args))
    {
      return false;
    }

    if (auto lineNames = ConsumeGridLineNames(args, state))
    {
      repeatedValues.push_back(lineNames);
    }

    size_t numberOfTracks = 0;
    while (!args.IsAtEnd())
    {
      auto trackSize = ConsumeGridTrackSize(args, state);
      if (!trackSize)
      {
        return false;
      }

      if (allTracksAreFixedSized)
      {
        allTracksAreFixedSized = IsGridTrackFixedSized(*trackSize);
      }

      repeatedValues.push_back(krys::move(trackSize));
      ++numberOfTracks;
      if (auto lineNames = ConsumeGridLineNames(args, state))
      {
        repeatedValues.push_back(krys::move(lineNames));
      }
    }
    // We should have found at least one <track-size> or else it is not a valid <track-list>.
    if (!numberOfTracks)
    {
      return false;
    }

    if (isAutoRepeat)
    {
      list.push_back(GridAutoRepeatValue::Create(*autoRepeatType, krys::move(repeatedValues)));
    }
    else
    {
      auto maxRepetitions = static_cast<int64>(css::computed::GridPosition::Max() / numberOfTracks);
      if (auto repetitionsInteger = repetitions->ResolveAsIntegerIfNotCalc();
          repetitionsInteger && repetitionsInteger > maxRepetitions)
      {
        repetitions = PrimitiveValue::CreateInteger(static_cast<double>(maxRepetitions));
      }

      list.push_back(GridIntegerRepeatValue::Create(krys::move(repetitions), krys::move(repeatedValues)));
    }

    return true;
  }

  KRYS_NODISCARD static bool ConsumeSubgridNameRepeatFunction(TokenRange &tokens, PropertyParserState &state,
                                                              ValueListBuilder &list,
                                                              bool &isAutoRepeat) noexcept
  {
    TokenRange args = ConsumeFunction(tokens);
    RefPtr<PrimitiveValue> repetitions;

    isAutoRepeat = ConsumeIdentRaw<ValueId::AutoFill>(args).has_value();
    if (!isAutoRepeat)
    {
      repetitions =
        PrimitiveValueResolver<css::specified::Integer<Range {1, Range::Inf}, uint32>>::ConsumeAndResolve(
          args, state);
      if (!repetitions)
      {
        return false;
      }
      if (auto repetitionsInteger = repetitions->ResolveAsIntegerIfNotCalc();
          repetitionsInteger && repetitionsInteger > css::computed::GridPosition::Max())
      {
        repetitions = PrimitiveValue::CreateInteger(css::computed::GridPosition::Max());
      }
    }

    if (!ConsumeComma(args))
    {
      return false;
    }

    ValueListBuilder repeatedValues;
    do
    {
      auto lineNames = ConsumeGridLineNames(args, state, AllowEmpty::Yes);
      if (!lineNames)
      {
        return false;
      }

      repeatedValues.push_back(krys::move(lineNames));
    } while (!args.IsAtEnd());

    if (isAutoRepeat)
    {
      list.push_back(GridAutoRepeatValue::Create(ValueId::AutoFill, krys::move(repeatedValues)));
    }
    else
    {
      list.push_back(GridIntegerRepeatValue::Create(krys::move(repetitions), krys::move(repeatedValues)));
    }

    return true;
  }

  RefPtr<Value> ConsumeGridTrackList(TokenRange &tokens, PropertyParserState &state,
                                     TrackListType trackListType) noexcept
  {
    bool seenAutoRepeat = false;
    if (trackListType == GridTemplate && tokens.Peek().ValueId() == ValueId::Subgrid)
    {
      DiscardIdent(tokens);
      ValueListBuilder values;
      while (!tokens.IsAtEnd() && tokens.Peek().Type() != TokenType::Delim)
      {
        if (tokens.Peek().FunctionId() == ValueId::Repeat)
        {
          bool isAutoRepeat;
          if (!ConsumeSubgridNameRepeatFunction(tokens, state, values, isAutoRepeat))
          {
            return nullptr;
          }

          if (isAutoRepeat && seenAutoRepeat)
          {
            return nullptr;
          }
          seenAutoRepeat = seenAutoRepeat || isAutoRepeat;
        }
        else if (auto value = ConsumeGridLineNames(tokens, state, AllowEmpty::Yes))
        {
          values.push_back(krys::move(value));
        }
        else
        {
          return nullptr;
        }
      }

      return SubgridValue::Create(krys::move(values));
    }

    bool allowGridLineNames = trackListType != GridAuto;
    if (!allowGridLineNames && tokens.Peek().Type() == TokenType::OpenSquare)
    {
      return nullptr;
    }

    ValueListBuilder values;
    bool allowRepeat = trackListType == GridTemplate;
    bool allTracksAreFixedSized = true;
    if (auto lineNames = ConsumeGridLineNames(tokens, state))
    {
      values.push_back(krys::move(lineNames));
    }
    do
    {
      bool isAutoRepeat;
      if (tokens.Peek().FunctionId() == ValueId::Repeat)
      {
        if (!allowRepeat)
        {
          return nullptr;
        }

        if (!ConsumeGridTrackRepeatFunction(tokens, state, values, isAutoRepeat, allTracksAreFixedSized))
        {
          return nullptr;
        }

        if (isAutoRepeat && seenAutoRepeat)
        {
          return nullptr;
        }

        seenAutoRepeat = seenAutoRepeat || isAutoRepeat;
      }
      else if (RefPtr<Value> value = ConsumeGridTrackSize(tokens, state))
      {
        if (allTracksAreFixedSized)
        {
          allTracksAreFixedSized = IsGridTrackFixedSized(*value);
        }

        values.push_back(krys::move(value));
      }
      else
      {
        return nullptr;
      }

      if (seenAutoRepeat && !allTracksAreFixedSized)
      {
        return nullptr;
      }

      if (!allowGridLineNames && tokens.Peek().Type() == TokenType::OpenSquare)
      {
        return nullptr;
      }

      if (auto lineNames = ConsumeGridLineNames(tokens, state))
      {
        values.push_back(krys::move(lineNames));
      }
    } while (!tokens.IsAtEnd() && tokens.Peek().Type() != TokenType::Delim);

    return ValueList::CreateSpaceSeparated(krys::move(values));
  }

  RefPtr<Value> ConsumeGridTemplatesRowsOrColumns(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // none | <track-list> | <auto-track-list> | subgrid <line-name-list>?
    // https://drafts.csswg.org/css-grid/#track-sizing

    if (tokens.Peek().ValueId() == ValueId::None)
    {
      return ConsumeIdent(tokens);
    }

    return ConsumeGridTrackList(tokens, state, GridTemplate);
  }

  RefPtr<Value> ConsumeGridTemplateAreas(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return TypedValue<css::specified::GridTemplateAreas>::Create(
        css::specified::GridTemplateAreas {keywords::None {}});
    }

    css::specified::GridNamedAreaMap map;
    do
    {
      auto row = ConsumeUnresolvedGridTemplateAreasRow(tokens, state);
      if (!row || !AddRow(map, *row))
      {
        return nullptr;
      }
    } while (tokens.Peek().Type() == TokenType::String);

    if (!map.RowCount)
    {
      return nullptr;
    }

    return TypedValue<css::specified::GridTemplateAreas>::Create(
      css::specified::GridTemplateAreas {krys::move(map)});
  }

  RefPtr<Value> ConsumeGridAutoFlow(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'grid-auto-flow'> = normal | [ [ row | column ] || dense ]
    // https://drafts.csswg.org/css-grid-3/#grid-auto-flow-property
    using css::specified::GridAutoFlow;
    if (ConsumeIdentRaw<ValueId::Normal>(tokens))
    {
      return TypedValue<GridAutoFlow>::Create(GridAutoFlow {keywords::Normal {}});
    }

    css::specified::GridAutoFlowKeywords flow;
    if (!ConsumeAnyOrder(tokens, state, flow.Direction, flow.Dense))
    {
      return nullptr;
    }
    return TypedValue<GridAutoFlow>::Create(GridAutoFlow {krys::move(flow)});
  }

  /// @brief A `grid-auto-flow` value in @p direction, dense or not, as the `grid` shorthand gives it.
  KRYS_NODISCARD static Ref<Value> CreateGridShorthandAutoFlow(ValueId direction, bool dense) noexcept
  {
    css::specified::GridAutoFlowKeywords flow;
    if (direction == ValueId::Column)
    {
      flow.Direction = keywords::Column {};
    }
    else if (!dense)
    {
      flow.Direction = keywords::Row {};
    }
    if (dense)
    {
      flow.Dense = keywords::Dense {};
    }
    return TypedValue<css::specified::GridAutoFlow>::Create(css::specified::GridAutoFlow {krys::move(flow)});
  }

  bool ConsumeGridItemPositionShorthand(TokenRange &tokens, PropertyParserState &state,
                                        const PropertyShorthand &shorthand,
                                        PropertyParserResult &result) noexcept
  {
    krys_debug_assert(shorthand.Id() == state.CurrentProperty);
    krys_debug_assert(shorthand.Size() == 2uz);

    RefPtr<Value> startValue = ConsumeGridLine(tokens, state);
    if (!startValue)
    {
      return false;
    }

    RefPtr<Value> endValue;
    if (ConsumeSlash(tokens))
    {
      endValue = ConsumeGridLine(tokens, state);
      if (!endValue)
      {
        return false;
      }
    }
    else
    {
      if (startValue->IsCustomIdent())
      {
        endValue = startValue;
      }
      else
      {
        endValue = PrimitiveValue::Create(ValueId::Auto);
      }
    }

    if (!tokens.IsAtEnd())
    {
      return false;
    }

    auto longhands = shorthand.Properties();
    result.AddPropertyForCurrentShorthand(state, longhands[0], krys::move(startValue));
    result.AddPropertyForCurrentShorthand(state, longhands[1], krys::move(endValue));

    return true;
  }

  bool ConsumeGridTemplateShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                    PropertyParserResult &result) noexcept
  {
    TokenRange rangeCopy = tokens;
    RefPtr<Value> rowsValue = ConsumeIdent<ValueId::None>(tokens);

    // 1- 'none' case.
    if (rowsValue && tokens.IsAtEnd())
    {
      result.AddPropertyForCurrentShorthand(state, PropertyId::GridTemplateRows,
                                            PrimitiveValue::Create(ValueId::None));
      result.AddPropertyForCurrentShorthand(state, PropertyId::GridTemplateColumns,
                                            PrimitiveValue::Create(ValueId::None));
      result.AddPropertyForCurrentShorthand(state, PropertyId::GridTemplateAreas,
                                            TypedValue<css::specified::GridTemplateAreas>::Create(
                                              css::specified::GridTemplateAreas {keywords::None {}}));

      return true;
    }

    // 2- <grid-template-rows> / <grid-template-columns>
    if (!rowsValue)
    {
      rowsValue = ConsumeGridTrackList(tokens, state, GridTemplate);
    }

    if (rowsValue)
    {
      if (!ConsumeSlash(tokens))
      {
        return false;
      }

      RefPtr columnsValue = ConsumeGridTemplatesRowsOrColumns(tokens, state);
      if (!columnsValue || !tokens.IsAtEnd())
      {
        return false;
      }

      result.AddPropertyForCurrentShorthand(state, PropertyId::GridTemplateRows, krys::move(rowsValue));
      result.AddPropertyForCurrentShorthand(state, PropertyId::GridTemplateColumns, krys::move(columnsValue));
      result.AddPropertyForCurrentShorthand(state, PropertyId::GridTemplateAreas,
                                            TypedValue<css::specified::GridTemplateAreas>::Create(
                                              css::specified::GridTemplateAreas {keywords::None {}}));

      return true;
    }

    // 3- [ <line-names>? <string> <track-size>? <line-names>? ]+ [ / <track-list> ]?

    tokens = rangeCopy;

    css::specified::GridNamedAreaMap gridAreaMap;
    ValueListBuilder templateRows;

    // Persists between loop iterations so we can use the same value for
    // consecutive <line-names> values
    RefPtr<GridLineNamesValue> lineNames;

    do
    {
      // Handle leading <custom-ident>*.
      auto previousLineNames = std::exchange(lineNames, ConsumeGridLineNames(tokens, state));
      if (lineNames)
      {
        if (!previousLineNames)
        {
          templateRows.push_back(krys::move(lineNames));
        }
        else
        {
          SmallList<CSSOMString> combinedLineNames;
          combinedLineNames.append_range(previousLineNames->Names());
          combinedLineNames.append_range(lineNames->Names());
          templateRows.back() = GridLineNamesValue::Create(combinedLineNames);
        }
      }

      // Handle a template-area's row.
      auto row = ConsumeUnresolvedGridTemplateAreasRow(tokens, state);
      if (!row || !AddRow(gridAreaMap, *row))
      {
        return false;
      }

      // Handle template-rows's track-size.
      if (RefPtr value = ConsumeGridTrackSize(tokens, state))
      {
        templateRows.push_back(krys::move(value));
      }
      else
      {
        templateRows.push_back(PrimitiveValue::Create(ValueId::Auto));
      }

      // This will handle the trailing/leading <custom-ident>* in the grammar.
      lineNames = ConsumeGridLineNames(tokens, state);
      if (lineNames)
      {
        templateRows.push_back(lineNames);
      }
    } while (!tokens.IsAtEnd()
             && !(tokens.Peek().Type() == TokenType::Delim && tokens.Peek().Delimiter() == U'/'));

    RefPtr<Value> columnsValue;
    if (!tokens.IsAtEnd())
    {
      if (!ConsumeSlash(tokens))
      {
        return false;
      }

      columnsValue = ConsumeGridTrackList(tokens, state, GridTemplateNoRepeat);
      if (!columnsValue || !tokens.IsAtEnd())
      {
        return false;
      }
    }
    else
    {
      columnsValue = PrimitiveValue::Create(ValueId::None);
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::GridTemplateRows,
                                          ValueList::CreateSpaceSeparated(krys::move(templateRows)));
    result.AddPropertyForCurrentShorthand(state, PropertyId::GridTemplateColumns, krys::move(columnsValue));
    result.AddPropertyForCurrentShorthand(state, PropertyId::GridTemplateAreas,
                                          TypedValue<css::specified::GridTemplateAreas>::Create(
                                            css::specified::GridTemplateAreas {krys::move(gridAreaMap)}));

    return true;
  }

  bool ConsumeGridShorthand(TokenRange &tokens, PropertyParserState &state,
                            const PropertyShorthand &shorthand, PropertyParserResult &result) noexcept
  {
    krys_debug_assert(shorthand.Size() == 6);

    auto ConsumeImplicitGridAutoFlow = [](TokenRange &tokens, ValueId flowDirection) -> RefPtr<Value>
    {
      // [ auto-flow && dense? ]
      bool autoFlow = ConsumeIdentRaw<ValueId::AutoFlow>(tokens).has_value();
      bool dense = ConsumeIdentRaw<ValueId::Dense>(tokens).has_value();
      if (!autoFlow && (!dense || !ConsumeIdentRaw<ValueId::AutoFlow>(tokens)))
      {
        return nullptr;
      }

      return CreateGridShorthandAutoFlow(flowDirection, dense);
    };

    TokenRange rangeCopy = tokens;

    // 1- <grid-template>
    if (ConsumeGridTemplateShorthand(tokens, state, GridTemplateShorthand(), result))
    {
      // It can only be specified the explicit or the implicit grid properties in a single grid
      // declaration .
      // The sub-properties not specified are set to their initial value, as normal for shorthands.
      result.AddPropertyForCurrentShorthand(state, PropertyId::GridAutoFlow,
                                            CreateGridShorthandAutoFlow(ValueId::Row, false));
      result.AddPropertyForCurrentShorthand(state, PropertyId::GridAutoColumns,
                                            PrimitiveValue::Create(ValueId::Auto));
      result.AddPropertyForCurrentShorthand(state, PropertyId::GridAutoRows,
                                            PrimitiveValue::Create(ValueId::Auto));

      return true;
    }

    tokens = rangeCopy;

    RefPtr<Value> autoColumnsValue;
    RefPtr<Value> autoRowsValue;
    RefPtr<Value> templateRows;
    RefPtr<Value> templateColumns;
    RefPtr<Value> gridAutoFlow;

    if (tokens.Peek().ValueId() == ValueId::AutoFlow || tokens.Peek().ValueId() == ValueId::Dense)
    {
      // 2- [ auto-flow && dense? ] <grid-auto-rows>? / <grid-template-columns>
      gridAutoFlow = ConsumeImplicitGridAutoFlow(tokens, ValueId::Row);
      if (!gridAutoFlow || tokens.IsAtEnd())
      {
        return false;
      }

      if (ConsumeSlash(tokens))
      {
        autoRowsValue = PrimitiveValue::Create(ValueId::Auto);
      }
      else
      {
        autoRowsValue = ConsumeGridTrackList(tokens, state, GridAuto);
        if (!autoRowsValue)
        {
          return false;
        }

        if (!ConsumeSlash(tokens))
        {
          return false;
        }
      }

      if (tokens.IsAtEnd())
      {
        return false;
      }

      templateColumns = ConsumeGridTemplatesRowsOrColumns(tokens, state);
      if (!templateColumns)
      {
        return false;
      }

      templateRows = PrimitiveValue::Create(ValueId::None);
      autoColumnsValue = PrimitiveValue::Create(ValueId::Auto);
    }
    else
    {
      // 3- <grid-template-rows> / [ auto-flow && dense? ] <grid-auto-columns>?
      templateRows = ConsumeGridTemplatesRowsOrColumns(tokens, state);
      if (!templateRows)
      {
        return false;
      }

      if (!ConsumeSlash(tokens) || tokens.IsAtEnd())
      {
        return false;
      }

      gridAutoFlow = ConsumeImplicitGridAutoFlow(tokens, ValueId::Column);
      if (!gridAutoFlow)
      {
        return false;
      }

      if (tokens.IsAtEnd())
      {
        autoColumnsValue = PrimitiveValue::Create(ValueId::Auto);
      }
      else
      {
        autoColumnsValue = ConsumeGridTrackList(tokens, state, GridAuto);
        if (!autoColumnsValue)
        {
          return false;
        }
      }

      templateColumns = PrimitiveValue::Create(ValueId::None);
      autoRowsValue = PrimitiveValue::Create(ValueId::Auto);
    }

    if (!tokens.IsAtEnd())
    {
      return false;
    }

    // It can only be specified the explicit or the implicit grid properties in a single grid declaration.
    // The sub-properties not specified are set to their initial value, as normal for shorthands.
    result.AddPropertyForCurrentShorthand(state, PropertyId::GridTemplateColumns,
                                          krys::move(templateColumns));
    result.AddPropertyForCurrentShorthand(state, PropertyId::GridTemplateRows, krys::move(templateRows));
    result.AddPropertyForCurrentShorthand(state, PropertyId::GridTemplateAreas,
                                          TypedValue<css::specified::GridTemplateAreas>::Create(
                                            css::specified::GridTemplateAreas {keywords::None {}}));
    result.AddPropertyForCurrentShorthand(state, PropertyId::GridAutoFlow, krys::move(gridAutoFlow));
    result.AddPropertyForCurrentShorthand(state, PropertyId::GridAutoColumns, krys::move(autoColumnsValue));
    result.AddPropertyForCurrentShorthand(state, PropertyId::GridAutoRows, krys::move(autoRowsValue));

    return true;
  }

  bool ConsumeGridAreaShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                PropertyParserResult &result) noexcept
  {
    RefPtr rowStartValue = ConsumeGridLine(tokens, state);
    if (!rowStartValue)
    {
      return false;
    }

    RefPtr<Value> columnStartValue;
    RefPtr<Value> rowEndValue;
    RefPtr<Value> columnEndValue;

    if (ConsumeSlash(tokens))
    {
      columnStartValue = ConsumeGridLine(tokens, state);
      if (!columnStartValue)
      {
        return false;
      }

      if (ConsumeSlash(tokens))
      {
        rowEndValue = ConsumeGridLine(tokens, state);
        if (!rowEndValue)
        {
          return false;
        }

        if (ConsumeSlash(tokens))
        {
          columnEndValue = ConsumeGridLine(tokens, state);
          if (!columnEndValue)
          {
            return false;
          }
        }
      }
    }

    if (!tokens.IsAtEnd())
    {
      return false;
    }

    bool rowStartIsCustomIdent = rowStartValue->IsCustomIdent();
    if (!columnStartValue)
    {
      if (rowStartIsCustomIdent)
      {
        columnStartValue = rowStartValue;
      }
      else
      {
        columnStartValue = PrimitiveValue::Create(ValueId::Auto);
      }
    }

    if (!rowEndValue)
    {
      if (rowStartIsCustomIdent)
      {
        rowEndValue = rowStartValue;
      }
      else
      {
        rowEndValue = PrimitiveValue::Create(ValueId::Auto);
      }
    }

    if (!columnEndValue)
    {
      if (columnStartValue->IsCustomIdent())
      {
        columnEndValue = columnStartValue;
      }
      else
      {
        columnEndValue = PrimitiveValue::Create(ValueId::Auto);
      }
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::GridRowStart, krys::move(rowStartValue));
    result.AddPropertyForCurrentShorthand(state, PropertyId::GridColumnStart, krys::move(columnStartValue));
    result.AddPropertyForCurrentShorthand(state, PropertyId::GridRowEnd, krys::move(rowEndValue));
    result.AddPropertyForCurrentShorthand(state, PropertyId::GridColumnEnd, krys::move(columnEndValue));

    return true;
  }
}
