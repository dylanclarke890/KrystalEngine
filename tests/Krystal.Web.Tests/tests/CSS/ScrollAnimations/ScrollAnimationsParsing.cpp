#include "Krystal.Web/CSS/ScrollAnimations/ScrollAnimationsParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ConsumerTestUtils.hpp"
#include "Krystal.Web/CSS/Animations/Specified/SingleAnimationTimeline.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/SingleAnimationRange.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Specified/SingleAnimationRangeEnd.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Specified/SingleAnimationRangeStart.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Specified/SingleScrollTimelineName.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Specified/SingleViewTimelineInset.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Specified/TimelineScope.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Specified/Types/SingleAnimationRange.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ParseToText;

  TEST_CASE("timeline-scope: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::TimelineScope>(u8"none") == "none");
    CHECK(ParseToText<specified::TimelineScope>(u8"all") == "all");
    CHECK(ParseToText<specified::TimelineScope>(u8"--a, --b") == "--a, --b");
    CHECK(ParseToText<specified::TimelineScope>(u8"a") == "<null>");
  }

  TEST_CASE("single-animation-timeline) scroll(: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::SingleAnimationTimeline>(u8"scroll()") == "scroll()");
    CHECK(ParseToText<specified::SingleAnimationTimeline>(u8"scroll(root)") == "scroll(root)");
    CHECK(ParseToText<specified::SingleAnimationTimeline>(u8"scroll(self x)") == "scroll(self x)");

    // The default scroller and axis are omitted.
    CHECK(ParseToText<specified::SingleAnimationTimeline>(u8"scroll(inline nearest)") == "scroll(inline)");

    CHECK(ParseToText<specified::SingleAnimationTimeline>(u8"scroll(root root)") == "<null>");
    CHECK(ParseToText<specified::SingleAnimationTimeline>(u8"scroll(1px)") == "<null>");
  }

  TEST_CASE("single-animation-timeline) view(: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::SingleAnimationTimeline>(u8"view()") == "view()");
    CHECK(ParseToText<specified::SingleAnimationTimeline>(u8"view(x)") == "view(x)");
    CHECK(ParseToText<specified::SingleAnimationTimeline>(u8"view(10px)") == "view(10px)");
    CHECK(ParseToText<specified::SingleAnimationTimeline>(u8"view(block 10px 20%)") == "view(10px 20%)");
    CHECK(ParseToText<specified::SingleAnimationTimeline>(u8"view(auto 5px x)") == "view(x auto 5px)");

    // The default axis and insets, and an end inset the same as the start's, are omitted.
    CHECK(ParseToText<specified::SingleAnimationTimeline>(u8"view(block auto auto)") == "view()");
    CHECK(ParseToText<specified::SingleAnimationTimeline>(u8"view(5px 5px)") == "view(5px)");
    CHECK(ParseToText<specified::SingleAnimationTimeline>(u8"view(y auto 5px)") == "view(y auto 5px)");

    CHECK(ParseToText<specified::SingleAnimationTimeline>(u8"view(x x)") == "<null>");
    CHECK(ParseToText<specified::SingleAnimationTimeline>(u8"view(red)") == "<null>");
  }

  TEST_CASE("single-view-timeline-inset-item: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::SingleViewTimelineInset>(u8"auto") == "auto");
    CHECK(ParseToText<specified::SingleViewTimelineInset>(u8"10px") == "10px");
    CHECK(ParseToText<specified::SingleViewTimelineInset>(u8"10px 10px") == "10px");
    CHECK(ParseToText<specified::SingleViewTimelineInset>(u8"10% auto") == "10% auto");
    CHECK(ParseToText<specified::SingleViewTimelineInset>(u8"red") == "<null>");

    ParserContext context {ParserMode::HTMLStandard};
    auto value = ParseSingleViewTimelineInsetItem(CSSOMString(u8" 10px 20% "), context);
    REQUIRE(value);
    CHECK(css::tests::SerialiseForTest(*value) == u8"10px 20%");
    CHECK_FALSE(ParseSingleViewTimelineInsetItem(CSSOMString(u8"10px red"), context));
  }

  TEST_CASE("single-animation-range: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::SingleAnimationRangeStart>(u8"normal") == "normal");
    CHECK(ParseToText<specified::SingleAnimationRangeStart>(u8"cover") == "cover");
    CHECK(ParseToText<specified::SingleAnimationRangeStart>(u8"contain 10%") == "contain 10%");
    CHECK(ParseToText<specified::SingleAnimationRangeStart>(u8"20px") == "20px");
    CHECK(ParseToText<specified::SingleAnimationRangeStart>(u8"exit-crossing") == "exit-crossing");

    // The default offset (0% for the start, 100% for the end) is omitted.
    CHECK(ParseToText<specified::SingleAnimationRangeStart>(u8"entry 0%") == "entry");
    CHECK(ParseToText<specified::SingleAnimationRangeEnd>(u8"exit 100%") == "exit");
    CHECK(ParseToText<specified::SingleAnimationRangeEnd>(u8"entry 100%") == "entry");
    CHECK(ParseToText<specified::SingleAnimationRangeEnd>(u8"50%") == "50%");

    CHECK(ParseToText<specified::SingleAnimationRangeStart>(u8"cover red") == "<partial>");
    CHECK(ParseToText<specified::SingleAnimationRangeStart>(u8"red") == "<null>");

    ParserContext context {ParserMode::HTMLStandard};
    auto value = ParseSingleAnimationRange(CSSOMString(u8" cover 10% "), context,
                                           css::computed::SingleAnimationRangeType::Start);
    REQUIRE(value);
    CHECK(css::tests::SerialiseForTest(*value) == u8"cover 10%");
    CHECK_FALSE(ParseSingleAnimationRange(CSSOMString(u8"cover red"), context,
                                          css::computed::SingleAnimationRangeType::End));
  }

  TEST_CASE("IsAnimationRangeKeyword: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(IsAnimationRangeKeyword(KeywordId::Cover));
    CHECK(IsAnimationRangeKeyword(KeywordId::EntryCrossing));
    CHECK(IsAnimationRangeKeyword(KeywordId::Normal));
    CHECK_FALSE(IsAnimationRangeKeyword(KeywordId::Auto));
  }
}
