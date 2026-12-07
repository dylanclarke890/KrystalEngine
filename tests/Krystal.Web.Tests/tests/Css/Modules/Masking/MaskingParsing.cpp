#include "Krystal.Web/Css/Modules/Masking/MaskingParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Masking/Specified/Clip.hpp"
#include "Krystal.Web/Css/Modules/Masking/Specified/ClipPath.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ConsumeToText;

  TEST_CASE("parse_property(ConsumeClip)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"auto", ConsumeClip) == "auto");
    CHECK(ConsumeToText(u8"rect(1px, 2px, 3px, 4px)", ConsumeClip) == "rect(1px, 2px, 3px, 4px)");
    CHECK(ConsumeToText(u8"rect(auto, 2px, auto, 4px)", ConsumeClip) == "rect(auto, 2px, auto, 4px)");
    // Space separation is accepted, and serialised with commas.
    CHECK(ConsumeToText(u8"rect(1px 2px 3px 4px)", ConsumeClip) == "rect(1px, 2px, 3px, 4px)");
    // But not a mix.
    CHECK(ConsumeToText(u8"rect(1px, 2px 3px, 4px)", ConsumeClip) == "<null>");
    CHECK(ConsumeToText(u8"rect(1px, 2px, 3px)", ConsumeClip) == "<null>");
    CHECK(ConsumeToText(u8"rect(1%, 2px, 3px, 4px)", ConsumeClip) == "<null>");
  }

  TEST_CASE("parse_property(ConsumeClipPath)", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard, net::Url(u8"https://example.com/dir/")};

    CHECK(ConsumeToText(u8"none", ConsumeClipPath) == "none");
    CHECK(ConsumeToText(u8"url(#a)", ConsumeClipPath, context) == "url(\"#a\")");
    CHECK(ConsumeToText(u8"circle(10px)", ConsumeClipPath) == "circle(10px)");
    CHECK(ConsumeToText(u8"margin-box", ConsumeClipPath) == "margin-box");
    CHECK(ConsumeToText(u8"polygon(0 0, 10px 0, 0 10px)", ConsumeClipPath)
          == "polygon(0px 0px, 10px 0px, 0px 10px)");

    // `border-box` is the default reference box, so it's omitted.
    CHECK(ConsumeToText(u8"inset(1px) border-box", ConsumeClipPath) == "inset(1px)");
    CHECK(ConsumeToText(u8"inset(1px) content-box", ConsumeClipPath) == "inset(1px) content-box");

    CHECK(ConsumeToText(u8"red", ConsumeClipPath) == "<null>");
  }
}
