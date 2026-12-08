#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Scrollbars/Specified/ScrollbarColor.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("scrollbar-color: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::ScrollbarColor>(u8"auto") == "auto");
    CHECK(ParseToText<specified::ScrollbarColor>(u8"red blue") == "red blue");

    // The pair doesn't coalesce, even when the colours match.
    CHECK(ParseToText<specified::ScrollbarColor>(u8"red red") == "red red");

    CHECK(ParseToText<specified::ScrollbarColor>(u8"red") == "<null>");
    CHECK(ParseToText<specified::ScrollbarColor>(u8"auto red") == "<partial>");
  }
}
