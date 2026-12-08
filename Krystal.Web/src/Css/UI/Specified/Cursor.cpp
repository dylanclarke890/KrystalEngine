#include "Krystal.Web/Css/UI/Specified/Cursor.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Images/ImagesParsing.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/UI/Computed/CursorType.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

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
      Maybe<SpaceSeparated<Array<specified::Number<>, 2>>> hotSpot;
      if (auto x = css::Parse<specified::Number<>>(copy, state))
      {
        auto y = css::Parse<specified::Number<>>(copy, state);
        if (!y)
        {
          return null;
        }

        hotSpot = SpaceSeparated<Array<specified::Number<>, 2>> {krys::move(*x), krys::move(*y)};
      }

      images->push_back(
        specified::CursorImage {.Source = krys::move(*image), .HotSpot = krys::move(hotSpot)});
      if (!parse_property::ConsumeComma(copy))
      {
        return null;
      }
    }

    ValueId id = copy.Peek().ValueId();
    if (copy.Peek().Type() != TokenType::Ident || !FromValueId<computed::CursorType>(id))
    {
      return null;
    }

    copy.DiscardIncludingWhitespace();
    tokens = copy;
    return Cursor {.Images = krys::move(images), .Predefined = {id}};
  }
}
