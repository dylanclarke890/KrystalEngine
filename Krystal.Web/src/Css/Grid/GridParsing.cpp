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

#include "Krystal.Web/Css/Grid/GridParsing.hpp"
#include "Krystal.Text/Encodings/Decode.hpp"
#include "Krystal.Text/Encodings/Encode.hpp"
#include "Krystal.Text/Encodings/UTF.hpp"
#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Grid/Computed/GridPosition.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridAutoFlow.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridLine.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridNamedAreaMap.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridTemplateAreas.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridTemplateList.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridTrackSizes.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifierExcluding.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/ShorthandResult.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::parse_property
{
  Maybe<CustomIdentifier> ConsumeGridLineName(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <custom-ident>, excluding `span` and `auto`.
    auto name = Parse<CustomIdentifierExcluding<keywords::Auto, keywords::Span>>(tokens, state);
    return name ? Maybe<CustomIdentifier> {CustomIdentifier(krys::move(*name))} : null;
  }

  Maybe<GridNamedAreaMapRow> ConsumeGridTemplateAreasRow(TokenRange &tokens) noexcept
  {
    // Utilize the NRVO by having all paths return this one `row` instance to avoid unnecessary copies.
    Maybe<GridNamedAreaMapRow> row;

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

  KRYS_NODISCARD static specified::GridTemplateList CreateGridTemplateValue(auto value) noexcept
  {
    return specified::GridTemplateList {krys::move(value)};
  }

  Maybe<specified::GridLineNames> ConsumeNonEmptyLineNames(TokenRange &tokens,
                                                           PropertyParserState &state) noexcept
  {
    auto lineNames = Parse<specified::GridLineNames>(tokens, state);
    return lineNames && !lineNames->Names.empty() ? krys::move(lineNames) : null;
  }

  /// @brief A `grid-auto-columns` or `grid-auto-rows` value of `auto`.
  KRYS_NODISCARD static specified::GridTrackSizes CreateGridAutoTracksAuto() noexcept
  {
    return specified::GridTrackSizes {
      specified::GridTrackSize {specified::GridTrackBreadth {keywords::Auto {}}}};
  }

  KRYS_NODISCARD static specified::GridLine CreateGridLineAuto() noexcept
  {
    return specified::GridLine {keywords::Auto {}};
  }

  /// @brief Whether @p line is only a name, which a shorthand's omitted lines copy.
  KRYS_NODISCARD static bool IsGridLineOnlyName(const specified::GridLine &line) noexcept
  {
    return krys::HoldsAlternative<CustomIdentifier>(line.Value);
  }

  /// @brief A `grid-auto-flow` value in @p direction, dense or not, as the `grid` shorthand gives it.
  KRYS_NODISCARD static specified::GridAutoFlow CreateGridShorthandAutoFlow(KeywordId direction,
                                                                            bool dense) noexcept
  {
    Maybe<specified::GridAutoFlowDirection> flowDirection;
    if (direction == KeywordId::Column)
    {
      flowDirection = keywords::Column {};
    }
    else if (!dense)
    {
      flowDirection = keywords::Row {};
    }
    Maybe<keywords::Dense> flowDense;
    if (dense)
    {
      flowDense = keywords::Dense {};
    }
    return specified::GridAutoFlow {specified::GridAutoFlowKeywords {flowDirection, flowDense}};
  }

  bool ConsumeGridItemPositionShorthand(TokenRange &tokens, PropertyParserState &state,
                                        const PropertyShorthand &shorthand, ShorthandResult &result) noexcept
  {
    krys_debug_assert(shorthand.Id() == state.CurrentProperty);
    krys_debug_assert(shorthand.Size() == 2uz);

    auto startValue = Parse<specified::GridLine>(tokens, state);
    if (!startValue)
    {
      return false;
    }

    Maybe<specified::GridLine> endValue;
    if (ConsumeSlash(tokens))
    {
      endValue = Parse<specified::GridLine>(tokens, state);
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

    auto longhands = shorthand.Properties();
    result.Add(longhands[0], krys::move(startValue));
    result.Add(longhands[1], krys::move(endValue));

    return true;
  }

  bool ConsumeGridTemplateShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                    ShorthandResult &result) noexcept
  {
    TokenRange rangeCopy = tokens;
    bool rowsAreNone = tokens.Peek().KeywordId() == KeywordId::None;
    auto rowsValue = Parse<specified::GridTemplateList>(tokens, state);

    // 1- 'none' case.
    if (rowsAreNone && tokens.IsAtEnd())
    {
      result.Add(PropertyId::GridTemplateRows, CreateGridTemplateValue(keywords::None {}));
      result.Add(PropertyId::GridTemplateColumns, CreateGridTemplateValue(keywords::None {}));
      result.Add(PropertyId::GridTemplateAreas, specified::GridTemplateAreas {keywords::None {}});

      return true;
    }

    // 2- <grid-template-rows> / <grid-template-columns>
    if (rowsValue)
    {
      if (!ConsumeSlash(tokens))
      {
        return false;
      }

      auto columnsValue = Parse<specified::GridTemplateList>(tokens, state);
      if (!columnsValue || !tokens.IsAtEnd())
      {
        return false;
      }

      result.Add(PropertyId::GridTemplateRows, krys::move(rowsValue));
      result.Add(PropertyId::GridTemplateColumns, krys::move(columnsValue));
      result.Add(PropertyId::GridTemplateAreas, specified::GridTemplateAreas {keywords::None {}});

      return true;
    }

    // 3- [ <line-names>? <string> <track-size>? <line-names>? ]+ [ / <track-list> ]?

    tokens = rangeCopy;

    specified::GridNamedAreaMap gridAreaMap;
    specified::GridTrackList templateRows;

    // Persists between loop iterations so we can use the same value for
    // consecutive <line-names> values
    Maybe<specified::GridLineNames> lineNames;

    do
    {
      // Handle leading <custom-ident>*.
      if (auto leadingLineNames = ConsumeNonEmptyLineNames(tokens, state))
      {
        if (lineNames)
        {
          // The previous row's trailing names are for the same line.
          auto &names = std::get<specified::GridLineNames>(templateRows->back()).Names;
          names->append_range(leadingLineNames->Names);
        }
        else
        {
          templateRows->push_back(krys::move(*leadingLineNames));
        }
      }

      // Handle a template-area's row.
      auto row = ConsumeGridTemplateAreasRow(tokens);
      if (!row || !AddRow(gridAreaMap, *row))
      {
        return false;
      }

      // Handle template-rows's track-size.
      auto trackSize = Parse<specified::GridTrackSize>(tokens, state);
      templateRows->push_back(trackSize
                                ? krys::move(*trackSize)
                                : specified::GridTrackSize {specified::GridTrackBreadth {keywords::Auto {}}});

      // This will handle the trailing/leading <custom-ident>* in the grammar.
      lineNames = ConsumeNonEmptyLineNames(tokens, state);
      if (lineNames)
      {
        templateRows->push_back(*lineNames);
      }
    } while (!tokens.IsAtEnd()
             && !(tokens.Peek().Type() == TokenType::Delim && tokens.Peek().Delimiter() == U'/'));

    Maybe<specified::GridTemplateList> columnsValue;
    if (!tokens.IsAtEnd())
    {
      if (!ConsumeSlash(tokens))
      {
        return false;
      }

      // <explicit-track-list>, which has no repeat().
      columnsValue = Parse<specified::GridTemplateList>(tokens, state);
      const auto *columns =
        columnsValue ? std::get_if<specified::GridTrackList>(&columnsValue->Value) : nullptr;
      if (!columns || !tokens.IsAtEnd()
          || std::ranges::any_of(*columns, [](const specified::GridTrackListItem &item)
                                 { return HoldsAlternative<specified::GridRepeatFunction>(item); }))
      {
        return false;
      }
    }
    else
    {
      columnsValue = CreateGridTemplateValue(keywords::None {});
    }

    result.Add(PropertyId::GridTemplateRows, CreateGridTemplateValue(krys::move(templateRows)));
    result.Add(PropertyId::GridTemplateColumns, krys::move(columnsValue));
    result.Add(PropertyId::GridTemplateAreas, specified::GridTemplateAreas {krys::move(gridAreaMap)});

    return true;
  }

  bool ConsumeGridShorthand(TokenRange &tokens, PropertyParserState &state,
                            KRYS_MAYBE_UNUSED const PropertyShorthand &shorthand,
                            ShorthandResult &result) noexcept
  {
    krys_debug_assert(shorthand.Size() == 6);

    auto ConsumeImplicitGridAutoFlow = [](TokenRange &tokens,
                                          KeywordId flowDirection) -> Maybe<specified::GridAutoFlow>
    {
      // [ auto-flow && dense? ]
      bool autoFlow = ConsumeIdent<KeywordId::AutoFlow>(tokens).has_value();
      bool dense = ConsumeIdent<KeywordId::Dense>(tokens).has_value();
      if (!autoFlow && (!dense || !ConsumeIdent<KeywordId::AutoFlow>(tokens)))
      {
        return null;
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
      result.Add(PropertyId::GridAutoFlow, CreateGridShorthandAutoFlow(KeywordId::Row, false));
      result.Add(PropertyId::GridAutoColumns, CreateGridAutoTracksAuto());
      result.Add(PropertyId::GridAutoRows, CreateGridAutoTracksAuto());

      return true;
    }

    tokens = rangeCopy;

    Maybe<specified::GridTrackSizes> autoColumnsValue;
    Maybe<specified::GridTrackSizes> autoRowsValue;
    Maybe<specified::GridTemplateList> templateRows;
    Maybe<specified::GridTemplateList> templateColumns;
    Maybe<specified::GridAutoFlow> gridAutoFlow;

    if (tokens.Peek().KeywordId() == KeywordId::AutoFlow || tokens.Peek().KeywordId() == KeywordId::Dense)
    {
      // 2- [ auto-flow && dense? ] <grid-auto-rows>? / <grid-template-columns>
      gridAutoFlow = ConsumeImplicitGridAutoFlow(tokens, KeywordId::Row);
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
        autoRowsValue = Parse<specified::GridTrackSizes>(tokens, state);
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

      templateColumns = Parse<specified::GridTemplateList>(tokens, state);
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
      templateRows = Parse<specified::GridTemplateList>(tokens, state);
      if (!templateRows)
      {
        return false;
      }

      if (!ConsumeSlash(tokens) || tokens.IsAtEnd())
      {
        return false;
      }

      gridAutoFlow = ConsumeImplicitGridAutoFlow(tokens, KeywordId::Column);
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
        autoColumnsValue = Parse<specified::GridTrackSizes>(tokens, state);
        if (!autoColumnsValue)
        {
          return false;
        }
      }

      templateColumns = CreateGridTemplateValue(keywords::None {});
      autoRowsValue = CreateGridAutoTracksAuto();
    }

    // It can only be specified the explicit or the implicit grid properties in a single grid declaration.
    // The sub-properties not specified are set to their initial value, as normal for shorthands.
    result.Add(PropertyId::GridTemplateColumns, krys::move(templateColumns));
    result.Add(PropertyId::GridTemplateRows, krys::move(templateRows));
    result.Add(PropertyId::GridTemplateAreas, specified::GridTemplateAreas {keywords::None {}});
    result.Add(PropertyId::GridAutoFlow, krys::move(gridAutoFlow));
    result.Add(PropertyId::GridAutoColumns, krys::move(autoColumnsValue));
    result.Add(PropertyId::GridAutoRows, krys::move(autoRowsValue));

    return true;
  }

  bool ConsumeGridAreaShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                ShorthandResult &result) noexcept
  {
    auto rowStartValue = Parse<specified::GridLine>(tokens, state);
    if (!rowStartValue)
    {
      return false;
    }

    Maybe<specified::GridLine> columnStartValue;
    Maybe<specified::GridLine> rowEndValue;
    Maybe<specified::GridLine> columnEndValue;

    if (ConsumeSlash(tokens))
    {
      columnStartValue = Parse<specified::GridLine>(tokens, state);
      if (!columnStartValue)
      {
        return false;
      }

      if (ConsumeSlash(tokens))
      {
        rowEndValue = Parse<specified::GridLine>(tokens, state);
        if (!rowEndValue)
        {
          return false;
        }

        if (ConsumeSlash(tokens))
        {
          columnEndValue = Parse<specified::GridLine>(tokens, state);
          if (!columnEndValue)
          {
            return false;
          }
        }
      }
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

    result.Add(PropertyId::GridRowStart, krys::move(rowStartValue));
    result.Add(PropertyId::GridColumnStart, krys::move(columnStartValue));
    result.Add(PropertyId::GridRowEnd, krys::move(rowEndValue));
    result.Add(PropertyId::GridColumnEnd, krys::move(columnEndValue));

    return true;
  }
}
