#include "Krystal.Web/Css/Borders/BordersParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Borders/Specified/BorderImageOutset.hpp"
#include "Krystal.Web/Css/Borders/Specified/BorderImageRepeat.hpp"
#include "Krystal.Web/Css/Borders/Specified/BorderImageSlice.hpp"
#include "Krystal.Web/Css/Borders/Specified/BorderImageWidth.hpp"
#include "Krystal.Web/Css/Borders/Specified/BoxShadow.hpp"
#include "Krystal.Web/Css/Borders/Specified/Internals/BorderImage.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ConsumeToText;
  using css::tests::ParseToText;

  TEST_CASE("border-image-slice: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::BorderImageSlice>(u8"10") == "10");
    CHECK(ParseToText<specified::BorderImageSlice>(u8"10% 20") == "10% 20");
    CHECK(ParseToText<specified::BorderImageSlice>(u8"1 2 3 4 fill") == "1 2 3 4 fill");
    CHECK(ParseToText<specified::BorderImageSlice>(u8"fill 5") == "5 fill");

    CHECK(ParseToText<specified::BorderImageSlice>(u8"-1") == "<null>");
    CHECK(ParseToText<specified::BorderImageSlice>(u8"1 2 3 4 5") == "<partial>");
  }

  TEST_CASE("border-image-width: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::BorderImageWidth>(u8"1") == "1");
    CHECK(ParseToText<specified::BorderImageWidth>(u8"auto") == "auto");
    CHECK(ParseToText<specified::BorderImageWidth>(u8"10px 20%") == "10px 20%");
    CHECK(ParseToText<specified::BorderImageWidth>(u8"1 2 3 4") == "1 2 3 4");
    CHECK(ParseToText<specified::BorderImageWidth>(u8"-1px") == "<null>");
  }

  TEST_CASE("border-image-outset: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::BorderImageOutset>(u8"0") == "0");
    CHECK(ParseToText<specified::BorderImageOutset>(u8"1px 2") == "1px 2");
    CHECK(ParseToText<specified::BorderImageOutset>(u8"1 2 1 2") == "1 2");
    CHECK(ParseToText<specified::BorderImageOutset>(u8"1 2 3 4") == "1 2 3 4");
    CHECK(ParseToText<specified::BorderImageOutset>(u8"10%") == "<null>");
    CHECK(ParseToText<specified::BorderImageOutset>(u8"-1px") == "<null>");
  }

  TEST_CASE("border-image-repeat: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::BorderImageRepeat>(u8"round") == "round");
    CHECK(ParseToText<specified::BorderImageRepeat>(u8"round space") == "round space");
    CHECK(ParseToText<specified::BorderImageRepeat>(u8"stretch stretch") == "stretch");
    CHECK(ParseToText<specified::BorderImageRepeat>(u8"auto") == "<null>");
    CHECK(ParseToText<specified::BorderImageRepeat>(u8"round space repeat") == "<partial>");
  }

  TEST_CASE("ConsumeBorderImageComponents: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"url(a.png) 10 round", ConsumeBorderImageComponents) == "url(\"a.png\") 10 round");
    CHECK(ConsumeToText(u8"url(a.png) 10 / 2px / 1px stretch", ConsumeBorderImageComponents)
          == "url(\"a.png\") 10 / 2px / 1px stretch");
    CHECK(ConsumeToText(u8"repeat space", ConsumeBorderImageComponents) == "repeat space");
    CHECK(ConsumeToText(u8"10 10", ConsumeBorderImageComponents) == "10");
    // An outset without a width keeps the empty width between its slashes.
    CHECK(ConsumeToText(u8"10 / / 2px", ConsumeBorderImageComponents) == "10 / / 2px");
    CHECK(ConsumeToText(u8"none", ConsumeBorderImageComponents) == "none");

    CHECK(ConsumeToText(u8"url(a.png) url(b.png)", ConsumeBorderImageComponents) == "<null>");
  }

  TEST_CASE("box-shadow: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::BoxShadow>(u8"none") == "none");
    CHECK(ParseToText<specified::BoxShadow>(u8"1px 2px") == "1px 2px");
    CHECK(ParseToText<specified::BoxShadow>(u8"1px 2px 3px 4px red inset") == "red 1px 2px 3px 4px inset");
    CHECK(ParseToText<specified::BoxShadow>(u8"inset red 1px 2px") == "red 1px 2px inset");
    CHECK(ParseToText<specified::BoxShadow>(u8"1px 2px, 3px 4px blue") == "1px 2px, blue 3px 4px");

    CHECK(ParseToText<specified::BoxShadow>(u8"1px") == "<null>");
    // A negative blur isn't one, so it's left over, and the declaration is invalid.
    CHECK(ParseToText<specified::BoxShadow>(u8"1px 2px -3px") == "<partial>");
    CHECK(ParseToText<specified::BoxShadow>(u8"red red 1px 2px") == "<null>");
  }
}
