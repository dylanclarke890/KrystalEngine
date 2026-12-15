#include "Krystal.Web/CSS/Fonts/Specified/Types/FontFamilyName.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/CSSOM/Markup.hpp"
#include "Krystal.Web/CSS/CSSOM/ParserIdioms.hpp"
#include "Krystal.Web/CSS/Fonts/FontsParsing.hpp"
#include "Krystal.Web/CSS/Fonts/GenericFontFamilyNames.hpp"
#include "Krystal.Web/CSS/Syntax/ParserMode.hpp"
#include "Krystal.Web/CSS/Syntax/Parsing/UnicodeRange.hpp"
#include "Krystal.Web/CSS/Syntax/Token.hpp"
#include "Krystal.Web/CSS/Syntax/TokenRange.hpp"
#include "Krystal.Web/CSS/Values/Keywords/PlatformKeywords.hpp"
#include "Krystal.Web/CSS/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/CSS/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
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
