#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ConsumerTestUtils.hpp"
#include "Krystal.Web/CSS/Shapes/Specified/BasicShape.hpp"
#include "Krystal.Web/CSS/Shapes/Specified/ShapeOutside.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/OptionalLike.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("<basic-shape>: parsing", "[CSS][Properties][Consumers]")
  {
    SECTION("circle() and ellipse()")
    {
      CHECK(ParseToText<specified::BasicShape>(u8"circle()") == "circle()");
      CHECK(ParseToText<specified::BasicShape>(u8"circle(closest-side)") == "circle()");
      CHECK(ParseToText<specified::BasicShape>(u8"circle(10px at 0 0)") == "circle(10px at 0px 0px)");
      CHECK(ParseToText<specified::BasicShape>(u8"ellipse(1px 2px)") == "ellipse(1px 2px)");
      CHECK(ParseToText<specified::BasicShape>(u8"ellipse(farthest-side closest-side at left top)")
            == "ellipse(farthest-side closest-side at left top)");
      CHECK(ParseToText<specified::BasicShape>(u8"circle(-1px)") == "<null>");
    }

    SECTION("inset(), rect() and xywh()")
    {
      CHECK(ParseToText<specified::BasicShape>(u8"inset(1px)") == "inset(1px)");
      CHECK(ParseToText<specified::BasicShape>(u8"inset(1px 2px round 3px)") == "inset(1px 2px round 3px)");
      CHECK(ParseToText<specified::BasicShape>(u8"inset(1px round 2px / 3px)")
            == "inset(1px round 2px / 3px)");
      CHECK(ParseToText<specified::BasicShape>(u8"rect(1px 2px 3px 4px)") == "rect(1px 2px 3px 4px)");
      CHECK(ParseToText<specified::BasicShape>(u8"rect(auto auto auto auto round 1px)")
            == "rect(auto auto auto auto round 1px)");
      CHECK(ParseToText<specified::BasicShape>(u8"xywh(1px 2px 3px 4px)") == "xywh(1px 2px 3px 4px)");
      CHECK(ParseToText<specified::BasicShape>(u8"xywh(0 0 100% 100% round 5px)")
            == "xywh(0px 0px 100% 100% round 5px)");
      CHECK(ParseToText<specified::BasicShape>(u8"xywh(1px 2px -3px 4px)") == "<null>");
    }

    SECTION("polygon() and path()")
    {
      CHECK(ParseToText<specified::BasicShape>(u8"polygon(0 0, 1px 1px, 2px 0)")
            == "polygon(0px 0px, 1px 1px, 2px 0px)");
      CHECK(ParseToText<specified::BasicShape>(u8"polygon(evenodd, 0 0, 1px 1px, 2px 0)")
            == "polygon(evenodd, 0px 0px, 1px 1px, 2px 0px)");
      CHECK(ParseToText<specified::BasicShape>(u8"path(\"M 0 0 L 1 1\")") == "path(\"M 0 0 L 1 1\")");
      CHECK(ParseToText<specified::BasicShape>(u8"path(evenodd, \"M 0 0 L 1 1\")")
            == "path(evenodd, \"M 0 0 L 1 1\")");
    }

    SECTION("shape()")
    {
      ParserContext context {ParserMode::HTMLStandard};

      CHECK(ParseToText<specified::BasicShape>(u8"shape(from 0 0, line to 10px 10px)", context)
            == "shape(from 0px 0px, line to 10px 10px)");
      CHECK(ParseToText<specified::BasicShape>(u8"shape(nonzero from 0 0, hline by 5px, close)", context)
            == "shape(from 0px 0px, hline by 5px, close)");
      CHECK(ParseToText<specified::BasicShape>(u8"shape(from 0 0, curve to 1px 1px with 2px 2px)", context)
            == "shape(from 0px 0px, curve to 1px 1px with 2px 2px)");
    }
  }

  TEST_CASE("shape-outside: parsing", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard, net::Url(u8"https://example.com/dir/")};

    CHECK(ParseToText<specified::ShapeOutside>(u8"none") == "none");
    CHECK(ParseToText<specified::ShapeOutside>(u8"circle()") == "circle()");
    CHECK(ParseToText<specified::ShapeOutside>(u8"margin-box") == "margin-box");
    CHECK(ParseToText<specified::ShapeOutside>(u8"content-box circle()") == "circle() content-box");
    CHECK(ParseToText<specified::ShapeOutside>(u8"url(a.png)", context) == "url(\"a.png\")");
    CHECK(ParseToText<specified::ShapeOutside>(u8"linear-gradient(red, blue)")
          == "linear-gradient(red, blue)");

    // `margin-box` is the default reference box, so it's omitted.
    CHECK(ParseToText<specified::ShapeOutside>(u8"circle() margin-box") == "circle()");

    CHECK(ParseToText<specified::ShapeOutside>(u8"fill-box") == "<null>");
    CHECK(ParseToText<specified::ShapeOutside>(u8"path(\"M 0 0 L 1 1\")") == "<null>");
  }
}
