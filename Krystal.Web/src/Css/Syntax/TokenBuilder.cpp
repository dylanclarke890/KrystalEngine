#include "Krystal.Web/Css/Syntax/TokenBuilder.hpp"
#include "Krystal.Core/Strings/Unicode.hpp"
#include "Krystal.Text/Encodings/Decode.hpp"
#include "Krystal.Web/Css/Syntax/NumericValue.hpp"
#include "Krystal.Web/Css/Values/Units/UnitInfo.hpp"
#include "Krystal.Web/Css/Values/Units/UnitType.hpp"
#include <cmath>

namespace krys::web::css
{
  Token TokenBuilder::CreateNumeric(double value, UnitType unit) noexcept
  {
    auto type = unit == UnitType::Number || unit == UnitType::Integer ? TokenType::Number
                : unit == UnitType::Percentage                        ? TokenType::Percentage
                                                                      : TokenType::Dimension;
    Token token(type);
    token.NumericValue(NumericValue {
      .Value = value,
      .Type = std::trunc(value) == value ? NumericValueType::Integer : NumericValueType::Number,
    });
    if (type == TokenType::Dimension)
    {
      auto name = UnitTypeString(unit);
      token.Unit(utf32_string(name.begin(), name.end()));
    }
    return token;
  }

  void TokenBuilder::AppendIdent(CSSOMStringView name) noexcept
  {
    _tokens.emplace_back(TokenType::Ident, text::Decode<text::UTF8>(name).Output);
  }

  void TokenBuilder::AppendNumeric(double value, UnitType unit) noexcept
  {
    _tokens.push_back(CreateNumeric(value, unit));
  }

  void TokenBuilder::AppendComma() noexcept
  {
    _tokens.emplace_back(TokenType::Comma);
  }

  void TokenBuilder::AppendSpace() noexcept
  {
    _tokens.emplace_back(TokenType::Whitespace).OriginalText(U" ");
  }

  void TokenBuilder::AppendOperator(char32 delimiter) noexcept
  {
    AppendSpace();
    _tokens.emplace_back(TokenType::Delim, delimiter);
    AppendSpace();
  }

  void TokenBuilder::OpenFunction(CSSOMStringView name) noexcept
  {
    _tokens.emplace_back(TokenType::Function, text::Decode<text::UTF8>(name).Output, BlockTokenType::Start);
  }

  void TokenBuilder::CloseFunction() noexcept
  {
    _tokens.emplace_back(TokenType::CloseParen, BlockTokenType::End);
  }
}
