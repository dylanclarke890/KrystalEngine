#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/ScrollSnap/Specified/ScrollSnapType.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("scroll-snap-type: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::ScrollSnapType>(u8"none") == "none");
    CHECK(ParseToText<specified::ScrollSnapType>(u8"x") == "x");
    CHECK(ParseToText<specified::ScrollSnapType>(u8"both mandatory") == "both mandatory");

    // The initial strictness isn't kept.
    CHECK(ParseToText<specified::ScrollSnapType>(u8"block proximity") == "block");

    CHECK(ParseToText<specified::ScrollSnapType>(u8"mandatory") == "<null>");
    CHECK(ParseToText<specified::ScrollSnapType>(u8"none mandatory") == "<partial>");
  }
}
