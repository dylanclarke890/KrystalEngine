#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web.Tests/CSS/ConsumerTestUtils.hpp"
#include "Krystal.Web/CSS/Color/ChannelKeywordParsing.hpp"
#include "Krystal.Web/CSS/Syntax/InputStream.hpp"
#include "Krystal.Web/CSS/Syntax/Tokenizer.hpp"
#include "Krystal.Web/CSS/Values/Computed/FunctionNotation.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/CSS/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/CSS/Values/Specified/Calc/Value.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/NoConversionDataRequiredTag.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("Parse(Number token)", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard};
    PropertyParserState state {.Context = context};

    Tokens tokens {u8"5  0.5"};
    auto range = tokens.Tokenizer.Tokens();
    auto number = css::Parse<css::specified::Number<All>>(range, state);
    REQUIRE(number);
    REQUIRE(number->GetLiteral());
    CHECK(number->GetLiteral()->Value == 5.0);

    // The whitespace after the token is consumed.
    CHECK(range.Peek().Type() == TokenType::Number);
    auto unit = css::Parse<css::specified::Number<ClosedUnitRange>>(range, state);
    REQUIRE(unit);
    CHECK(unit->GetLiteral()->Value == 0.5);
    CHECK(range.IsAtEnd());
  }

  TEST_CASE("Parse(range validation)", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard};
    PropertyParserState state {.Context = context};

    Tokens tokens {u8"2"};
    auto range = tokens.Tokenizer.Tokens();
    CHECK_FALSE(css::Parse<css::specified::Number<ClosedUnitRange>>(range, state));
    CHECK(range.Peek().Type() == TokenType::Number);
    CHECK(css::Parse<css::specified::Number<NonNegative>>(range, state));
  }

  TEST_CASE("Parse(unsupported tokens)", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard};
    PropertyParserState state {.Context = context};

    Tokens tokens {u8"auto 5px 5% \"5\""};
    auto range = tokens.Tokenizer.Tokens();
    CHECK_FALSE(css::Parse<css::specified::Number<All>>(range, state));
    range.DiscardIncludingWhitespace();
    CHECK_FALSE(css::Parse<css::specified::Number<All>>(range, state));
    range.DiscardIncludingWhitespace();
    CHECK_FALSE(css::Parse<css::specified::Number<All>>(range, state));
    range.DiscardIncludingWhitespace();
    CHECK_FALSE(css::Parse<css::specified::Number<All>>(range, state));
  }

  TEST_CASE("Parse(calc)", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard};
    PropertyParserState state {.Context = context};

    Tokens tokens {u8"calc(2 * 3) calc(1px) 7"};
    auto range = tokens.Tokenizer.Tokens();
    auto number = css::Parse<css::specified::Number<All>>(range, state);
    REQUIRE(number);
    REQUIRE(number->IsCalc());
    CHECK(number->GetCalc()->Calc().DoubleValue(NoConversionDataRequiredTag {}) == 6.0);

    // A failed calc() leaves the range untouched.
    CHECK_FALSE(css::Parse<css::specified::Number<All>>(range, state));
    CHECK(range.Peek().Type() == TokenType::Function);
    (void)range.ConsumeBlock();
    range.DiscardWhitespace();

    auto plain = css::Parse<css::specified::Number<All>>(range, state);
    REQUIRE(plain);
    CHECK(plain->GetLiteral()->Value == 7.0);
  }

  TEST_CASE("Parse(unitless angles)", "[CSS][Properties][Consumers]")
  {
    auto consume = [](utf8_stringview css, ParserMode mode, PropertyId property)
    {
      ParserContext context {mode};
      PropertyParserState state {.Context = context, .CurrentProperty = property};
      Tokens tokens {css};
      auto range = tokens.Tokenizer.Tokens();
      return css::Parse<css::specified::Angle<All>>(range, state).has_value();
    };

    CHECK(consume(u8"90deg", ParserMode::HTMLStandard, PropertyId::Width));
    CHECK_FALSE(consume(u8"0", ParserMode::HTMLStandard, PropertyId::Width));
    CHECK_FALSE(consume(u8"90", ParserMode::HTMLQuirks, PropertyId::Width));
    CHECK(consume(u8"90", ParserMode::SVGAttribute, PropertyId::Width));
  }

  TEST_CASE("Parse(symbols)", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard};
    PropertyParserState state {.Context = context};
    AllowedSymbols symbols {{{KeywordId::R, UnitType::Number}}};

    Tokens tokens {u8"r g"};
    auto range = tokens.Tokenizer.Tokens();
    auto symbol = css::Parse<css::specified::Number<All>, css::specified::ChannelKeyword>(
      range, state, {.Symbols = &symbols});
    REQUIRE(symbol);
    REQUIRE(std::holds_alternative<css::specified::ChannelKeyword>(*symbol));
    CHECK(std::get<css::specified::ChannelKeyword>(*symbol).Value == KeywordId::R);

    // Not in the table.
    CHECK_FALSE(css::Parse<css::specified::Number<All>, css::specified::ChannelKeyword>(
      range, state, {.Symbols = &symbols}));
    CHECK(range.Peek().KeywordId() == KeywordId::G);
  }

  TEST_CASE("Parse(lists, functions and identifiers)", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard};
    PropertyParserState state {.Context = context};

    Tokens list {u8"auto, foo, auto bar"};
    auto range = list.Tokenizer.Tokens();
    using Item = Variant<keywords::Auto, CustomIdentifier>;
    auto items = css::Parse<CommaSeparated<SmallList<Item, 0>>>(range, state);
    REQUIRE(items);
    CHECK(*items
          == CommaSeparated<SmallList<Item, 0>> {keywords::Auto {}, CustomIdentifier {u8"foo"},
                                                 keywords::Auto {}});
    CHECK(range.Peek().IdentCodePoints() == u8"bar");

    // A list that fails part of the way leaves the range where it was.
    Tokens partial {u8"auto, 5"};
    range = partial.Tokenizer.Tokens();
    CHECK_FALSE(css::Parse<CommaSeparated<SmallList<Item, 0>>>(range, state));
    CHECK(range.Peek().KeywordId() == KeywordId::Auto);

    Tokens functions {u8"add(5) add(5 6) calc(5)"};
    range = functions.Tokenizer.Tokens();
    using Add = computed::FunctionNotation<KeywordId::Add, css::specified::Integer<>>;
    auto add = css::Parse<Add>(range, state);
    REQUIRE(add);
    CHECK((*add)->GetLiteral()->Value == 5);
    CHECK_FALSE(css::Parse<Add>(range, state));
    (void)range.ConsumeBlock();
    range.DiscardWhitespace();
    CHECK_FALSE(css::Parse<Add>(range, state));

    Tokens strings {u8"'a' inherit"};
    range = strings.Tokenizer.Tokens();
    CHECK(css::Parse<CSSOMString>(range, state) == CSSOMString {u8"a"});
    CHECK_FALSE(css::Parse<CustomIdentifier>(range, state));
  }
}
