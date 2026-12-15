#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ConsumerTestUtils.hpp"
#include "Krystal.Web/CSS/Gaps/Specified/GapGutter.hpp"
#include "Krystal.Web/CSS/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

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
