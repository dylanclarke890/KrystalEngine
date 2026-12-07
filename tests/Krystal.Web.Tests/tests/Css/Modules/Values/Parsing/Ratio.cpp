#include "Krystal.Web/Css/Modules/Values/Parsing/Ratio.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Sizing/SizingParsing.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Specified/AspectRatio.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Ratio.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ConsumeToText;
  using css::tests::Tokens;

  TEST_CASE("parse_property(ConsumeAspectRatio)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"16 / 9", ConsumeAspectRatio) == "16 / 9");
    CHECK(ConsumeToText(u8"16/9", ConsumeAspectRatio) == "16 / 9");
    CHECK(ConsumeToText(u8"2", ConsumeAspectRatio) == "2 / 1");
    CHECK(ConsumeToText(u8"0 / 0", ConsumeAspectRatio) == "0 / 0");
    CHECK(ConsumeToText(u8"calc(1 + 1) / 3", ConsumeAspectRatio) == "calc(2) / 3");

    CHECK(ConsumeToText(u8"-1 / 2", ConsumeAspectRatio) == "<null>");
    CHECK(ConsumeToText(u8"1 / -2", ConsumeAspectRatio) == "<null>");
    CHECK(ConsumeToText(u8"1 /", ConsumeAspectRatio) == "<null>");
    CHECK(ConsumeToText(u8"1px", ConsumeAspectRatio) == "<null>");

    CHECK(ConsumeToText(u8"auto", ConsumeAspectRatio) == "auto");
    // Either order, serialised auto first.
    CHECK(ConsumeToText(u8"16 / 9 auto", ConsumeAspectRatio) == "auto 16 / 9");
    CHECK(ConsumeToText(u8"auto auto", ConsumeAspectRatio) == "<partial>");
  }

  TEST_CASE("parse_property(ConsumeUnresolvedRatioWithBothNumeratorAndDenominator)",
            "[CSS][Properties][Consumers]")
  {
    auto isRatio = [](utf8_stringview css)
    {
      ParserContext context {ParserMode::HTMLStandard};
      PropertyParserState state {.Context = context};
      Tokens tokens {css};
      auto range = tokens.Tokenizer.Tokens();
      return ConsumeUnresolvedRatioWithBothNumeratorAndDenominator(range, state).has_value();
    };
    CHECK(isRatio(u8"4 / 3"));
    CHECK_FALSE(isRatio(u8"4"));
  }

  TEST_CASE("parse_property(ConsumeUnresolvedRatio)", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard};
    PropertyParserState state {.Context = context};

    // A failed ratio leaves the range untouched.
    Tokens tokens {u8"3 / foo"};
    auto range = tokens.Tokenizer.Tokens();
    CHECK_FALSE(ConsumeUnresolvedRatio(range, state));
    CHECK(range.Peek().Type() == TokenType::Number);

    Tokens single {u8"3 foo"};
    range = single.Tokenizer.Tokens();
    auto ratio = ConsumeUnresolvedRatio(range, state);
    REQUIRE(ratio);
    CHECK(range.Peek().Type() == TokenType::Ident);
  }
}
