#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/FillStroke/Specified/StrokeDasharray.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("stroke-dasharray: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::StrokeDasharray>(u8"none") == "none");
    CHECK(ParseToText<specified::StrokeDasharray>(u8"5px") == "5px");
    CHECK(ParseToText<specified::StrokeDasharray>(u8"5px, 10%") == "5px, 10%");
    CHECK(ParseToText<specified::StrokeDasharray>(u8"1 2") == "1, 2");
    CHECK(ParseToText<specified::StrokeDasharray>(u8"1 2, 3px") == "1, 2, 3px");

    // Unitless zero is a number here, not a length.
    CHECK(ParseToText<specified::StrokeDasharray>(u8"0") == "0");

    CHECK(ParseToText<specified::StrokeDasharray>(u8"-1") == "<null>");
    CHECK(ParseToText<specified::StrokeDasharray>(u8"-1px") == "<null>");
    CHECK(ParseToText<specified::StrokeDasharray>(u8"1,") == "<null>");
    CHECK(ParseToText<specified::StrokeDasharray>(u8"1 none") == "<null>");
  }

  TEST_CASE("stroke-dasharray SVG attribute: parsing", "[CSS][Properties][Consumers]")
  {
    // The length is parsed in standard mode even in an SVG attribute, so a unitless number is a number.
    ParserContext context {ParserMode::SVGAttribute};
    CHECK(ParseToText<specified::StrokeDasharray>(u8"5 10", context) == "5, 10");
  }
}
