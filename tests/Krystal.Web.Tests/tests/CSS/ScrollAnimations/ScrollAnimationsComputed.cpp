#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ProgressTimelineAxes.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ProgressTimelineName.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/SingleAnimationRange.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/SingleAnimationRangeName.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ViewTimelineInset.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Generic/ListOrDefaultConversion.hpp"
#include "Krystal.Web/CSS/Values/Generic/ListOrNoneConversion.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeywordConversion.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style scroll timelines", "[Style][Values][ScrollAnimations]")
  {
    auto name =
      ConvertFirstItem<css::computed::ProgressTimelineName, PropertyId::ScrollTimelineName>(u8"--a");
    CHECK(name.Value.Value == u8"--a");
    CHECK(Serialised(name) == "--a");

    auto single = Convert<css::computed::ViewTimelineInset, PropertyId::ViewTimelineInset>(u8"10px 20%");
    const auto &inset = *single.begin();
    CHECK(inset.Start() != inset.End());
    CHECK(Serialised(single) == "10px 20%");
    // The pair serialises minimally.
    CHECK(Serialised(Convert<css::computed::ViewTimelineInset, PropertyId::ViewTimelineInset>(u8"auto auto"))
          == "auto");

    auto insets =
      Convert<css::computed::ViewTimelineInset, PropertyId::ViewTimelineInset>(u8"auto, 5px 10px");
    CHECK(Serialised(insets) == "auto, 5px 10px");
    CHECK(Serialised(css::computed::ViewTimelineInset {css::keywords::Auto {}}) == "auto");

    // One value is for both edges.
    auto calculated =
      Convert<css::computed::ViewTimelineInset, PropertyId::ViewTimelineInset>(u8"calc(10px + 20%)");
    CHECK((*calculated.begin()).Start().IsCalculated());
    CHECK((*calculated.begin()).Start() == (*calculated.begin()).End());
    CHECK(Serialised(css::computed::ProgressTimelineAxes {css::keywords::Block {}}) == "block");
  }

  TEST_CASE_METHOD(BuilderFixture, "Style animation-range", "[Style][Values][ScrollAnimations]")
  {
    auto cover = ConvertFirstItem<css::computed::SingleAnimationRangeStart, PropertyId::AnimationRangeStart>(
      u8"cover 10%");
    CHECK(cover.GetName() == css::computed::SingleAnimationRangeName::Cover);
    CHECK(Serialised(cover) == "cover 10%");
    // The default offset (0% for a start, 100% for an end) is omitted.
    CHECK(
      Serialised(ConvertFirstItem<css::computed::SingleAnimationRangeStart, PropertyId::AnimationRangeStart>(
        u8"entry 0%"))
      == "entry");
    CHECK(Serialised(ConvertFirstItem<css::computed::SingleAnimationRangeEnd, PropertyId::AnimationRangeEnd>(
            u8"exit 100%"))
          == "exit");
    CHECK(Serialised(ConvertFirstItem<css::computed::SingleAnimationRangeEnd, PropertyId::AnimationRangeEnd>(
            u8"exit 0%"))
          == "exit 0%");
    CHECK(
      Serialised(
        ConvertFirstItem<css::computed::SingleAnimationRangeStart, PropertyId::AnimationRangeStart>(u8"20px"))
      == "20px");
    CHECK(ConvertFirstItem<css::computed::SingleAnimationRangeEnd, PropertyId::AnimationRangeEnd>(u8"normal")
            .IsNormal());

    auto viewDefault = css::computed::SingleAnimationRange::DefaultForViewTimeline();
    CHECK(viewDefault.Start.GetName() == css::computed::SingleAnimationRangeName::Cover);
    CHECK(viewDefault.End.HasDefaultOffset());
    CHECK(
      css::computed::SingleAnimationRange {css::keywords::Normal {}, css::keywords::Normal {}}.IsDefault());

    CHECK(ConvertSingleAnimationRangeNameToKeywordId(css::computed::SingleAnimationRangeName::EntryCrossing)
          == css::KeywordId::EntryCrossing);
    CHECK(ConvertKeywordIdToSingleAnimationRangeName(css::KeywordId::Exit)
          == css::computed::SingleAnimationRangeName::Exit);
    CHECK(ConvertRangeStringToSingleTimelineRangeName(u8"contain")
          == css::computed::SingleAnimationRangeName::Contain);
    CHECK(ConvertSingleAnimationRangeNameToRangeString(css::computed::SingleAnimationRangeName::ExitCrossing)
          == u8"exit-crossing");

    auto withoutElement = ConvertRangeEdgeWithoutElement<css::computed::SingleAnimationRangeStart>(
      css::SpecifiedValue<PropertyId::AnimationRangeStart>(
        Parse(PropertyId::AnimationRangeStart, u8"contain 25%"))[0]);
    REQUIRE(withoutElement);
    CHECK(withoutElement->GetName() == css::computed::SingleAnimationRangeName::Contain);
  }
}
