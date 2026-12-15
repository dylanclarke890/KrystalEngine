#include "Krystal.Web/CSS/UI/Specified/Cursor.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/Images/ImagesParsing.hpp"
#include "Krystal.Web/CSS/Syntax/TokenRange.hpp"
#include "Krystal.Web/CSS/UI/Computed/CursorType.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/CSS/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/CSS/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::traits
{
  void Serialise<specified::Cursor>::operator()(StringBuilder &builder,
                                                const specified::Cursor &value) noexcept
  {
    for (const auto &image : value.Images)
    {
      css::Serialise(builder, image);
      builder.Append(u8", ");
    }
    css::Serialise(builder, value.Predefined);
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::Cursor> Parse<specified::Cursor>::operator()(TokenRange &tokens,
                                                                PropertyParserState &state,
                                                                const NumberParsingOptions &) noexcept
  {
    using specified::Cursor;

    auto copy = tokens;
    CommaSeparated<SmallList<specified::CursorImage, 0>> images;
    while (auto image = parse_property::ConsumeImage(
             copy, state,
             {parse_property::AllowedImageType::UrlFunction, parse_property::AllowedImageType::ImageSet}))
    {
      Maybe<SpaceSeparated<specified::CursorHotSpot>> hotSpot;
      if (auto x = css::Parse<specified::Number<>>(copy, state))
      {
        auto y = css::Parse<specified::Number<>>(copy, state);
        if (!y)
        {
          return null;
        }

        hotSpot = SpaceSeparated<specified::CursorHotSpot> {krys::move(*x), krys::move(*y)};
      }

      images->push_back(specified::CursorImage {krys::move(*image), krys::move(hotSpot)});
      if (!parse_property::ConsumeComma(copy))
      {
        return null;
      }
    }

    KeywordId id = copy.Peek().KeywordId();
    if (copy.Peek().Type() != TokenType::Ident || !FromKeywordId<computed::CursorType>(id))
    {
      return null;
    }

    copy.DiscardIncludingWhitespace();
    tokens = copy;
    return Cursor {.Images = krys::move(images), .Predefined = {id}};
  }
}
