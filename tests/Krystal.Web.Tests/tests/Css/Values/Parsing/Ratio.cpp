#include "Krystal.Web/Css/Values/Parsing/Ratio.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Sizing/Specified/AspectRatio.hpp"
#include "Krystal.Web/Css/Values/Specified/Ratio.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ParseToText;
  using css::tests::Tokens;

  TEST_CASE("aspect-ratio: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::AspectRatio>(u8"16 / 9") == "16 / 9");
    CHECK(ParseToText<specified::AspectRatio>(u8"16/9") == "16 / 9");
    CHECK(ParseToText<specified::AspectRatio>(u8"2") == "2 / 1");
    CHECK(ParseToText<specified::AspectRatio>(u8"0 / 0") == "0 / 0");
    CHECK(ParseToText<specified::AspectRatio>(u8"calc(1 + 1) / 3") == "calc(2) / 3");

    CHECK(ParseToText<specified::AspectRatio>(u8"-1 / 2") == "<null>");
    CHECK(ParseToText<specified::AspectRatio>(u8"1 / -2") == "<null>");
    CHECK(ParseToText<specified::AspectRatio>(u8"1 /") == "<null>");
    CHECK(ParseToText<specified::AspectRatio>(u8"1px") == "<null>");

    CHECK(ParseToText<specified::AspectRatio>(u8"auto") == "auto");
    // Either order, serialised auto first.
    CHECK(ParseToText<specified::AspectRatio>(u8"16 / 9 auto") == "auto 16 / 9");
    CHECK(ParseToText<specified::AspectRatio>(u8"auto auto") == "<partial>");
  }

  TEST_CASE("ratio-with-both-numerator-and-denominator: parsing", "[CSS][Properties][Consumers]")
  {
    auto isRatio = [](utf8_stringview css)
    {
      ParserContext context {ParserMode::HTMLStandard};
      PropertyParserState state {.Context = context};
      Tokens tokens {css};
      auto range = tokens.Tokenizer.Tokens();
      return ConsumeRatioWithBothNumeratorAndDenominator(range, state).has_value();
    };
    CHECK(isRatio(u8"4 / 3"));
    CHECK_FALSE(isRatio(u8"4"));
  }

  TEST_CASE("ratio: parsing", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard};
    PropertyParserState state {.Context = context};

    // A failed ratio leaves the range untouched.
    Tokens tokens {u8"3 / foo"};
    auto range = tokens.Tokenizer.Tokens();
    CHECK_FALSE(Parse<specified::Ratio>(range, state));
    CHECK(range.Peek().Type() == TokenType::Number);

    Tokens single {u8"3 foo"};
    range = single.Tokenizer.Tokens();
    auto ratio = Parse<specified::Ratio>(range, state);
    REQUIRE(ratio);
    CHECK(range.Peek().Type() == TokenType::Ident);
  }
}
