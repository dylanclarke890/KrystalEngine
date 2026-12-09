#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Color/Specified/ColorOrAuto.hpp"
#include "Krystal.Web/Css/Color/Specified/OpacityValue.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("<opacity-value>: parsing", "[CSS][Properties][Consumers][Color]")
  {
    using specified::OpacityValue;

    CHECK(ParseToText<OpacityValue>(u8"0.5") == "0.5");
    CHECK(ParseToText<OpacityValue>(u8"2") == "2");
    CHECK(ParseToText<OpacityValue>(u8"50%") == "0.5");
    CHECK(ParseToText<OpacityValue>(u8"calc(50%)") == "calc(50%)");
    CHECK(ParseToText<OpacityValue>(u8"1px") == "<null>");
    CHECK(ParseToText<OpacityValue>(u8"auto") == "<null>");
  }

  TEST_CASE("auto | <color>: parsing", "[CSS][Properties][Consumers][Color]")
  {
    using specified::ColorOrAuto;

    CHECK(ParseToText<ColorOrAuto>(u8"auto") == "auto");
    CHECK(ParseToText<ColorOrAuto>(u8"red") == "red");
    CHECK(ParseToText<ColorOrAuto>(u8"none") == "<null>");
  }
}
