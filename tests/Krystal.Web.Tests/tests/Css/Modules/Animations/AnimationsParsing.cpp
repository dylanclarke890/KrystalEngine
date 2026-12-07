#include "Krystal.Web/Css/Modules/Animations/AnimationsParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Animations/Specified/SingleAnimationName.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ConsumeToText;

  TEST_CASE("parse_property(ConsumeSingleAnimationName)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"foo", ConsumeSingleAnimationName) == "foo");
    CHECK(ConsumeToText(u8"none", ConsumeSingleAnimationName) == "none");

    // A string that is a valid <custom-ident> becomes one; `none` stays a string.
    CHECK(ConsumeToText(u8"\"foo\"", ConsumeSingleAnimationName) == "foo");
    CHECK(ConsumeToText(u8"\"none\"", ConsumeSingleAnimationName) == "\"none\"");

    // As upstream: the empty string isn't a keyword, so it becomes an empty <custom-ident>.
    CHECK(ConsumeToText(u8"\"\"", ConsumeSingleAnimationName).empty());

    CHECK(ConsumeToText(u8"initial", ConsumeSingleAnimationName) == "<null>");
    CHECK(ConsumeToText(u8"10px", ConsumeSingleAnimationName) == "<null>");
  }

  TEST_CASE("parse_property(ParseKeyframeKeyList)", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard};

    auto keys = ParseKeyframeKeyList(CSSOMString(u8" from, 50%, to "), context);
    REQUIRE(keys.size() == 3uz);
    CHECK(keys[0] == Pair<ValueId, double> {ValueId::Normal, 0.0});
    CHECK(keys[1] == Pair<ValueId, double> {ValueId::Normal, 0.5});
    CHECK(keys[2] == Pair<ValueId, double> {ValueId::Normal, 1.0});

    // A timeline range name with an offset.
    keys = ParseKeyframeKeyList(CSSOMString(u8"cover 25%"), context);
    REQUIRE(keys.size() == 1uz);
    CHECK(keys[0] == Pair<ValueId, double> {ValueId::Cover, 0.25});

    CHECK(ParseKeyframeKeyList(CSSOMString(u8"150%"), context).empty());
    CHECK(ParseKeyframeKeyList(CSSOMString(u8"from to"), context).empty());
    CHECK(ParseKeyframeKeyList(CSSOMString(u8"middle"), context).empty());
    CHECK(ParseKeyframeKeyList(CSSOMString(u8"from,"), context).empty());
  }
}
