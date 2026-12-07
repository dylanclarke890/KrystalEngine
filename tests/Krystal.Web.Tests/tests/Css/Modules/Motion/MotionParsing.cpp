#include "Krystal.Web/Css/Modules/Motion/MotionParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Motion/Specified/OffsetPath.hpp"
#include "Krystal.Web/Css/Modules/Motion/Specified/OffsetRotate.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ConsumeToText;

  TEST_CASE("parse_property(ConsumeOffsetRotate)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"auto", ConsumeOffsetRotate) == "auto");
    CHECK(ConsumeToText(u8"45deg", ConsumeOffsetRotate) == "45deg");
    CHECK(ConsumeToText(u8"reverse 45deg", ConsumeOffsetRotate) == "reverse 45deg");
    // Either order, serialised keyword first.
    CHECK(ConsumeToText(u8"45deg auto", ConsumeOffsetRotate) == "auto 45deg");
    CHECK(ConsumeToText(u8"auto reverse", ConsumeOffsetRotate) == "<partial>");
    CHECK(ConsumeToText(u8"0", ConsumeOffsetRotate) == "<null>");
  }

  TEST_CASE("parse_property(ConsumeOffsetPath)", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard, net::Url(u8"https://example.com/dir/")};

    CHECK(ConsumeToText(u8"none", ConsumeOffsetPath) == "none");
    CHECK(ConsumeToText(u8"url(#p)", ConsumeOffsetPath, context) == "url(\"#p\")");
    CHECK(ConsumeToText(u8"border-box", ConsumeOffsetPath) == "border-box");
    CHECK(ConsumeToText(u8"circle(5px) content-box", ConsumeOffsetPath) == "circle(5px) content-box");
    CHECK(ConsumeToText(u8"path(\"M0 0 L10 10\")", ConsumeOffsetPath) == "path(\"M 0 0 L 10 10\")");

    // ray(): `closest-side` is the default size, so it's omitted.
    CHECK(ConsumeToText(u8"ray(45deg)", ConsumeOffsetPath) == "ray(45deg)");
    CHECK(ConsumeToText(u8"ray(45deg closest-side)", ConsumeOffsetPath) == "ray(45deg)");
    CHECK(ConsumeToText(u8"ray(45deg farthest-corner)", ConsumeOffsetPath) == "ray(45deg farthest-corner)");
    CHECK(ConsumeToText(u8"ray(contain 10deg)", ConsumeOffsetPath) == "ray(10deg contain)");

    // A box beside a ray or shape follows it; `border-box`, the default, is omitted.
    CHECK(ConsumeToText(u8"padding-box ray(45deg)", ConsumeOffsetPath) == "ray(45deg) padding-box");
    CHECK(ConsumeToText(u8"ray(45deg) view-box", ConsumeOffsetPath) == "ray(45deg) view-box");
    CHECK(ConsumeToText(u8"ray(45deg) border-box", ConsumeOffsetPath) == "ray(45deg)");

    CHECK(ConsumeToText(u8"ray(45deg closest-side closest-side)", ConsumeOffsetPath) == "<null>");
    CHECK(ConsumeToText(u8"ray(45deg) circle()", ConsumeOffsetPath) == "<partial>");
    CHECK(ConsumeToText(u8"border-box content-box", ConsumeOffsetPath) == "<partial>");
    CHECK(ConsumeToText(u8"ray()", ConsumeOffsetPath) == "<null>");
  }
}
