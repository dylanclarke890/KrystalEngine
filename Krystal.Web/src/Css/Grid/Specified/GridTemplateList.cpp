#include "Krystal.Web/Css/Grid/Specified/GridTemplateList.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Text/Encodings/Decode.hpp"
#include "Krystal.Text/Encodings/Encode.hpp"
#include "Krystal.Text/Encodings/UTF.hpp"
#include "Krystal.Web/Css/Grid/Computed/GridPosition.hpp"
#include "Krystal.Web/Css/Grid/GridParsing.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::traits
{
  void Serialise<specified::GridLineNames>::operator()(StringBuilder &builder,
                                                       const specified::GridLineNames &value) noexcept
  {
    builder.Append(u8'[');
    css::Serialise(builder, value.Names);
    builder.Append(u8']');
  }
}

namespace krys::web::css::parse_property
{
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

  /// @brief What a track list has had so far, which decides what else it may have.
  struct GridTrackListState
  {
    bool HasAutoRepeat = false;
    bool AllTracksAreFixedSized = true;
  };

  using GridRepeatInteger = css::specified::Integer<Positive>;

  /// @brief Consumes `repeat()`: of tracks and their lines' names, or in a subgrid only of lines' names.
  KRYS_NODISCARD static Maybe<css::specified::GridRepeatFunction>
    ConsumeGridRepeatFunction(TokenRange &tokens, PropertyParserState &state, bool isSubgrid,
                              GridTrackListState &list) noexcept
  {
    TokenRange args = ConsumeFunction(tokens);
    auto count = Parse<GridRepeatInteger, keywords::AutoFill, keywords::AutoFit>(args, state);
    if (!count || !ConsumeComma(args) || (isSubgrid && krys::HoldsAlternative<keywords::AutoFit>(*count)))
    {
      return null;
    }
    if (!krys::HoldsAlternative<GridRepeatInteger>(*count) && std::exchange(list.HasAutoRepeat, true))
    {
      return null;
    }

    SpaceSeparated<SmallList<css::specified::GridRepeatItem, 0>> items;
    size_t lineCount = 1uz;
    if (isSubgrid)
    {
      do
      {
        auto lineNames = Parse<css::specified::GridLineNames>(args, state);
        if (!lineNames)
        {
          return null;
        }
        items->push_back(krys::move(*lineNames));
      } while (!args.IsAtEnd());
    }
    else
    {
      if (auto lineNames = ConsumeNonEmptyLineNames(args, state))
      {
        items->push_back(krys::move(*lineNames));
      }
      size_t trackCount = 0uz;
      while (!args.IsAtEnd())
      {
        auto trackSize = Parse<css::specified::GridTrackSize>(args, state);
        if (!trackSize)
        {
          return null;
        }
        list.AllTracksAreFixedSized = list.AllTracksAreFixedSized && IsGridTrackFixedSized(*trackSize);
        items->push_back(krys::move(*trackSize));
        ++trackCount;
        if (auto lineNames = ConsumeNonEmptyLineNames(args, state))
        {
          items->push_back(krys::move(*lineNames));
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
      if (auto literal = integer->GetLiteral(); literal && literal->Value > maxRepetitions)
      {
        *count = GridRepeatInteger {GridRepeatInteger::Literal {maxRepetitions}};
      }
    }
    return css::specified::GridRepeatFunction {.Parameters = {krys::move(*count), krys::move(items)}};
  }

  /// @brief Consumes a `<track-list>` or `<auto-track-list>`.
  KRYS_NODISCARD static Maybe<css::specified::GridTrackList>
    ConsumeGridTrackList(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    css::specified::GridTrackList tracks;
    GridTrackListState list;
    if (auto lineNames = ConsumeNonEmptyLineNames(tokens, state))
    {
      tracks->push_back(krys::move(*lineNames));
    }
    do
    {
      if (tokens.Peek().FunctionId() == ValueId::Repeat)
      {
        auto repeat = ConsumeGridRepeatFunction(tokens, state, false, list);
        if (!repeat)
        {
          return null;
        }
        tracks->push_back(krys::move(*repeat));
      }
      else if (auto size = Parse<css::specified::GridTrackSize>(tokens, state))
      {
        list.AllTracksAreFixedSized = list.AllTracksAreFixedSized && IsGridTrackFixedSized(*size);
        tracks->push_back(krys::move(*size));
      }
      else
      {
        return null;
      }
      if (list.HasAutoRepeat && !list.AllTracksAreFixedSized)
      {
        return null;
      }
      if (auto lineNames = ConsumeNonEmptyLineNames(tokens, state))
      {
        tracks->push_back(krys::move(*lineNames));
      }
    } while (!tokens.IsAtEnd() && tokens.Peek().Type() != TokenType::Delim);
    return tracks;
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::GridTemplateList>
    Parse<specified::GridTemplateList>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                   const NumberParsingOptions &) noexcept
  {
    auto copy = tokens;
    auto create = [&](auto value) -> Maybe<specified::GridTemplateList>
    {
      tokens = copy;
      return specified::GridTemplateList {krys::move(value)};
    };

    if (parse_property::ConsumeIdent<ValueId::None>(copy))
    {
      return create(keywords::None {});
    }

    if (parse_property::ConsumeIdent<ValueId::Subgrid>(copy))
    {
      specified::GridTrackList lines;
      parse_property::GridTrackListState list;
      while (!copy.IsAtEnd() && copy.Peek().Type() != TokenType::Delim)
      {
        if (copy.Peek().FunctionId() == ValueId::Repeat)
        {
          auto repeat = parse_property::ConsumeGridRepeatFunction(copy, state, true, list);
          if (!repeat)
          {
            return null;
          }
          lines->push_back(krys::move(*repeat));
        }
        else if (auto lineNames = css::Parse<specified::GridLineNames>(copy, state))
        {
          lines->push_back(krys::move(*lineNames));
        }
        else
        {
          return null;
        }
      }
      if (lines.empty())
      {
        return create(keywords::Subgrid {});
      }
      return create(specified::GridSubgrid {keywords::Subgrid {}, krys::move(lines)});
    }

    auto tracks = parse_property::ConsumeGridTrackList(copy, state);
    return tracks ? create(krys::move(*tracks)) : null;
  }

  Maybe<specified::GridLineNames>
    Parse<specified::GridLineNames>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                const NumberParsingOptions &) noexcept
  {
    auto copy = tokens;
    if (copy.ConsumeIncludingWhitespace().Type() != TokenType::OpenSquare)
    {
      return null;
    }

    specified::GridLineNames lineNames;
    while (auto name = parse_property::ConsumeGridLineName(copy, state))
    {
      lineNames.Names->push_back(krys::move(*name));
    }
    if (copy.ConsumeIncludingWhitespace().Type() != TokenType::CloseSquare)
    {
      return null;
    }

    tokens = copy;
    return lineNames;
  }
}
