#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/SVG/Specified/SVGPaintOrder.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("paint-order: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::SVGPaintOrder>(u8"normal") == "normal");
    CHECK(ParseToText<specified::SVGPaintOrder>(u8"fill") == "fill");
    CHECK(ParseToText<specified::SVGPaintOrder>(u8"stroke") == "stroke");
    CHECK(ParseToText<specified::SVGPaintOrder>(u8"markers") == "markers");

    // Only the keywords needed to recover the order are kept.
    CHECK(ParseToText<specified::SVGPaintOrder>(u8"fill markers") == "fill markers");
    CHECK(ParseToText<specified::SVGPaintOrder>(u8"fill stroke markers") == "fill");
    CHECK(ParseToText<specified::SVGPaintOrder>(u8"stroke markers fill") == "stroke markers");
    CHECK(ParseToText<specified::SVGPaintOrder>(u8"markers stroke") == "markers stroke");
    CHECK(ParseToText<specified::SVGPaintOrder>(u8"markers fill stroke") == "markers");

    CHECK(ParseToText<specified::SVGPaintOrder>(u8"fill fill") == "<null>");
    CHECK(ParseToText<specified::SVGPaintOrder>(u8"fill normal") == "<null>");
    CHECK(ParseToText<specified::SVGPaintOrder>(u8"auto") == "<null>");
  }
}
