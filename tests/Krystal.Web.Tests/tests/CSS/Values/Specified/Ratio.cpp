#include "Krystal.Web/CSS/Values/Specified/Ratio.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ConsumerTestUtils.hpp"
#include "Krystal.Web/CSS/Sizing/Specified/AspectRatio.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumberSerialisation.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("Ratio(defaults)", "[CSS][Primitives][Ratio]")
  {
    css::specified::Ratio ratio {2_css_number};

    CHECK(GetPart<0>(ratio) == 2_css_number);
    CHECK(GetPart<1>(ratio) == 1_css_number);
  }

  TEST_CASE("Ratio(equality)", "[CSS][Primitives][Ratio]")
  {
    CHECK(css::specified::Ratio {16_css_number, 9_css_number}
          == css::specified::Ratio {16_css_number, 9_css_number});
    CHECK(css::specified::Ratio {2_css_number} == css::specified::Ratio {2_css_number, 1_css_number});
    CHECK_FALSE(css::specified::Ratio {16_css_number, 9_css_number}
                == css::specified::Ratio {9_css_number, 16_css_number});
  }

  TEST_CASE("Ratio(Serialise)", "[CSS][Primitives][Ratio]")
  {
    CHECK(Serialise(css::specified::Ratio {16_css_number, 9_css_number}) == u8"16 / 9");
    CHECK(Serialise(css::specified::Ratio {1.5_css_number, 0.5_css_number}) == u8"1.5 / 0.5");
    // The denominator is always serialised, even when it was omitted.
    CHECK(Serialise(css::specified::Ratio {2_css_number}) == u8"2 / 1");
  }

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
