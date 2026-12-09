#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Masking/Specified/Clip.hpp"
#include "Krystal.Web/Css/Masking/Specified/ClipPath.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("clip: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::Clip>(u8"auto") == "auto");
    CHECK(ParseToText<specified::Clip>(u8"rect(1px, 2px, 3px, 4px)") == "rect(1px, 2px, 3px, 4px)");
    CHECK(ParseToText<specified::Clip>(u8"rect(auto, 2px, auto, 4px)") == "rect(auto, 2px, auto, 4px)");
    // Space separation is accepted, and serialised with commas.
    CHECK(ParseToText<specified::Clip>(u8"rect(1px 2px 3px 4px)") == "rect(1px, 2px, 3px, 4px)");
    // But not a mix.
    CHECK(ParseToText<specified::Clip>(u8"rect(1px, 2px 3px, 4px)") == "<null>");
    CHECK(ParseToText<specified::Clip>(u8"rect(1px, 2px, 3px)") == "<null>");
    CHECK(ParseToText<specified::Clip>(u8"rect(1%, 2px, 3px, 4px)") == "<null>");
  }

  TEST_CASE("clip-path: parsing", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard, net::Url(u8"https://example.com/dir/")};

    CHECK(ParseToText<specified::ClipPath>(u8"none") == "none");
    CHECK(ParseToText<specified::ClipPath>(u8"url(#a)", context) == "url(\"#a\")");
    CHECK(ParseToText<specified::ClipPath>(u8"circle(10px)") == "circle(10px)");
    CHECK(ParseToText<specified::ClipPath>(u8"margin-box") == "margin-box");
    CHECK(ParseToText<specified::ClipPath>(u8"polygon(0 0, 10px 0, 0 10px)")
          == "polygon(0px 0px, 10px 0px, 0px 10px)");

    // `border-box` is the default reference box, so it's omitted.
    CHECK(ParseToText<specified::ClipPath>(u8"inset(1px) border-box") == "inset(1px)");
    CHECK(ParseToText<specified::ClipPath>(u8"inset(1px) content-box") == "inset(1px) content-box");

    CHECK(ParseToText<specified::ClipPath>(u8"red") == "<null>");
  }
}
