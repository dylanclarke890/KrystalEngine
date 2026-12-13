#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Gaps/Specified/GapGutter.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("row-gap and column-gap: parsing", "[CSS][Gaps]")
  {
    CHECK(ParseToText<specified::GapGutter>(u8"normal") == "normal");
    CHECK(ParseToText<specified::GapGutter>(u8"10px") == "10px");
    CHECK(ParseToText<specified::GapGutter>(u8"5%") == "5%");
    CHECK(ParseToText<specified::GapGutter>(u8"-1px") == "<null>");
    CHECK(ParseToText<specified::GapGutter>(u8"auto") == "<null>");
  }
}
