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
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"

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

  RefPtr<Value> ConsumeGridLine(TokenRange &tokens, PropertyParserState &state) noexcept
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
      return TypedValue<GridLine>::Create(GridLine {keywords::Auto {}});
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
      return nullptr; // "span" alone is invalid too.
    }
    if (!hasSpan)
    {
      hasSpan = ConsumeIdentRaw<ValueId::Span>(tokens).has_value();
    }

    auto raw = number ? number->GetRaw() : null;
    if (raw && (raw->Value == 0 || (hasSpan && raw->Value < 0)))
    {
      return nullptr;
    }

    if (hasSpan)
    {
      // A span of 1 line of a name is the name's default.
      if (name && raw && raw->Value == 1)
      {
        number = null;
      }
      return TypedValue<GridLine>::Create(GridLine {
        css::specified::GridLineSpan {.Span = {}, .Number = krys::move(number), .Name = krys::move(name)}});
    }
    if (number)
    {
      return TypedValue<GridLine>::Create(
        GridLine {css::specified::GridLineNumber {.Number = krys::move(*number), .Name = krys::move(name)}});
    }
    return TypedValue<GridLine>::Create(GridLine {krys::move(*name)});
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

  KRYS_NODISCARD static Ref<Value> CreateGridTemplateValue(css::specified::GridTemplateList value) noexcept
  {
    return TypedValue<css::specified::GridTemplateList>::Create(krys::move(value));
  }

  /// @brief A `grid-auto-columns` or `grid-auto-rows` value of `auto`.
  KRYS_NODISCARD static Ref<Value> CreateGridAutoTracksAuto() noexcept
  {
    return TypedValue<css::specified::GridTrackSizes>::Create(
      {css::specified::GridTrackSize {css::specified::GridTrackBreadth {keywords::Auto {}}}});
  }

  KRYS_NODISCARD static Ref<Value> CreateGridLineAuto() noexcept
  {
    return TypedValue<css::specified::GridLine>::Create(css::specified::GridLine {keywords::Auto {}});
  }

  /// @brief Whether @p line is only a name, which a shorthand's omitted lines copy.
  KRYS_NODISCARD static bool IsGridLineOnlyName(const Value &line) noexcept
  {
    const auto *typed = DynamicDowncast<TypedValue<css::specified::GridLine>>(line);
    return typed && krys::HoldsAlternative<CustomIdentifier>(typed->Get());
  }

  RefPtr<Value> ConsumeGridAutoTracks(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <track-size>+
    // https://drafts.csswg.org/css-grid-2/#propdef-grid-auto-columns

    css::specified::GridTrackSizes sizes;
    while (auto size = ConsumeGridTrackSize(tokens, state))
    {
      sizes.Value.push_back(krys::move(*size));
    }
    return sizes.empty()
             ? nullptr
             : RefPtr<Value> {TypedValue<css::specified::GridTrackSizes>::Create(krys::move(sizes))};
  }

  RefPtr<Value> ConsumeGridTemplatesRowsOrColumns(TokenRange &tokens, PropertyParserState &state) noexcept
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
            return nullptr;
          }
          lines.Value.push_back(krys::move(*repeat));
        }
        else if (auto lineNames = ConsumeGridLineNames(tokens, state, AllowEmpty::Yes))
        {
          lines.Value.push_back(krys::move(*lineNames));
        }
        else
        {
          return nullptr;
        }
      }
      if (lines.empty())
      {
        return CreateGridTemplateValue(keywords::Subgrid {});
      }
      return CreateGridTemplateValue(css::specified::GridSubgrid {keywords::Subgrid {}, krys::move(lines)});
    }

    auto tracks = ConsumeGridTrackList(tokens, state, true);
    return tracks ? RefPtr<Value> {CreateGridTemplateValue(krys::move(*tracks))} : nullptr;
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
      if (IsGridLineOnlyName(*startValue))
      {
        endValue = startValue;
      }
      else
      {
        endValue = CreateGridLineAuto();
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
    RefPtr<Value> rowsValue = ConsumeGridTemplatesRowsOrColumns(tokens, state);

    // 1- 'none' case.
    if (rowsAreNone && tokens.IsAtEnd())
    {
      result.AddPropertyForCurrentShorthand(state, PropertyId::GridTemplateRows,
                                            CreateGridTemplateValue(keywords::None {}));
      result.AddPropertyForCurrentShorthand(state, PropertyId::GridTemplateColumns,
                                            CreateGridTemplateValue(keywords::None {}));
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
      columnsValue = CreateGridTemplateValue(krys::move(*columns));
    }
    else
    {
      columnsValue = CreateGridTemplateValue(keywords::None {});
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::GridTemplateRows,
                                          CreateGridTemplateValue(krys::move(templateRows)));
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
      result.AddPropertyForCurrentShorthand(state, PropertyId::GridAutoColumns, CreateGridAutoTracksAuto());
      result.AddPropertyForCurrentShorthand(state, PropertyId::GridAutoRows, CreateGridAutoTracksAuto());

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
        autoRowsValue = CreateGridAutoTracksAuto();
      }
      else
      {
        autoRowsValue = ConsumeGridAutoTracks(tokens, state);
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

      templateRows = CreateGridTemplateValue(keywords::None {});
      autoColumnsValue = CreateGridAutoTracksAuto();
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
        autoColumnsValue = CreateGridAutoTracksAuto();
      }
      else
      {
        autoColumnsValue = ConsumeGridAutoTracks(tokens, state);
        if (!autoColumnsValue)
        {
          return false;
        }
      }

      templateColumns = CreateGridTemplateValue(keywords::None {});
      autoRowsValue = CreateGridAutoTracksAuto();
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

    bool rowStartIsCustomIdent = IsGridLineOnlyName(*rowStartValue);
    if (!columnStartValue)
    {
      if (rowStartIsCustomIdent)
      {
        columnStartValue = rowStartValue;
      }
      else
      {
        columnStartValue = CreateGridLineAuto();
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
        rowEndValue = CreateGridLineAuto();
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
        columnEndValue = CreateGridLineAuto();
      }
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::GridRowStart, krys::move(rowStartValue));
    result.AddPropertyForCurrentShorthand(state, PropertyId::GridColumnStart, krys::move(columnStartValue));
    result.AddPropertyForCurrentShorthand(state, PropertyId::GridRowEnd, krys::move(rowEndValue));
    result.AddPropertyForCurrentShorthand(state, PropertyId::GridColumnEnd, krys::move(columnEndValue));

    return true;
  }
}
