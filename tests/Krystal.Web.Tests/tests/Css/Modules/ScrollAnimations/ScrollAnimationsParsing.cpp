#include "Krystal.Web/Css/Modules/ScrollAnimations/ScrollAnimationsParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Animations/Specified/SingleAnimationTimeline.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/SingleAnimationRange.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Specified/SingleAnimationRange.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Specified/ViewTimelineInsetItem.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ConsumeToText;

  TEST_CASE("parse_property(ConsumeSingleAnimationTimeline) scroll()", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"scroll()", ConsumeSingleAnimationTimeline) == "scroll()");
    CHECK(ConsumeToText(u8"scroll(root)", ConsumeSingleAnimationTimeline) == "scroll(root)");
    CHECK(ConsumeToText(u8"scroll(self x)", ConsumeSingleAnimationTimeline) == "scroll(self x)");

    // The default scroller and axis are omitted.
    CHECK(ConsumeToText(u8"scroll(inline nearest)", ConsumeSingleAnimationTimeline) == "scroll(inline)");

    CHECK(ConsumeToText(u8"scroll(root root)", ConsumeSingleAnimationTimeline) == "<null>");
    CHECK(ConsumeToText(u8"scroll(1px)", ConsumeSingleAnimationTimeline) == "<null>");
  }

  TEST_CASE("parse_property(ConsumeSingleAnimationTimeline) view()", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"view()", ConsumeSingleAnimationTimeline) == "view()");
    CHECK(ConsumeToText(u8"view(x)", ConsumeSingleAnimationTimeline) == "view(x)");
    CHECK(ConsumeToText(u8"view(10px)", ConsumeSingleAnimationTimeline) == "view(10px)");
    CHECK(ConsumeToText(u8"view(block 10px 20%)", ConsumeSingleAnimationTimeline) == "view(10px 20%)");
    CHECK(ConsumeToText(u8"view(auto 5px x)", ConsumeSingleAnimationTimeline) == "view(x auto 5px)");

    // The default axis and insets, and an end inset the same as the start's, are omitted.
    CHECK(ConsumeToText(u8"view(block auto auto)", ConsumeSingleAnimationTimeline) == "view()");
    CHECK(ConsumeToText(u8"view(5px 5px)", ConsumeSingleAnimationTimeline) == "view(5px)");
    CHECK(ConsumeToText(u8"view(y auto 5px)", ConsumeSingleAnimationTimeline) == "view(y auto 5px)");

    CHECK(ConsumeToText(u8"view(x x)", ConsumeSingleAnimationTimeline) == "<null>");
    CHECK(ConsumeToText(u8"view(red)", ConsumeSingleAnimationTimeline) == "<null>");
  }

  TEST_CASE("parse_property(ConsumeSingleViewTimelineInsetItem)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"auto", ConsumeSingleViewTimelineInsetItem) == "auto");
    CHECK(ConsumeToText(u8"10px", ConsumeSingleViewTimelineInsetItem) == "10px");
    CHECK(ConsumeToText(u8"10px 10px", ConsumeSingleViewTimelineInsetItem) == "10px");
    CHECK(ConsumeToText(u8"10% auto", ConsumeSingleViewTimelineInsetItem) == "10% auto");
    CHECK(ConsumeToText(u8"red", ConsumeSingleViewTimelineInsetItem) == "<null>");

    ParserContext context {ParserMode::HTMLStandard};
    auto value = ParseSingleViewTimelineInsetItem(CSSOMString(u8" 10px 20% "), context);
    REQUIRE(value);
    CHECK(css::tests::SerialiseForTest(*value) == u8"10px 20%");
    CHECK_FALSE(ParseSingleViewTimelineInsetItem(CSSOMString(u8"10px red"), context));
  }

  TEST_CASE("parse_property(ConsumeSingleAnimationRange)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"normal", ConsumeSingleAnimationRangeStart) == "normal");
    CHECK(ConsumeToText(u8"cover", ConsumeSingleAnimationRangeStart) == "cover");
    CHECK(ConsumeToText(u8"contain 10%", ConsumeSingleAnimationRangeStart) == "contain 10%");
    CHECK(ConsumeToText(u8"20px", ConsumeSingleAnimationRangeStart) == "20px");
    CHECK(ConsumeToText(u8"exit-crossing", ConsumeSingleAnimationRangeStart) == "exit-crossing");

    // The default offset (0% for the start, 100% for the end) is omitted.
    CHECK(ConsumeToText(u8"entry 0%", ConsumeSingleAnimationRangeStart) == "entry");
    CHECK(ConsumeToText(u8"exit 100%", ConsumeSingleAnimationRangeEnd) == "exit");
    CHECK(ConsumeToText(u8"entry 100%", ConsumeSingleAnimationRangeEnd) == "entry");
    CHECK(ConsumeToText(u8"50%", ConsumeSingleAnimationRangeEnd) == "50%");

    CHECK(ConsumeToText(u8"cover red", ConsumeSingleAnimationRangeStart) == "<partial>");
    CHECK(ConsumeToText(u8"red", ConsumeSingleAnimationRangeStart) == "<null>");

    ParserContext context {ParserMode::HTMLStandard};
    auto value = ParseSingleAnimationRange(CSSOMString(u8" cover 10% "), context,
                                           css::computed::SingleAnimationRangeType::Start);
    REQUIRE(value);
    CHECK(css::tests::SerialiseForTest(*value) == u8"cover 10%");
    CHECK_FALSE(ParseSingleAnimationRange(CSSOMString(u8"cover red"), context,
                                          css::computed::SingleAnimationRangeType::End));
  }

  TEST_CASE("parse_property(IsAnimationRangeKeyword)", "[CSS][Properties][Consumers]")
  {
    CHECK(IsAnimationRangeKeyword(ValueId::Cover));
    CHECK(IsAnimationRangeKeyword(ValueId::EntryCrossing));
    CHECK(IsAnimationRangeKeyword(ValueId::Normal));
    CHECK_FALSE(IsAnimationRangeKeyword(ValueId::Auto));
  }
}
