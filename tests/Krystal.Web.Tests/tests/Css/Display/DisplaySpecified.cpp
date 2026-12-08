#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Display/Specified/Display.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("display: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::Display>(u8"none") == "none");
    CHECK(ParseToText<specified::Display>(u8"table-cell") == "table-cell");
    CHECK(ParseToText<specified::Display>(u8"list-item") == "list-item");
    CHECK(ParseToText<specified::Display>(u8"-webkit-box") == "<null>");

    // Two-value syntax maps to the short values.
    CHECK(ParseToText<specified::Display>(u8"block") == "block");
    CHECK(ParseToText<specified::Display>(u8"flow") == "block");
    CHECK(ParseToText<specified::Display>(u8"block flow") == "block");
    CHECK(ParseToText<specified::Display>(u8"inline") == "inline");
    CHECK(ParseToText<specified::Display>(u8"inline flex") == "inline-flex");
    CHECK(ParseToText<specified::Display>(u8"flow-root inline") == "inline-block");
    CHECK(ParseToText<specified::Display>(u8"grid") == "grid");
    CHECK(ParseToText<specified::Display>(u8"inline table") == "inline-table");
    CHECK(ParseToText<specified::Display>(u8"-webkit-inline-flex") == "<null>");
    CHECK(ParseToText<specified::Display>(u8"-webkit-flex") == "<null>");

    CHECK(ParseToText<specified::Display>(u8"block inline") == "<null>");
    CHECK(ParseToText<specified::Display>(u8"flex grid") == "<null>");
    CHECK(ParseToText<specified::Display>(u8"foo") == "<null>");
  }

  TEST_CASE("display ruby: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::Display>(u8"ruby") == "<null>");
    CHECK(ParseToText<specified::Display>(u8"ruby-text") == "<null>");

    ParserContext context {ParserMode::UASheet};
    CHECK(ParseToText<specified::Display>(u8"ruby", context) == "ruby");
    CHECK(ParseToText<specified::Display>(u8"inline ruby", context) == "ruby");
    CHECK(ParseToText<specified::Display>(u8"block ruby", context) == "block-ruby");
    CHECK(ParseToText<specified::Display>(u8"ruby-base", context) == "ruby-base");
  }

  TEST_CASE("display grid-lanes: parsing", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard};

    CHECK(ParseToText<specified::Display>(u8"grid-lanes", context) == "grid-lanes");
    CHECK(ParseToText<specified::Display>(u8"inline grid-lanes", context) == "inline-grid-lanes");
    CHECK(ParseToText<specified::Display>(u8"inline-grid-lanes", context) == "inline-grid-lanes");
  }
}
