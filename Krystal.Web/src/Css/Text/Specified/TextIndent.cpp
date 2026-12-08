#include "Krystal.Web/Css/Text/Specified/TextIndent.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::TextIndent> Parse<specified::TextIndent>::operator()(TokenRange &tokens,
                                                                        PropertyParserState &state,
                                                                        const NumberParsingOptions &) noexcept
  {
    using specified::TextIndent;
    using specified::TextIndentLength;

    auto copy = tokens;
    Maybe<TextIndentLength> length;
    Maybe<keywords::Hanging> hanging;
    Maybe<keywords::EachLine> eachLine;
    while (!copy.IsAtEnd())
    {
      if (!hanging && parse_property::ConsumeIdent<ValueId::Hanging>(copy))
      {
        hanging = keywords::Hanging {};
        continue;
      }
      if (!eachLine && parse_property::ConsumeIdent<ValueId::EachLine>(copy))
      {
        eachLine = keywords::EachLine {};
        continue;
      }
      if (!length)
      {
        length = css::Parse<TextIndentLength>(copy, state);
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
