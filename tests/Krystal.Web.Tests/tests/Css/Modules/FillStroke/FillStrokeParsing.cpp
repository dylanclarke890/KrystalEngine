#include "Krystal.Web/Css/Modules/FillStroke/FillStrokeParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ConsumeToText;

  TEST_CASE("parse_property(ConsumeStrokeDasharray)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"none", ConsumeStrokeDasharray) == "none");
    CHECK(ConsumeToText(u8"5px", ConsumeStrokeDasharray) == "5px");
    CHECK(ConsumeToText(u8"5px, 10%", ConsumeStrokeDasharray) == "5px, 10%");
    CHECK(ConsumeToText(u8"1 2", ConsumeStrokeDasharray) == "1, 2");
    CHECK(ConsumeToText(u8"1 2, 3px", ConsumeStrokeDasharray) == "1, 2, 3px");

    // Unitless zero is a number here, not a length.
    CHECK(ConsumeToText(u8"0", ConsumeStrokeDasharray) == "0");

    CHECK(ConsumeToText(u8"-1", ConsumeStrokeDasharray) == "<null>");
    CHECK(ConsumeToText(u8"-1px", ConsumeStrokeDasharray) == "<null>");
    CHECK(ConsumeToText(u8"1,", ConsumeStrokeDasharray) == "<null>");
    CHECK(ConsumeToText(u8"1 none", ConsumeStrokeDasharray) == "<null>");
  }

  TEST_CASE("parse_property(ConsumeStrokeDasharray SVG attribute)", "[CSS][Properties][Consumers]")
  {
    // The length is parsed in standard mode even in an SVG attribute, so a unitless number is a number.
    ParserContext context {ParserMode::SVGAttribute};
    CHECK(ConsumeToText(u8"5 10", ConsumeStrokeDasharray, context) == "5, 10");
  }
}
