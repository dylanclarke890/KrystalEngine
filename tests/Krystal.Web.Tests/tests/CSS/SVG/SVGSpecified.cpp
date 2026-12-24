#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ConsumerTestUtils.hpp"
#include "Krystal.Web/CSS/FillStroke/Specified/SVGPaint.hpp"
#include "Krystal.Web/CSS/SVG/Specified/PaintOrder.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("paint-order: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::PaintOrder>(u8"normal") == "normal");
    CHECK(ParseToText<specified::PaintOrder>(u8"fill") == "fill");
    CHECK(ParseToText<specified::PaintOrder>(u8"stroke") == "stroke");
    CHECK(ParseToText<specified::PaintOrder>(u8"markers") == "markers");

    // Only the keywords needed to recover the order are kept.
    CHECK(ParseToText<specified::PaintOrder>(u8"fill markers") == "fill markers");
    CHECK(ParseToText<specified::PaintOrder>(u8"fill stroke markers") == "fill");
    CHECK(ParseToText<specified::PaintOrder>(u8"stroke markers fill") == "stroke markers");
    CHECK(ParseToText<specified::PaintOrder>(u8"markers stroke") == "markers stroke");
    CHECK(ParseToText<specified::PaintOrder>(u8"markers fill stroke") == "markers");

    CHECK(ParseToText<specified::PaintOrder>(u8"fill fill") == "<null>");
    CHECK(ParseToText<specified::PaintOrder>(u8"fill normal") == "<null>");
    CHECK(ParseToText<specified::PaintOrder>(u8"auto") == "<null>");
  }

  TEST_CASE("SVGPaint: parsing", "[CSS][SVG][svg:SpecifyingPaint]")
  {
    CHECK(ParseToText<specified::SVGPaint>(u8"none") == "none");
    CHECK(ParseToText<specified::SVGPaint>(u8"context-fill") == "context-fill");
    CHECK(ParseToText<specified::SVGPaint>(u8"context-stroke") == "context-stroke");
    CHECK(ParseToText<specified::SVGPaint>(u8"context-fill none") == "<partial>");
    CHECK(ParseToText<specified::SVGPaint>(u8"url(#a) context-fill") == "<partial>");
  }
}
