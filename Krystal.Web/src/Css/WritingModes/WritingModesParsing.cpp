#include "Krystal.Web/Css/WritingModes/WritingModesParsing.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Values/Parsing/SpecifiedDefinitions.hpp"
#include "Krystal.Web/Css/Values/Specified/SharedNumbers.hpp"
#include "Krystal.Web/Css/Values/Units/UnitInfo.hpp"
#include "Krystal.Web/Css/Values/Units/UnitType.hpp"

namespace krys::web::css::parse_property
{
  /// @brief The `text-orientation` a `glyph-orientation-vertical` of @p token is, or `ValueId::Invalid`.
  KRYS_NODISCARD static ValueId TextOrientationForGlyphOrientation(const Token &token) noexcept
  {
    if (token.ValueId() == ValueId::Auto)
    {
      return ValueId::Mixed;
    }

    bool isAngle = token.Type() == TokenType::Number
                   || (token.Type() == TokenType::Dimension && ParseUnitType(token.Unit()) == UnitType::deg);
    if (isAngle && token.NumericValue() == 0.0)
    {
      return ValueId::Upright;
    }
    if (isAngle && token.NumericValue() == 90.0)
    {
      return ValueId::Sideways;
    }
    return ValueId::Invalid;
  }

  bool ConsumeGlyphOrientationVerticalShorthand(TokenRange &tokens, PropertyParserState &state,
                                                const PropertyShorthand &,
                                                PropertyParserResult &result) noexcept
  {
    auto value = TextOrientationForGlyphOrientation(tokens.ConsumeIncludingWhitespace());
    if (value == ValueId::Invalid || !tokens.IsAtEnd())
    {
      return false;
    }

    result.AddPropertyForCurrentShorthand(
      state, PropertyId::TextOrientation,
      PropertyParsing::CreateKeywordProperty(PropertyId::TextOrientation, value));
    return true;
  }
}
