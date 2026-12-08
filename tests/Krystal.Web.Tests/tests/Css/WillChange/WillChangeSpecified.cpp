#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/WillChange/Specified/WillChange.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("will-change: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::WillChange>(u8"auto") == "auto");
    CHECK(ParseToText<specified::WillChange>(u8"contents") == "contents");
    CHECK(ParseToText<specified::WillChange>(u8"scroll-position, opacity") == "scroll-position, opacity");
    CHECK(ParseToText<specified::WillChange>(u8"Transform") == "transform");

    // Unknown identifiers are kept.
    CHECK(ParseToText<specified::WillChange>(u8"opacity, not-a-property") == "opacity, not-a-property");

    CHECK(ParseToText<specified::WillChange>(u8"will-change") == "<null>");
    CHECK(ParseToText<specified::WillChange>(u8"opacity, auto") == "<null>");
    CHECK(ParseToText<specified::WillChange>(u8"none") == "<null>");
    CHECK(ParseToText<specified::WillChange>(u8"all") == "<null>");
    CHECK(ParseToText<specified::WillChange>(u8"opacity,") == "<null>");
    CHECK(ParseToText<specified::WillChange>(u8"opacity transform") == "<partial>");
    CHECK(ParseToText<specified::WillChange>(u8"opacity, 5") == "<null>");
    CHECK(ParseToText<specified::WillChange>(u8"inherit") == "<null>");
  }
}
