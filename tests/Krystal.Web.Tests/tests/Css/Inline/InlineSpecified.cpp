#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Inline/Specified/LineFitEdge.hpp"
#include "Krystal.Web/Css/Inline/Specified/TextBoxEdge.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("line-fit-edge: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::LineFitEdge>(u8"leading") == "leading");
    CHECK(ParseToText<specified::LineFitEdge>(u8"text") == "text");
    CHECK(ParseToText<specified::LineFitEdge>(u8"cap alphabetic") == "cap alphabetic");
    CHECK(ParseToText<specified::LineFitEdge>(u8"ideographic ideographic-ink")
          == "ideographic ideographic-ink");

    // The second keyword is dropped when it's the one that would be assumed.
    CHECK(ParseToText<specified::LineFitEdge>(u8"text text") == "text");
    CHECK(ParseToText<specified::LineFitEdge>(u8"cap text") == "cap");
    CHECK(ParseToText<specified::LineFitEdge>(u8"ex text") == "ex");
    CHECK(ParseToText<specified::LineFitEdge>(u8"ideographic ideographic") == "ideographic");

    CHECK(ParseToText<specified::LineFitEdge>(u8"alphabetic") == "<null>");
    CHECK(ParseToText<specified::LineFitEdge>(u8"auto") == "<null>");
    CHECK(ParseToText<specified::LineFitEdge>(u8"text cap") == "<partial>");
  }

  TEST_CASE("text-box-edge: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::TextBoxEdge>(u8"auto") == "auto");
    CHECK(ParseToText<specified::TextBoxEdge>(u8"cap alphabetic") == "cap alphabetic");
    CHECK(ParseToText<specified::TextBoxEdge>(u8"leading") == "<null>");
  }
}
