#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ConsumerTestUtils.hpp"
#include "Krystal.Web/CSS/ColorAdjust/Specified/ColorScheme.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("color-scheme: parsing", "[CSS][Properties][Consumers][ColorScheme]")
  {
    CHECK(ParseToText<specified::ColorScheme>(u8"normal") == "normal");
    CHECK(ParseToText<specified::ColorScheme>(u8"light dark") == "light dark");
    CHECK(ParseToText<specified::ColorScheme>(u8"only light") == "light only");
    CHECK(ParseToText<specified::ColorScheme>(u8"dark only") == "dark only");
    CHECK(ParseToText<specified::ColorScheme>(u8"my-scheme") == "my-scheme");
    CHECK(ParseToText<specified::ColorScheme>(u8"LIGHT") == "light");

    // `normal` must be alone, `only` must be first or last and needs at least one scheme.
    CHECK(ParseToText<specified::ColorScheme>(u8"normal light") == "<partial>");
    CHECK(ParseToText<specified::ColorScheme>(u8"light normal") == "<partial>");
    CHECK(ParseToText<specified::ColorScheme>(u8"only") == "<null>");
    CHECK(ParseToText<specified::ColorScheme>(u8"only light only") == "<partial>");
    CHECK(ParseToText<specified::ColorScheme>(u8"light only dark") == "<partial>");
    CHECK(ParseToText<specified::ColorScheme>(u8"light, dark") == "<partial>");
    CHECK(ParseToText<specified::ColorScheme>(u8"light inherit") == "<partial>");
  }
}
