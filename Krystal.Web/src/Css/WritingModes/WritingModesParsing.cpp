#include "Krystal.Web/Css/WritingModes/WritingModesParsing.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/ShorthandResult.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumericVariant.hpp"
#include "Krystal.Web/Css/Values/Units/UnitInfo.hpp"
#include "Krystal.Web/Css/Values/Units/UnitType.hpp"

namespace krys::web::css::parse_property
{
  /// @brief The `text-orientation` a `glyph-orientation-vertical` of @p token is, or `KeywordId::Invalid`.
  KRYS_NODISCARD static KeywordId TextOrientationForGlyphOrientation(const Token &token) noexcept
  {
    if (token.KeywordId() == KeywordId::Auto)
    {
      return KeywordId::Mixed;
    }

    bool isAngle = token.Type() == TokenType::Number
                   || (token.Type() == TokenType::Dimension && ParseUnitType(token.Unit()) == UnitType::deg);
    if (isAngle && token.NumericValue() == 0.0)
    {
      return KeywordId::Upright;
    }
    if (isAngle && token.NumericValue() == 90.0)
    {
      return KeywordId::Sideways;
    }
    return KeywordId::Invalid;
  }

  bool ConsumeGlyphOrientationVerticalShorthand(TokenRange &tokens, PropertyParserState &,
                                                const PropertyShorthand &, ShorthandResult &result) noexcept
  {
    auto value = TextOrientationForGlyphOrientation(tokens.ConsumeIncludingWhitespace());
    if (value == KeywordId::Invalid)
    {
      return false;
    }

    result.Add(PropertyId::TextOrientation,
               PropertyParsing::CreateKeywordProperty(PropertyId::TextOrientation, value));
    return true;
  }
}
