#include "Krystal.Web/Css/Fonts/Specified/Types/FontFamilyName.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/CSSOM/Markup.hpp"
#include "Krystal.Web/Css/CSSOM/ParserIdioms.hpp"
#include "Krystal.Web/Css/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Fonts/GenericFontFamilyNames.hpp"
#include "Krystal.Web/Css/Syntax/ParserMode.hpp"
#include "Krystal.Web/Css/Syntax/Parsing/UnicodeRange.hpp"
#include "Krystal.Web/Css/Syntax/Token.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Keywords/PlatformKeywords.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Graphics/Fonts/FontTaggedSettings.hpp"

namespace krys::web::css::traits
{
  void Serialise<specified::FontFamilyName>::operator()(StringBuilder &builder,
                                                        const specified::FontFamilyName &value) noexcept
  {
    builder.Append(SerialiseFontFamily(value.Value.ToString()));
  }
}

namespace krys::web::css::parse_property
{
  KRYS_NODISCARD static Maybe<CSSOMStringAtom> ConcatenateFamilyName(TokenRange &tokens) noexcept
  {
    StringBuilder builder;
    bool addedSpace = false;
    const Token &firstToken = tokens.Peek();
    while (tokens.Peek().Type() == TokenType::Ident)
    {
      if (!builder.IsEmpty())
      {
        builder.Append(u8' ');
        addedSpace = true;
      }
      builder.Append(tokens.ConsumeIncludingWhitespace().IdentCodePoints());
    }
    // <family-name> can't contain unquoted generic families
    if (!addedSpace
        && (!IsValidCustomIdentifier(firstToken.KeywordId())
            || GenericFontFamily(firstToken.KeywordId()) != null))
    {
      return null;
    }
    return CSSOMStringAtom {krys::move(builder)};
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::FontFamilyName>
    Parse<specified::FontFamilyName>::operator()(TokenRange &tokens, PropertyParserState &,
                                                 const NumberParsingOptions &) noexcept
  {
    if (tokens.Peek().Type() == TokenType::String)
    {
      return specified::FontFamilyName {
        CSSOMStringAtom {tokens.ConsumeIncludingWhitespace().IdentCodePoints()}};
    }
    if (tokens.Peek().Type() != TokenType::Ident)
    {
      return null;
    }
    auto copy = tokens;
    auto name = parse_property::ConcatenateFamilyName(copy);
    if (!name)
    {
      return null;
    }
    tokens = copy;
    return specified::FontFamilyName {krys::move(*name)};
  }
}
