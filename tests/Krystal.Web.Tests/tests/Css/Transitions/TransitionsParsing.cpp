#include "Krystal.Web/Css/Transitions/TransitionsParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Transitions/Specified/SingleTransitionProperty.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ConsumeToText;
  using css::tests::ParseToText;

  TEST_CASE("single-transition-property: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::SingleTransitionProperty>(u8"all") == "all");
    CHECK(ParseToText<specified::SingleTransitionProperty>(u8"opacity") == "opacity");
    CHECK(ParseToText<specified::SingleTransitionProperty>(u8"OPACITY") == "opacity");
    CHECK(ParseToText<specified::SingleTransitionProperty>(u8"not-a-property") == "not-a-property");

    CHECK(ParseToText<specified::SingleTransitionProperty>(u8"none") == "<null>");
    CHECK(ParseToText<specified::SingleTransitionProperty>(u8"inherit") == "<null>");
    CHECK(ParseToText<specified::SingleTransitionProperty>(u8"5") == "<null>");
  }

  TEST_CASE("single-transition-propertyOrNone: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"none", ConsumeSingleTransitionPropertyOrNone) == "none");
    CHECK(ConsumeToText(u8"width", ConsumeSingleTransitionPropertyOrNone) == "width");
    CHECK(ConsumeToText(u8"\"width\"", ConsumeSingleTransitionPropertyOrNone) == "<null>");
  }
}
