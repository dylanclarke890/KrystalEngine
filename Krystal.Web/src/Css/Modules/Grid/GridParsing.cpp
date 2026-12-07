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
#include "Krystal.Web/Css/Modules/Grid/Specified/GridLine.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridNamedAreaMap.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridTemplateAreas.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridTemplateList.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridTrackSizes.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AnyOrder.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/FlexDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/IntegerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"

namespace krys::web::css::parse_property
{
  KRYS_NODISCARD static Maybe<CustomIdentifier> ConsumeGridLineName(TokenRange &tokens) noexcept
  {
    if (tokens.Peek().ValueId() == ValueId::Auto || tokens.Peek().ValueId() == ValueId::Span)
    {
      return null;
    }
    auto name = ConsumeCustomIdentRaw(tokens);
    return name ? Maybe<CustomIdentifier> {CustomIdentifier {CSSOMStringAtom {*name}}} : null;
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

  Maybe<css::specified::GridLine> ConsumeGridLine(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <grid-line> = auto
    //             | <custom-ident>
    //             | [ [ <integer [-∞,-1]> | <integer [1,∞]> ] && <custom-ident>? ]
    //             | [ span && [ <integer [1,∞]> || <custom-ident> ] ]
    //
    // https://drafts.csswg.org/css-grid/#typedef-grid-row-start-grid-line

    using css::specified::GridLine;
    if (ConsumeIdentRaw<ValueId::Auto>(tokens))
    {
      return GridLine {keywords::Auto {}};
    }

    using IntegerConsumer = MetaConsumer<css::specified::Integer<>>;
    bool hasSpan = ConsumeIdentRaw<ValueId::Span>(tokens).has_value();
    auto number = IntegerConsumer::Consume(tokens, state);
    auto name = ConsumeGridLineName(tokens);
    if (!number && name)
    {
      number = IntegerConsumer::Consume(tokens, state);
    }
    if (!number && !name)
    {
      return null; // "span" alone is invalid too.
    }
    if (!hasSpan)
    {
      hasSpan = ConsumeIdentRaw<ValueId::Span>(tokens).has_value();
    }

    auto raw = number ? number->GetRaw() : null;
    if (raw && (raw->Value == 0 || (hasSpan && raw->Value < 0)))
    {
      return null;
    }

    if (hasSpan)
    {
      // A span of 1 line of a name is the name's default.
      if (name && raw && raw->Value == 1)
      {
        number = null;
      }
      return GridLine {
        css::specified::GridLineSpan {.Span = {}, .Number = krys::move(number), .Name = krys::move(name)}};
    }
    if (number)
    {
      return GridLine {
        css::specified::GridLineNumber {.Number = krys::move(*number), .Name = krys::move(name)}};
    }
    return GridLine {krys::move(*name)};
  }

  /// @brief Whether @p size is a `<fixed-size>`, which `auto-fill` and `auto-fit` need every track to be.
  KRYS_NODISCARD static bool IsGridTrackFixedSized(const css::specified::GridTrackSize &size) noexcept
  {
    auto isFixed = []<typename... Ts>(const Variant<Ts...> &breadth)
    {
      return krys::HoldsAlternative<css::specified::LengthPercentage<NonNegative>>(breadth);
    };
    return krys::SwitchOn(
      size, [&](const css::specified::GridTrackBreadth &breadth) { return isFixed(breadth); },
      [&](const css::specified::GridTrackMinMax &minMax)
      { return isFixed(get<0>(minMax.Parameters)) || isFixed(get<1>(minMax.Parameters)); },
      [](const css::specified::GridTrackFitContent &) { return false; });
  }

  Maybe<css::specified::GridTrackSize> ConsumeGridTrackSize(TokenRange &tokens,
                                                            PropertyParserState &state) noexcept
  {
    // <track-size>          = <track-breadth> | minmax( <inflexible-breadth> , <track-breadth> ) |
    //                         fit-content( <length-percentage [0,∞]> )
    // <track-breadth>       = <length-percentage [0,∞]> | <flex [0,∞]> | min-content | max-content | auto
    // <inflexible-breadth>  = <length-percentage [0,∞]> | min-content | max-content | auto
    //
    // https://drafts.csswg.org/css-grid/#typedef-track-size

    using LengthPercentage = css::specified::LengthPercentage<NonNegative>;
    using css::specified::GridTrackSize;
    auto consumeBreadth = [&](TokenRange &range)
    {
      return MetaConsumer<LengthPercentage, css::specified::Flex<NonNegative>, keywords::MinContent,
                          keywords::MaxContent, keywords::Auto>::Consume(range, state);
    };

    if (tokens.Peek().FunctionId() == ValueId::Minmax)
    {
      TokenRange rangeCopy = tokens;
      TokenRange args = ConsumeFunction(rangeCopy);
      auto min =
        MetaConsumer<LengthPercentage, keywords::MinContent, keywords::MaxContent, keywords::Auto>::Consume(
          args, state);
      if (!min || !ConsumeComma(args))
      {
        return null;
      }
      auto max = consumeBreadth(args);
      if (!max || !args.IsAtEnd())
      {
        return null;
      }
      tokens = rangeCopy;
      return GridTrackSize {
        css::specified::GridTrackMinMax {.Parameters = {krys::move(*min), krys::move(*max)}}};
    }

    if (tokens.Peek().FunctionId() == ValueId::FitContent)
    {
      TokenRange rangeCopy = tokens;
      TokenRange args = ConsumeFunction(rangeCopy);
      auto length = MetaConsumer<LengthPercentage>::Consume(args, state);
      if (!length || !args.IsAtEnd())
      {
        return null;
      }
      tokens = rangeCopy;
      return GridTrackSize {css::specified::GridTrackFitContent {.Parameters = krys::move(*length)}};
    }

    if (auto breadth = consumeBreadth(tokens))
    {
      return GridTrackSize {krys::move(*breadth)};
    }
    return null;
  }

  Maybe<css::specified::GridLineNames> ConsumeGridLineNames(TokenRange &tokens, PropertyParserState &,
                                                            AllowEmpty allowEmpty) noexcept
  {
    TokenRange rangeCopy = tokens;
    if (rangeCopy.ConsumeIncludingWhitespace().Type() != TokenType::OpenSquare)
    {
      return null;
    }

    css::specified::GridLineNames lineNames;
    while (auto name = ConsumeGridLineName(rangeCopy))
    {
      lineNames.Names.Value.push_back(krys::move(*name));
    }
    if (rangeCopy.ConsumeIncludingWhitespace().Type() != TokenType::CloseSquare)
    {
      return null;
    }

    tokens = rangeCopy;
    if (allowEmpty == AllowEmpty::No && lineNames.Names.empty())
    {
      return null;
    }
    return lineNames;
  }

  namespace
  {
    /// @brief What a track list has had so far, which decides what else it may have.
    struct GridTrackListState
    {
      bool HasAutoRepeat = false;
      bool AllTracksAreFixedSized = true;
    };

    using GridRepeatInteger = css::specified::Integer<Range {1, Range::Inf}, uint32>;
  }

  /// @brief Consumes `repeat()`: of tracks and their lines' names, or in a subgrid only of lines' names.
  KRYS_NODISCARD static Maybe<css::specified::GridRepeatFunction>
    ConsumeGridRepeatFunction(TokenRange &tokens, PropertyParserState &state, bool isSubgrid,
                              GridTrackListState &list) noexcept
  {
    TokenRange args = ConsumeFunction(tokens);
    auto count = MetaConsumer<GridRepeatInteger, keywords::AutoFill, keywords::AutoFit>::Consume(args, state);
    if (!count || !ConsumeComma(args) || (isSubgrid && krys::HoldsAlternative<keywords::AutoFit>(*count)))
    {
      return null;
    }
    if (!krys::HoldsAlternative<GridRepeatInteger>(*count) && std::exchange(list.HasAutoRepeat, true))
    {
      return null;
    }

    SpaceSeparatedList<css::specified::GridRepeatItem> items;
    size_t lineCount = 1uz;
    if (isSubgrid)
    {
      do
      {
        auto lineNames = ConsumeGridLineNames(args, state, AllowEmpty::Yes);
        if (!lineNames)
        {
          return null;
        }
        items.Value.push_back(krys::move(*lineNames));
      } while (!args.IsAtEnd());
    }
    else
    {
      if (auto lineNames = ConsumeGridLineNames(args, state))
      {
        items.Value.push_back(krys::move(*lineNames));
      }
      size_t trackCount = 0uz;
      while (!args.IsAtEnd())
      {
        auto trackSize = ConsumeGridTrackSize(args, state);
        if (!trackSize)
        {
          return null;
        }
        list.AllTracksAreFixedSized = list.AllTracksAreFixedSized && IsGridTrackFixedSized(*trackSize);
        items.Value.push_back(krys::move(*trackSize));
        ++trackCount;
        if (auto lineNames = ConsumeGridLineNames(args, state))
        {
          items.Value.push_back(krys::move(*lineNames));
        }
      }
      // We should have found at least one <track-size> or else it is not a valid <track-list>.
      if (!trackCount)
      {
        return null;
      }
      lineCount = trackCount;
    }

    // The repeated tracks are kept within the grid's limit.
    if (auto *integer = std::get_if<GridRepeatInteger>(&*count))
    {
      auto maxRepetitions = static_cast<uint32>(css::computed::GridPosition::Max() / lineCount);
      if (auto raw = integer->GetRaw(); raw && raw->Value > maxRepetitions)
      {
        *count = GridRepeatInteger {GridRepeatInteger::Raw {maxRepetitions}};
      }
    }
    return css::specified::GridRepeatFunction {.Parameters = {krys::move(*count), krys::move(items)}};
  }

  /// @brief Consumes a `<track-list>` or `<auto-track-list>`, or without @p allowRepeat an
  /// `<explicit-track-list>`.
  KRYS_NODISCARD static Maybe<css::specified::GridTrackList>
    ConsumeGridTrackList(TokenRange &tokens, PropertyParserState &state, bool allowRepeat) noexcept
  {
    css::specified::GridTrackList tracks;
    GridTrackListState list;
    if (auto lineNames = ConsumeGridLineNames(tokens, state))
    {
      tracks.Value.push_back(krys::move(*lineNames));
    }
    do
    {
      if (tokens.Peek().FunctionId() == ValueId::Repeat)
      {
        auto repeat = allowRepeat ? ConsumeGridRepeatFunction(tokens, state, false, list) : null;
        if (!repeat)
        {
          return null;
        }
        tracks.Value.push_back(krys::move(*repeat));
      }
      else if (auto size = ConsumeGridTrackSize(tokens, state))
      {
        list.AllTracksAreFixedSized = list.AllTracksAreFixedSized && IsGridTrackFixedSized(*size);
        tracks.Value.push_back(krys::move(*size));
      }
      else
      {
        return null;
      }
      if (list.HasAutoRepeat && !list.AllTracksAreFixedSized)
      {
        return null;
      }
      if (auto lineNames = ConsumeGridLineNames(tokens, state))
      {
        tracks.Value.push_back(krys::move(*lineNames));
      }
    } while (!tokens.IsAtEnd() && tokens.Peek().Type() != TokenType::Delim);
    return tracks;
  }

  KRYS_NODISCARD static css::specified::GridTemplateList
    CreateGridTemplateValue(css::specified::GridTemplateList value) noexcept
  {
    return krys::move(value);
  }

  /// @brief A `grid-auto-columns` or `grid-auto-rows` value of `auto`.
  KRYS_NODISCARD static css::specified::GridTrackSizes CreateGridAutoTracksAuto() noexcept
  {
    return css::specified::GridTrackSizes {
      css::specified::GridTrackSize {css::specified::GridTrackBreadth {keywords::Auto {}}}};
  }

  KRYS_NODISCARD static css::specified::GridLine CreateGridLineAuto() noexcept
  {
    return css::specified::GridLine {keywords::Auto {}};
  }

  /// @brief Whether @p line is only a name, which a shorthand's omitted lines copy.
  KRYS_NODISCARD static bool IsGridLineOnlyName(const Value &line) noexcept
  {
    const auto *typed = DynamicDowncast<TypedValue<css::specified::GridLine>>(line);
    return typed && krys::HoldsAlternative<CustomIdentifier>(typed->Get());
  }

  Maybe<css::specified::GridTrackSizes> ConsumeGridAutoTracks(TokenRange &tokens,
                                                              PropertyParserState &state) noexcept
  {
    // <track-size>+
    // https://drafts.csswg.org/css-grid-2/#propdef-grid-auto-columns

    css::specified::GridTrackSizes sizes;
    while (auto size = ConsumeGridTrackSize(tokens, state))
    {
      sizes.Value.push_back(krys::move(*size));
    }
    return sizes.empty() ? null : Maybe<css::specified::GridTrackSizes> {krys::move(sizes)};
  }

  Maybe<css::specified::GridTemplateList>
    ConsumeGridTemplatesRowsOrColumns(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // none | <track-list> | <auto-track-list> | subgrid <line-name-list>?
    // https://drafts.csswg.org/css-grid/#track-sizing

    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return CreateGridTemplateValue(keywords::None {});
    }

    if (ConsumeIdentRaw<ValueId::Subgrid>(tokens))
    {
      css::specified::GridTrackList lines;
      GridTrackListState list;
      while (!tokens.IsAtEnd() && tokens.Peek().Type() != TokenType::Delim)
      {
        if (tokens.Peek().FunctionId() == ValueId::Repeat)
        {
          auto repeat = ConsumeGridRepeatFunction(tokens, state, true, list);
          if (!repeat)
          {
            return null;
          }
          lines.Value.push_back(krys::move(*repeat));
        }
        else if (auto lineNames = ConsumeGridLineNames(tokens, state, AllowEmpty::Yes))
        {
          lines.Value.push_back(krys::move(*lineNames));
        }
        else
        {
          return null;
        }
      }
      if (lines.empty())
      {
        return CreateGridTemplateValue(keywords::Subgrid {});
      }
      return CreateGridTemplateValue(css::specified::GridSubgrid {keywords::Subgrid {}, krys::move(lines)});
    }

    auto tracks = ConsumeGridTrackList(tokens, state, true);
    return tracks ? Maybe<css::specified::GridTemplateList> {krys::move(*tracks)} : null;
  }

  Maybe<css::specified::GridTemplateAreas> ConsumeGridTemplateAreas(TokenRange &tokens,
                                                                    PropertyParserState &state) noexcept
  {
    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return css::specified::GridTemplateAreas {keywords::None {}};
    }

    css::specified::GridNamedAreaMap map;
    do
    {
      auto row = ConsumeUnresolvedGridTemplateAreasRow(tokens, state);
      if (!row || !AddRow(map, *row))
      {
        return null;
      }
    } while (tokens.Peek().Type() == TokenType::String);

    if (!map.RowCount)
    {
      return null;
    }

    return css::specified::GridTemplateAreas {krys::move(map)};
  }

  Maybe<css::specified::GridAutoFlow> ConsumeGridAutoFlow(TokenRange &tokens,
                                                          PropertyParserState &state) noexcept
  {
    // <'grid-auto-flow'> = normal | [ [ row | column ] || dense ]
    // https://drafts.csswg.org/css-grid-3/#grid-auto-flow-property
    using css::specified::GridAutoFlow;
    if (ConsumeIdentRaw<ValueId::Normal>(tokens))
    {
      return GridAutoFlow {keywords::Normal {}};
    }

    css::specified::GridAutoFlowKeywords flow;
    if (!ConsumeAnyOrder(tokens, state, flow.Direction, flow.Dense))
    {
      return null;
    }
    return GridAutoFlow {krys::move(flow)};
  }

  /// @brief A `grid-auto-flow` value in @p direction, dense or not, as the `grid` shorthand gives it.
  KRYS_NODISCARD static css::specified::GridAutoFlow CreateGridShorthandAutoFlow(ValueId direction,
                                                                                 bool dense) noexcept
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
    return css::specified::GridAutoFlow {krys::move(flow)};
  }

  bool ConsumeGridItemPositionShorthand(TokenRange &tokens, PropertyParserState &state,
                                        const PropertyShorthand &shorthand,
                                        PropertyParserResult &result) noexcept
  {
    krys_debug_assert(shorthand.Id() == state.CurrentProperty);
    krys_debug_assert(shorthand.Size() == 2uz);

    RefPtr<Value> startValue = ToValue(ConsumeGridLine(tokens, state));
    if (!startValue)
    {
      return false;
    }

    RefPtr<Value> endValue;
    if (ConsumeSlash(tokens))
    {
      endValue = ToValue(ConsumeGridLine(tokens, state));
      if (!endValue)
      {
        return false;
      }
    }
    else
    {
      if (IsGridLineOnlyName(*startValue))
      {
        endValue = startValue;
      }
      else
      {
        endValue = ToValue(CreateGridLineAuto());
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
    bool rowsAreNone = tokens.Peek().ValueId() == ValueId::None;
    RefPtr<Value> rowsValue = ToValue(ConsumeGridTemplatesRowsOrColumns(tokens, state));

    // 1- 'none' case.
    if (rowsAreNone && tokens.IsAtEnd())
    {
      result.AddPropertyForCurrentShorthand(state, PropertyId::GridTemplateRows,
                                            ToValue(CreateGridTemplateValue(keywords::None {})));
      result.AddPropertyForCurrentShorthand(state, PropertyId::GridTemplateColumns,
                                            ToValue(CreateGridTemplateValue(keywords::None {})));
      result.AddPropertyForCurrentShorthand(state, PropertyId::GridTemplateAreas,
                                            TypedValue<css::specified::GridTemplateAreas>::Create(
                                              css::specified::GridTemplateAreas {keywords::None {}}));

      return true;
    }

    // 2- <grid-template-rows> / <grid-template-columns>
    if (rowsValue)
    {
      if (!ConsumeSlash(tokens))
      {
        return false;
      }

      RefPtr columnsValue = ToValue(ConsumeGridTemplatesRowsOrColumns(tokens, state));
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
    css::specified::GridTrackList templateRows;

    // Persists between loop iterations so we can use the same value for
    // consecutive <line-names> values
    Maybe<css::specified::GridLineNames> lineNames;

    do
    {
      // Handle leading <custom-ident>*.
      if (auto leadingLineNames = ConsumeGridLineNames(tokens, state))
      {
        if (lineNames)
        {
          // The previous row's trailing names are for the same line.
          auto &names = std::get<css::specified::GridLineNames>(templateRows.Value.back()).Names.Value;
          names.append_range(leadingLineNames->Names);
        }
        else
        {
          templateRows.Value.push_back(krys::move(*leadingLineNames));
        }
      }

      // Handle a template-area's row.
      auto row = ConsumeUnresolvedGridTemplateAreasRow(tokens, state);
      if (!row || !AddRow(gridAreaMap, *row))
      {
        return false;
      }

      // Handle template-rows's track-size.
      auto trackSize = ConsumeGridTrackSize(tokens, state);
      templateRows.Value.push_back(
        trackSize ? krys::move(*trackSize)
                  : css::specified::GridTrackSize {css::specified::GridTrackBreadth {keywords::Auto {}}});

      // This will handle the trailing/leading <custom-ident>* in the grammar.
      lineNames = ConsumeGridLineNames(tokens, state);
      if (lineNames)
      {
        templateRows.Value.push_back(*lineNames);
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

      auto columns = ConsumeGridTrackList(tokens, state, false);
      if (!columns || !tokens.IsAtEnd())
      {
        return false;
      }
      columnsValue = ToValue(CreateGridTemplateValue(krys::move(*columns)));
    }
    else
    {
      columnsValue = ToValue(CreateGridTemplateValue(keywords::None {}));
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::GridTemplateRows,
                                          ToValue(CreateGridTemplateValue(krys::move(templateRows))));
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

      return ToValue(CreateGridShorthandAutoFlow(flowDirection, dense));
    };

    TokenRange rangeCopy = tokens;

    // 1- <grid-template>
    if (ConsumeGridTemplateShorthand(tokens, state, GridTemplateShorthand(), result))
    {
      // It can only be specified the explicit or the implicit grid properties in a single grid
      // declaration .
      // The sub-properties not specified are set to their initial value, as normal for shorthands.
      result.AddPropertyForCurrentShorthand(state, PropertyId::GridAutoFlow,
                                            ToValue(CreateGridShorthandAutoFlow(ValueId::Row, false)));
      result.AddPropertyForCurrentShorthand(state, PropertyId::GridAutoColumns,
                                            ToValue(CreateGridAutoTracksAuto()));
      result.AddPropertyForCurrentShorthand(state, PropertyId::GridAutoRows,
                                            ToValue(CreateGridAutoTracksAuto()));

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
        autoRowsValue = ToValue(CreateGridAutoTracksAuto());
      }
      else
      {
        autoRowsValue = ToValue(ConsumeGridAutoTracks(tokens, state));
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

      templateColumns = ToValue(ConsumeGridTemplatesRowsOrColumns(tokens, state));
      if (!templateColumns)
      {
        return false;
      }

      templateRows = ToValue(CreateGridTemplateValue(keywords::None {}));
      autoColumnsValue = ToValue(CreateGridAutoTracksAuto());
    }
    else
    {
      // 3- <grid-template-rows> / [ auto-flow && dense? ] <grid-auto-columns>?
      templateRows = ToValue(ConsumeGridTemplatesRowsOrColumns(tokens, state));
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
        autoColumnsValue = ToValue(CreateGridAutoTracksAuto());
      }
      else
      {
        autoColumnsValue = ToValue(ConsumeGridAutoTracks(tokens, state));
        if (!autoColumnsValue)
        {
          return false;
        }
      }

      templateColumns = ToValue(CreateGridTemplateValue(keywords::None {}));
      autoRowsValue = ToValue(CreateGridAutoTracksAuto());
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
    RefPtr rowStartValue = ToValue(ConsumeGridLine(tokens, state));
    if (!rowStartValue)
    {
      return false;
    }

    RefPtr<Value> columnStartValue;
    RefPtr<Value> rowEndValue;
    RefPtr<Value> columnEndValue;

    if (ConsumeSlash(tokens))
    {
      columnStartValue = ToValue(ConsumeGridLine(tokens, state));
      if (!columnStartValue)
      {
        return false;
      }

      if (ConsumeSlash(tokens))
      {
        rowEndValue = ToValue(ConsumeGridLine(tokens, state));
        if (!rowEndValue)
        {
          return false;
        }

        if (ConsumeSlash(tokens))
        {
          columnEndValue = ToValue(ConsumeGridLine(tokens, state));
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

    bool rowStartIsCustomIdent = IsGridLineOnlyName(*rowStartValue);
    if (!columnStartValue)
    {
      if (rowStartIsCustomIdent)
      {
        columnStartValue = rowStartValue;
      }
      else
      {
        columnStartValue = ToValue(CreateGridLineAuto());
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
        rowEndValue = ToValue(CreateGridLineAuto());
      }
    }

    if (!columnEndValue)
    {
      if (IsGridLineOnlyName(*columnStartValue))
      {
        columnEndValue = columnStartValue;
      }
      else
      {
        columnEndValue = ToValue(CreateGridLineAuto());
      }
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::GridRowStart, krys::move(rowStartValue));
    result.AddPropertyForCurrentShorthand(state, PropertyId::GridColumnStart, krys::move(columnStartValue));
    result.AddPropertyForCurrentShorthand(state, PropertyId::GridRowEnd, krys::move(rowEndValue));
    result.AddPropertyForCurrentShorthand(state, PropertyId::GridColumnEnd, krys::move(columnEndValue));

    return true;
  }
}
