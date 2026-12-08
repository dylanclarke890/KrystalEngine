#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Color/ChannelKeywordConsumer.hpp"
#include "Krystal.Web/Css/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Values/Internals/NoConversionDataRequiredTag.hpp"
#include "Krystal.Web/Css/Values/Parsing/SpecifiedDefinitions.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/Value.hpp"

namespace krys::web::css::tests
{
  using parse_property::ConsumeSpecified;

  TEST_CASE("SpecifiedConsumer(Number token)", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard};
    PropertyParserState state {.Context = context};

    Tokens tokens {u8"5  0.5"};
    auto range = tokens.Tokenizer.Tokens();
    auto number = ConsumeSpecified<css::specified::Number<All>>(range, state);
    REQUIRE(number);
    REQUIRE(number->GetLiteral());
    CHECK(number->GetLiteral()->Value == 5.0);

    // The whitespace after the token is consumed.
    CHECK(range.Peek().Type() == TokenType::Number);
    auto unit = ConsumeSpecified<css::specified::Number<ClosedUnitRange>>(range, state);
    REQUIRE(unit);
    CHECK(unit->GetLiteral()->Value == 0.5);
    CHECK(range.IsAtEnd());
  }

  TEST_CASE("SpecifiedConsumer(range validation)", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard};
    PropertyParserState state {.Context = context};

    Tokens tokens {u8"2"};
    auto range = tokens.Tokenizer.Tokens();
    CHECK_FALSE(ConsumeSpecified<css::specified::Number<ClosedUnitRange>>(range, state));
    CHECK(range.Peek().Type() == TokenType::Number);
    CHECK(ConsumeSpecified<css::specified::Number<NonNegative>>(range, state));
  }

  TEST_CASE("SpecifiedConsumer(unsupported tokens)", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard};
    PropertyParserState state {.Context = context};

    Tokens tokens {u8"auto 5px 5% \"5\""};
    auto range = tokens.Tokenizer.Tokens();
    CHECK_FALSE(ConsumeSpecified<css::specified::Number<All>>(range, state));
    range.DiscardIncludingWhitespace();
    CHECK_FALSE(ConsumeSpecified<css::specified::Number<All>>(range, state));
    range.DiscardIncludingWhitespace();
    CHECK_FALSE(ConsumeSpecified<css::specified::Number<All>>(range, state));
    range.DiscardIncludingWhitespace();
    CHECK_FALSE(ConsumeSpecified<css::specified::Number<All>>(range, state));
  }

  TEST_CASE("SpecifiedConsumer(calc)", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard};
    PropertyParserState state {.Context = context};

    Tokens tokens {u8"calc(2 * 3) calc(1px) 7"};
    auto range = tokens.Tokenizer.Tokens();
    auto number = ConsumeSpecified<css::specified::Number<All>>(range, state);
    REQUIRE(number);
    REQUIRE(number->IsCalc());
    CHECK(number->GetCalc()->Calc().DoubleValue(NoConversionDataRequiredTag {}) == 6.0);

    // A failed calc() leaves the range untouched.
    CHECK_FALSE(ConsumeSpecified<css::specified::Number<All>>(range, state));
    CHECK(range.Peek().Type() == TokenType::Function);
    (void)range.ConsumeBlock();
    range.DiscardWhitespace();

    auto plain = ConsumeSpecified<css::specified::Number<All>>(range, state);
    REQUIRE(plain);
    CHECK(plain->GetLiteral()->Value == 7.0);
  }

  TEST_CASE("SpecifiedConsumer(unitless angles)", "[CSS][Properties][Consumers]")
  {
    auto consume = [](utf8_stringview css, ParserMode mode, PropertyId property)
    {
      ParserContext context {mode};
      PropertyParserState state {.Context = context, .CurrentProperty = property};
      Tokens tokens {css};
      auto range = tokens.Tokenizer.Tokens();
      return ConsumeSpecified<css::specified::Angle<All>>(range, state).has_value();
    };

    CHECK(consume(u8"90deg", ParserMode::HTMLStandard, PropertyId::Width));
    CHECK_FALSE(consume(u8"0", ParserMode::HTMLStandard, PropertyId::Width));
    CHECK_FALSE(consume(u8"90", ParserMode::HTMLQuirks, PropertyId::Width));
    CHECK(consume(u8"90", ParserMode::SVGAttribute, PropertyId::Width));
  }

  TEST_CASE("SpecifiedConsumer(symbols)", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard};
    PropertyParserState state {.Context = context};
    AllowedSymbols symbols {{{ValueId::R, UnitType::Number}}};

    Tokens tokens {u8"r g"};
    auto range = tokens.Tokenizer.Tokens();
    auto symbol = ConsumeSpecified<css::specified::Number<All>, css::specified::ChannelKeyword>(range, state,
                                                                                                {}, symbols);
    REQUIRE(symbol);
    REQUIRE(std::holds_alternative<css::specified::ChannelKeyword>(*symbol));
    CHECK(std::get<css::specified::ChannelKeyword>(*symbol).Value == ValueId::R);

    // Not in the table.
    CHECK_FALSE(ConsumeSpecified<css::specified::Number<All>, css::specified::ChannelKeyword>(range, state,
                                                                                              {}, symbols));
    CHECK(range.Peek().ValueId() == ValueId::G);
  }
}
