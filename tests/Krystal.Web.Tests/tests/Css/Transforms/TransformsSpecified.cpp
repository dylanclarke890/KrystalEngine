#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Transforms/Specified/Rotate.hpp"
#include "Krystal.Web/Css/Transforms/Specified/Scale.hpp"
#include "Krystal.Web/Css/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/Css/Transforms/Specified/Translate.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("translate: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::Translate>(u8"none") == "none");
    CHECK(ParseToText<specified::Translate>(u8"10px") == "10px");
    CHECK(ParseToText<specified::Translate>(u8"10px 20%") == "10px 20%");
    CHECK(ParseToText<specified::Translate>(u8"1px 2px 3px") == "1px 2px 3px");

    // A zero y is dropped unless it's a percentage or a non-zero z follows; a zero z is dropped.
    CHECK(ParseToText<specified::Translate>(u8"10px 0") == "10px");
    CHECK(ParseToText<specified::Translate>(u8"10px 0%") == "10px 0%");
    CHECK(ParseToText<specified::Translate>(u8"1px 0px 3px") == "1px 0px 3px");
    CHECK(ParseToText<specified::Translate>(u8"1px 0 0") == "1px");
    CHECK(ParseToText<specified::Translate>(u8"1px 2px 0") == "1px 2px");

    CHECK(ParseToText<specified::Translate>(u8"1px 2px 3%") == "<null>");
    CHECK(ParseToText<specified::Translate>(u8"1px auto") == "<null>");
    CHECK(ParseToText<specified::Translate>(u8"1deg") == "<null>");
    CHECK(ParseToText<specified::Translate>(u8"1px 2px 3px 4px") == "<partial>");
  }

  TEST_CASE("scale: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::Scale>(u8"none") == "none");
    CHECK(ParseToText<specified::Scale>(u8"2") == "2");
    CHECK(ParseToText<specified::Scale>(u8"50%") == "0.5");
    CHECK(ParseToText<specified::Scale>(u8"2 3") == "2 3");
    CHECK(ParseToText<specified::Scale>(u8"1 1 2") == "1 1 2");

    // Redundant values are dropped: y equal to x, and z of 1.
    CHECK(ParseToText<specified::Scale>(u8"2 2") == "2");
    CHECK(ParseToText<specified::Scale>(u8"2 200%") == "2");
    CHECK(ParseToText<specified::Scale>(u8"2 2 1") == "2");
    CHECK(ParseToText<specified::Scale>(u8"2 3 1") == "2 3");

    CHECK(ParseToText<specified::Scale>(u8"1px") == "<null>");
    CHECK(ParseToText<specified::Scale>(u8"1 none") == "<null>");
  }

  TEST_CASE("rotate: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::Rotate>(u8"none") == "none");
    CHECK(ParseToText<specified::Rotate>(u8"45deg") == "45deg");
    CHECK(ParseToText<specified::Rotate>(u8"x 45deg") == "x 45deg");
    CHECK(ParseToText<specified::Rotate>(u8"45deg y") == "y 45deg");

    // The z axis is the default, so it isn't kept; axis vectors become identifiers.
    CHECK(ParseToText<specified::Rotate>(u8"z 45deg") == "45deg");
    CHECK(ParseToText<specified::Rotate>(u8"1 0 0 45deg") == "x 45deg");
    CHECK(ParseToText<specified::Rotate>(u8"0 2 0 45deg") == "y 45deg");
    CHECK(ParseToText<specified::Rotate>(u8"0 0 1 45deg") == "45deg");
    CHECK(ParseToText<specified::Rotate>(u8"1 1 0 45deg") == "1 1 0 45deg");
    CHECK(ParseToText<specified::Rotate>(u8"45deg 1 1 0") == "1 1 0 45deg");

    CHECK(ParseToText<specified::Rotate>(u8"x") == "<null>");
    CHECK(ParseToText<specified::Rotate>(u8"x y 45deg") == "<null>");
    CHECK(ParseToText<specified::Rotate>(u8"1 2 45deg") == "<null>");
    CHECK(ParseToText<specified::Rotate>(u8"1 2 3 4 45deg") == "<null>");
    CHECK(ParseToText<specified::Rotate>(u8"45deg 90deg") == "<partial>");
    CHECK(ParseToText<specified::Rotate>(u8"x 1 0 0 45deg") == "<null>");
  }

  TEST_CASE("transform-function) rotate3d(: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::TransformFunction>(u8"rotate3d(1, 0, 0, 45deg)")
          == "rotate3d(1, 0, 0, 45deg)");

    // A unitless zero angle is allowed.
    CHECK(ParseToText<specified::Transform>(u8"rotate3d(1, 2, 3, 0)") == "rotate3d(1, 2, 3, 0deg)");

    CHECK(ParseToText<specified::TransformFunction>(u8"rotate3d(1, 0, 0)") == "<null>");
    CHECK(ParseToText<specified::TransformFunction>(u8"rotate3d(1 0 0 45deg)") == "<null>");
    CHECK(ParseToText<specified::TransformFunction>(u8"rotate3d(1, 0, 0, 45deg, 1)") == "<null>");
    CHECK(ParseToText<specified::TransformFunction>(u8"rotate3d()") == "<null>");
  }

  TEST_CASE("transform-function) translate() and translate3d(: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::TransformFunction>(u8"translate(10px)") == "translate(10px)");
    CHECK(ParseToText<specified::TransformFunction>(u8"translate(10px, 20%)") == "translate(10px, 20%)");

    // A second argument of zero is the same as none.
    CHECK(ParseToText<specified::TransformFunction>(u8"translate(10px, 0)") == "translate(10px)");

    CHECK(ParseToText<specified::TransformFunction>(u8"translate()") == "<null>");
    CHECK(ParseToText<specified::TransformFunction>(u8"translate(10px,)") == "<null>");
    CHECK(ParseToText<specified::TransformFunction>(u8"translate(1px, 2px, 3px)") == "<null>");

    CHECK(ParseToText<specified::TransformFunction>(u8"translate3d(1px, 2%, 3px)")
          == "translate3d(1px, 2%, 3px)");
    CHECK(ParseToText<specified::TransformFunction>(u8"translate3d(1px, 2px, 3%)") == "<null>");
    CHECK(ParseToText<specified::TransformFunction>(u8"translate3d(1px, 2px)") == "<null>");
  }

  TEST_CASE("transform: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::Transform>(u8"none") == "none");
    for (utf8_stringview text : {u8"matrix(1, 2, 3, 4, 5, 6)",
                                 u8"matrix3d(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 2)",
                                 u8"translateX(1px)",
                                 u8"translateY(2%)",
                                 u8"translateZ(3em)",
                                 u8"scale(2)",
                                 u8"scale(2, 3)",
                                 u8"scale3d(1, 2, 3)",
                                 u8"scaleX(1)",
                                 u8"scaleY(2)",
                                 u8"scaleZ(3)",
                                 u8"rotate(45deg)",
                                 u8"rotateX(1turn)",
                                 u8"rotateY(2rad)",
                                 u8"rotateZ(3grad)",
                                 u8"skew(1deg)",
                                 u8"skew(1deg, 2deg)",
                                 u8"skewX(1deg)",
                                 u8"skewY(2deg)",
                                 u8"perspective(100px)",
                                 u8"perspective(none)",
                                 u8"translate(calc(10% + 1px)) rotate(45deg) scale(2)"})
    {
      INFO(css::tests::ToNarrow(text));
      CHECK(ParseToText<specified::Transform>(text) == css::tests::ToNarrow(text));
    }

    // Names are case-insensitive, unitless zeros get their unit and percentages are resolved to numbers.
    CHECK(ParseToText<specified::Transform>(u8"TRANSLATEX(0) rotate(0) skew(0, 1deg)")
          == "translateX(0px) rotate(0deg) skew(0deg, 1deg)");
    CHECK(ParseToText<specified::Transform>(u8"scale(50%) scale3d(1, 200%, 3)")
          == "scale(0.5) scale3d(1, 2, 3)");

    for (utf8_stringview text :
         {u8"matrix(1, 2, 3, 4, 5)", u8"matrix(1 2 3 4 5 6)", u8"translateZ(1%)", u8"scale()",
          u8"scale(1, 2, 3)", u8"scale3d(1, 2)", u8"rotate(1)", u8"rotate(1deg, 2deg)", u8"skew(1deg,)",
          u8"perspective(-1px)", u8"perspective(100)", u8"perspective()", u8"rotate", u8"none-such(1px)"})
    {
      INFO(css::tests::ToNarrow(text));
      CHECK(ParseToText<specified::Transform>(text) == "<null>");
    }
    CHECK(ParseToText<specified::Transform>(u8"scale(2) none") == "<partial>");
    CHECK(ParseToText<specified::Transform>(u8"scale(2), scale(3)") == "<partial>");
  }
}
