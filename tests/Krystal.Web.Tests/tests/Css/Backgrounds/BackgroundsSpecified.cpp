#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/BackgroundSize.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/RepeatStyle.hpp"
#include "Krystal.Web/Css/Masking/Specified/MaskSize.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("single-background-size: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::BackgroundSize>(u8"cover") == "cover");
    CHECK(ParseToText<specified::BackgroundSize>(u8"contain") == "contain");
    CHECK(ParseToText<specified::BackgroundSize>(u8"auto") == "auto");
    CHECK(ParseToText<specified::BackgroundSize>(u8"auto auto") == "auto");
    CHECK(ParseToText<specified::BackgroundSize>(u8"50% 10px") == "50% 10px");

    // A single length gets an `auto` height, which isn't coalesced away.
    CHECK(ParseToText<specified::BackgroundSize>(u8"10px") == "10px auto");
    CHECK(ParseToText<specified::BackgroundSize>(u8"10px auto") == "10px auto");

    CHECK(ParseToText<specified::BackgroundSize>(u8"-1px") == "<null>");
    CHECK(ParseToText<specified::BackgroundSize>(u8"cover 10px") == "<partial>");

    // mask-size leaves a single length alone.
    CHECK(ParseToText<specified::MaskSize>(u8"10px") == "10px");
    CHECK(ParseToText<specified::MaskSize>(u8"10px 20px") == "10px 20px");
  }

  TEST_CASE("repeat-style: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::RepeatStyle>(u8"repeat-x") == "repeat-x");
    CHECK(ParseToText<specified::RepeatStyle>(u8"repeat-y") == "repeat-y");
    CHECK(ParseToText<specified::RepeatStyle>(u8"repeat") == "repeat");
    CHECK(ParseToText<specified::RepeatStyle>(u8"space round") == "space round");
    CHECK(ParseToText<specified::RepeatStyle>(u8"no-repeat no-repeat") == "no-repeat");
    CHECK(ParseToText<specified::RepeatStyle>(u8"repeat-x repeat") == "<partial>");
  }
}
