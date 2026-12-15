#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ConsumerTestUtils.hpp"
#include "Krystal.Web/CSS/Color/Specified/Opacity.hpp"
#include "Krystal.Web/CSS/UI/Specified/AccentColor.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumberSerialisation.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("<opacity-value>: parsing", "[CSS][Properties][Consumers][Color]")
  {
    using specified::Opacity;

    CHECK(ParseToText<Opacity>(u8"0.5") == "0.5");
    CHECK(ParseToText<Opacity>(u8"2") == "2");
    CHECK(ParseToText<Opacity>(u8"50%") == "0.5");
    CHECK(ParseToText<Opacity>(u8"calc(50%)") == "calc(50%)");
    CHECK(ParseToText<Opacity>(u8"1px") == "<null>");
    CHECK(ParseToText<Opacity>(u8"auto") == "<null>");
  }

  TEST_CASE("auto | <color>: parsing", "[CSS][Properties][Consumers][Color]")
  {
    using specified::AccentColor;

    CHECK(ParseToText<AccentColor>(u8"auto") == "auto");
    CHECK(ParseToText<AccentColor>(u8"red") == "red");
    CHECK(ParseToText<AccentColor>(u8"none") == "<null>");
  }
}
