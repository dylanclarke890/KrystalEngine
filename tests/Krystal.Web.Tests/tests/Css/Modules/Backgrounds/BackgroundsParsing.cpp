#include "Krystal.Web/Css/Modules/Backgrounds/BackgroundsParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Specified/BackgroundSize.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Specified/RepeatStyle.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ConsumeToText;

  TEST_CASE("parse_property(ConsumeSingleBackgroundSize)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"cover", ConsumeSingleBackgroundSize) == "cover");
    CHECK(ConsumeToText(u8"contain", ConsumeSingleBackgroundSize) == "contain");
    CHECK(ConsumeToText(u8"auto", ConsumeSingleBackgroundSize) == "auto");
    CHECK(ConsumeToText(u8"auto auto", ConsumeSingleBackgroundSize) == "auto");
    CHECK(ConsumeToText(u8"50% 10px", ConsumeSingleBackgroundSize) == "50% 10px");

    // A single length gets an `auto` height, which isn't coalesced away.
    CHECK(ConsumeToText(u8"10px", ConsumeSingleBackgroundSize) == "10px auto");
    CHECK(ConsumeToText(u8"10px auto", ConsumeSingleBackgroundSize) == "10px auto");

    CHECK(ConsumeToText(u8"-1px", ConsumeSingleBackgroundSize) == "<null>");
    CHECK(ConsumeToText(u8"cover 10px", ConsumeSingleBackgroundSize) == "<partial>");

    // mask-size leaves a single length alone.
    CHECK(ConsumeToText(u8"10px", ConsumeSingleMaskSize) == "10px");
    CHECK(ConsumeToText(u8"10px 20px", ConsumeSingleMaskSize) == "10px 20px");
  }

  TEST_CASE("parse_property(ConsumeRepeatStyle)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"repeat-x", ConsumeRepeatStyle) == "repeat-x");
    CHECK(ConsumeToText(u8"repeat-y", ConsumeRepeatStyle) == "repeat-y");
    CHECK(ConsumeToText(u8"repeat", ConsumeRepeatStyle) == "repeat");
    CHECK(ConsumeToText(u8"space round", ConsumeRepeatStyle) == "space round");
    CHECK(ConsumeToText(u8"no-repeat no-repeat", ConsumeRepeatStyle) == "no-repeat");
    CHECK(ConsumeToText(u8"repeat-x repeat", ConsumeRepeatStyle) == "<partial>");
  }
}
