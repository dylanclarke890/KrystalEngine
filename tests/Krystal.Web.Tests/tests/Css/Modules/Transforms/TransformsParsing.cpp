#include "Krystal.Web/Css/Modules/Transforms/TransformsParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ConsumeToText;

  TEST_CASE("parse_property(ConsumeTranslate)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"none", ConsumeTranslate) == "none");
    CHECK(ConsumeToText(u8"10px", ConsumeTranslate) == "10px");
    CHECK(ConsumeToText(u8"10px 20%", ConsumeTranslate) == "10px 20%");
    CHECK(ConsumeToText(u8"1px 2px 3px", ConsumeTranslate) == "1px 2px 3px");

    // A zero y is dropped unless it's a percentage or a non-zero z follows; a zero z is dropped.
    CHECK(ConsumeToText(u8"10px 0", ConsumeTranslate) == "10px");
    CHECK(ConsumeToText(u8"10px 0%", ConsumeTranslate) == "10px 0%");
    CHECK(ConsumeToText(u8"1px 0px 3px", ConsumeTranslate) == "1px 0px 3px");
    CHECK(ConsumeToText(u8"1px 0 0", ConsumeTranslate) == "1px");
    CHECK(ConsumeToText(u8"1px 2px 0", ConsumeTranslate) == "1px 2px");

    CHECK(ConsumeToText(u8"1px 2px 3%", ConsumeTranslate) == "<null>");
    CHECK(ConsumeToText(u8"1px auto", ConsumeTranslate) == "<null>");
    CHECK(ConsumeToText(u8"1deg", ConsumeTranslate) == "<null>");
    CHECK(ConsumeToText(u8"1px 2px 3px 4px", ConsumeTranslate) == "<partial>");
  }

  TEST_CASE("parse_property(ConsumeScale)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"none", ConsumeScale) == "none");
    CHECK(ConsumeToText(u8"2", ConsumeScale) == "2");
    CHECK(ConsumeToText(u8"50%", ConsumeScale) == "0.5");
    CHECK(ConsumeToText(u8"2 3", ConsumeScale) == "2 3");
    CHECK(ConsumeToText(u8"1 1 2", ConsumeScale) == "1 1 2");

    // Redundant values are dropped: y equal to x, and z of 1.
    CHECK(ConsumeToText(u8"2 2", ConsumeScale) == "2");
    CHECK(ConsumeToText(u8"2 200%", ConsumeScale) == "2");
    CHECK(ConsumeToText(u8"2 2 1", ConsumeScale) == "2");
    CHECK(ConsumeToText(u8"2 3 1", ConsumeScale) == "2 3");

    CHECK(ConsumeToText(u8"1px", ConsumeScale) == "<null>");
    CHECK(ConsumeToText(u8"1 none", ConsumeScale) == "<null>");
  }

  TEST_CASE("parse_property(ConsumeRotate)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"none", ConsumeRotate) == "none");
    CHECK(ConsumeToText(u8"45deg", ConsumeRotate) == "45deg");
    CHECK(ConsumeToText(u8"x 45deg", ConsumeRotate) == "x 45deg");
    CHECK(ConsumeToText(u8"45deg y", ConsumeRotate) == "y 45deg");

    // The z axis is the default, so it isn't kept; axis vectors become identifiers.
    CHECK(ConsumeToText(u8"z 45deg", ConsumeRotate) == "45deg");
    CHECK(ConsumeToText(u8"1 0 0 45deg", ConsumeRotate) == "x 45deg");
    CHECK(ConsumeToText(u8"0 2 0 45deg", ConsumeRotate) == "y 45deg");
    CHECK(ConsumeToText(u8"0 0 1 45deg", ConsumeRotate) == "45deg");
    CHECK(ConsumeToText(u8"1 1 0 45deg", ConsumeRotate) == "1 1 0 45deg");
    CHECK(ConsumeToText(u8"45deg 1 1 0", ConsumeRotate) == "1 1 0 45deg");

    CHECK(ConsumeToText(u8"x", ConsumeRotate) == "<null>");
    CHECK(ConsumeToText(u8"x y 45deg", ConsumeRotate) == "<null>");
    CHECK(ConsumeToText(u8"1 2 45deg", ConsumeRotate) == "<null>");
    CHECK(ConsumeToText(u8"1 2 3 4 45deg", ConsumeRotate) == "<null>");
    CHECK(ConsumeToText(u8"45deg 90deg", ConsumeRotate) == "<partial>");
    CHECK(ConsumeToText(u8"x 1 0 0 45deg", ConsumeRotate) == "<null>");
  }

  TEST_CASE("parse_property(ConsumeTransformFunction) rotate3d()", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"rotate3d(1, 0, 0, 45deg)", ConsumeTransformFunction)
          == "rotate3d(1, 0, 0, 45deg)");

    // A unitless zero angle is allowed.
    CHECK(ConsumeToText(u8"rotate3d(1, 2, 3, 0)", ConsumeTransformFunction) == "rotate3d(1, 2, 3, 0deg)");

    CHECK(ConsumeToText(u8"rotate3d(1, 0, 0)", ConsumeTransformFunction) == "<null>");
    CHECK(ConsumeToText(u8"rotate3d(1 0 0 45deg)", ConsumeTransformFunction) == "<null>");
    CHECK(ConsumeToText(u8"rotate3d(1, 0, 0, 45deg, 1)", ConsumeTransformFunction) == "<null>");
    CHECK(ConsumeToText(u8"rotate3d()", ConsumeTransformFunction) == "<null>");
  }

  TEST_CASE("parse_property(ConsumeTransformFunction) translate() and translate3d()",
            "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"translate(10px)", ConsumeTransformFunction) == "translate(10px)");
    CHECK(ConsumeToText(u8"translate(10px, 20%)", ConsumeTransformFunction) == "translate(10px, 20%)");

    // A second argument of zero is the same as none.
    CHECK(ConsumeToText(u8"translate(10px, 0)", ConsumeTransformFunction) == "translate(10px)");

    CHECK(ConsumeToText(u8"translate()", ConsumeTransformFunction) == "<null>");
    CHECK(ConsumeToText(u8"translate(10px,)", ConsumeTransformFunction) == "<null>");
    CHECK(ConsumeToText(u8"translate(1px, 2px, 3px)", ConsumeTransformFunction) == "<null>");

    CHECK(ConsumeToText(u8"translate3d(1px, 2%, 3px)", ConsumeTransformFunction)
          == "translate3d(1px, 2%, 3px)");
    CHECK(ConsumeToText(u8"translate3d(1px, 2px, 3%)", ConsumeTransformFunction) == "<null>");
    CHECK(ConsumeToText(u8"translate3d(1px, 2px)", ConsumeTransformFunction) == "<null>");
  }

  TEST_CASE("parse_property(ConsumeTransform)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"none", ConsumeTransform) == "none");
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
      CHECK(ConsumeToText(text, ConsumeTransform) == css::tests::ToNarrow(text));
    }

    // Names are case-insensitive, unitless zeros get their unit and percentages are resolved to numbers.
    CHECK(ConsumeToText(u8"TRANSLATEX(0) rotate(0) skew(0, 1deg)", ConsumeTransform)
          == "translateX(0px) rotate(0deg) skew(0deg, 1deg)");
    CHECK(ConsumeToText(u8"scale(50%) scale3d(1, 200%, 3)", ConsumeTransform)
          == "scale(0.5) scale3d(1, 2, 3)");

    for (utf8_stringview text :
         {u8"matrix(1, 2, 3, 4, 5)", u8"matrix(1 2 3 4 5 6)", u8"translateZ(1%)", u8"scale()",
          u8"scale(1, 2, 3)", u8"scale3d(1, 2)", u8"rotate(1)", u8"rotate(1deg, 2deg)", u8"skew(1deg,)",
          u8"perspective(-1px)", u8"perspective(100)", u8"perspective()", u8"rotate", u8"none-such(1px)"})
    {
      INFO(css::tests::ToNarrow(text));
      CHECK(ConsumeToText(text, ConsumeTransform) == "<null>");
    }
    CHECK(ConsumeToText(u8"scale(2) none", ConsumeTransform) == "<partial>");
    CHECK(ConsumeToText(u8"scale(2), scale(3)", ConsumeTransform) == "<partial>");
  }
}
