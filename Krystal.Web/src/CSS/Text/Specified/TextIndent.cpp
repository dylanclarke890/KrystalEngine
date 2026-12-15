#include "Krystal.Web/CSS/Text/Specified/TextIndent.hpp"
#include "Krystal.Web/CSS/Syntax/TokenRange.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Parsing/Ident.hpp"
#include "Krystal.Web/CSS/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/CSS/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::TextIndent> Parse<specified::TextIndent>::operator()(TokenRange &tokens,
                                                                        PropertyParserState &state,
                                                                        const NumberParsingOptions &) noexcept
  {
    using specified::TextIndent;
    using Length = specified::LengthPercentage<All>;

    auto copy = tokens;
    Maybe<Length> length;
    Maybe<keywords::Hanging> hanging;
    Maybe<keywords::EachLine> eachLine;
    while (!copy.IsAtEnd())
    {
      if (!hanging && parse_property::ConsumeIdent<KeywordId::Hanging>(copy))
      {
        hanging = keywords::Hanging {};
        continue;
      }
      if (!eachLine && parse_property::ConsumeIdent<KeywordId::EachLine>(copy))
      {
        eachLine = keywords::EachLine {};
        continue;
      }
      if (!length)
      {
        length = css::Parse<Length>(copy, state);
        if (length)
        {
          continue;
        }
      }
      break;
    }

    if (!length)
    {
      return null;
    }
    tokens = copy;
    if (!hanging && !eachLine)
    {
      return TextIndent {krys::move(*length)};
    }
    return TextIndent {CreateSpaceSeparated(krys::move(*length), hanging, eachLine)};
  }
}
