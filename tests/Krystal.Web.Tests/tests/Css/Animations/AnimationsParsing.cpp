#include "Krystal.Web/Css/Animations/AnimationsParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Animations/Specified/SingleAnimationName.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ParseToText;

  TEST_CASE("single-animation-name: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::SingleAnimationName>(u8"foo") == "foo");
    CHECK(ParseToText<specified::SingleAnimationName>(u8"none") == "none");

    // A string that is a valid <custom-ident> becomes one; `none` stays a string.
    CHECK(ParseToText<specified::SingleAnimationName>(u8"\"foo\"") == "foo");
    CHECK(ParseToText<specified::SingleAnimationName>(u8"\"none\"") == "\"none\"");

    // As upstream: the empty string isn't a keyword, so it becomes an empty <custom-ident>.
    CHECK(ParseToText<specified::SingleAnimationName>(u8"\"\"").empty());

    CHECK(ParseToText<specified::SingleAnimationName>(u8"initial") == "<null>");
    CHECK(ParseToText<specified::SingleAnimationName>(u8"10px") == "<null>");
  }

  TEST_CASE("ParseKeyframeKeyList: parsing", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard};

    auto keys = ParseKeyframeKeyList(CSSOMString(u8" from, 50%, to "), context);
    REQUIRE(keys.size() == 3uz);
    CHECK(keys[0] == Pair<KeywordId, double> {KeywordId::Normal, 0.0});
    CHECK(keys[1] == Pair<KeywordId, double> {KeywordId::Normal, 0.5});
    CHECK(keys[2] == Pair<KeywordId, double> {KeywordId::Normal, 1.0});

    // A timeline range name with an offset.
    keys = ParseKeyframeKeyList(CSSOMString(u8"cover 25%"), context);
    REQUIRE(keys.size() == 1uz);
    CHECK(keys[0] == Pair<KeywordId, double> {KeywordId::Cover, 0.25});

    CHECK(ParseKeyframeKeyList(CSSOMString(u8"150%"), context).empty());
    CHECK(ParseKeyframeKeyList(CSSOMString(u8"from to"), context).empty());
    CHECK(ParseKeyframeKeyList(CSSOMString(u8"middle"), context).empty());
    CHECK(ParseKeyframeKeyList(CSSOMString(u8"from,"), context).empty());
  }
}
