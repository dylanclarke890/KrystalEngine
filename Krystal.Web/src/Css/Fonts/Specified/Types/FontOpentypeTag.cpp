#include "Krystal.Web/Css/Fonts/Specified/Types/FontOpentypeTag.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Fonts/GenericFontFamilyNames.hpp"
#include "Krystal.Web/Css/Syntax/ParserMode.hpp"
#include "Krystal.Web/Css/Syntax/Parsing/UnicodeRange.hpp"
#include "Krystal.Web/Css/Syntax/Token.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Keywords/PlatformKeywords.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Graphics/Fonts/FontTaggedSettings.hpp"

namespace krys::web::css::traits
{
  void Serialise<specified::FontOpentypeTag>::operator()(StringBuilder &builder,
                                                         const specified::FontOpentypeTag &value) noexcept
  {
    builder.Append(u8'"');
    for (auto character : value.Value)
    {
      builder.Append(static_cast<char8>(character));
    }
    builder.Append(u8'"');
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::FontOpentypeTag>
    Parse<specified::FontOpentypeTag>::operator()(TokenRange &tokens, PropertyParserState &,
                                                  const NumberParsingOptions &) noexcept
  {
    text::FontTag tag;

    const auto &token = tokens.Peek();
    if (token.Type() != TokenType::String)
    {
      return null;
    }
    auto value = token.IdentCodePoints();
    if (value.size() != tag.size())
    {
      return null;
    }

    for (size_t i = 0; i < tag.size(); ++i)
    {
      // Limits the range of characters to 0x20-0x7E, following the tag name rules defined in the OpenType
      // specification.
      auto character = value[i];
      if (character < 0x20 || character > 0x7E)
      {
        return null;
      }

      tag[i] = static_cast<char>(character);
    }

    tokens.DiscardIncludingWhitespace();

    return specified::FontOpentypeTag {tag};
  }
}
