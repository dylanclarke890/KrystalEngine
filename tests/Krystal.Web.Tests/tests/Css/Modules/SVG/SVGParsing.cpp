#include "Krystal.Web/Css/Modules/SVG/SVGParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Modules/SVG/Specified/SVGPaintOrder.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ConsumeToText;

  TEST_CASE("parse_property(ConsumePaintOrder)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"normal", ConsumePaintOrder) == "normal");
    CHECK(ConsumeToText(u8"fill", ConsumePaintOrder) == "fill");
    CHECK(ConsumeToText(u8"stroke", ConsumePaintOrder) == "stroke");
    CHECK(ConsumeToText(u8"markers", ConsumePaintOrder) == "markers");

    // Only the keywords needed to recover the order are kept.
    CHECK(ConsumeToText(u8"fill markers", ConsumePaintOrder) == "fill markers");
    CHECK(ConsumeToText(u8"fill stroke markers", ConsumePaintOrder) == "fill");
    CHECK(ConsumeToText(u8"stroke markers fill", ConsumePaintOrder) == "stroke markers");
    CHECK(ConsumeToText(u8"markers stroke", ConsumePaintOrder) == "markers stroke");
    CHECK(ConsumeToText(u8"markers fill stroke", ConsumePaintOrder) == "markers");

    CHECK(ConsumeToText(u8"fill fill", ConsumePaintOrder) == "<null>");
    CHECK(ConsumeToText(u8"fill normal", ConsumePaintOrder) == "<null>");
    CHECK(ConsumeToText(u8"auto", ConsumePaintOrder) == "<null>");
  }
}
