#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/ProgressTimelineAxes.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/ProgressTimelineName.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/SingleAnimationRange.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/SingleAnimationRangeName.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/ViewTimelineInsets.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style scroll timelines", "[Style][Values][ScrollAnimations]")
  {
    auto name = Convert<css::computed::ProgressTimelineName>(PropertyId::ScrollTimelineName, u8"--a");
    CHECK(name.Value.Value == u8"--a");
    CHECK(Serialised(name) == "--a");

    auto single = Convert<css::computed::ViewTimelineInsets>(PropertyId::ViewTimelineInset, u8"10px 20%");
    const auto &inset = *single.begin();
    CHECK(inset.Start() != inset.End());
    CHECK(Serialised(single) == "10px 20%");
    // The pair serialises minimally.
    CHECK(Serialised(Convert<css::computed::ViewTimelineInsets>(PropertyId::ViewTimelineInset, u8"auto auto"))
          == "auto");

    auto insets =
      Convert<css::computed::ViewTimelineInsets>(PropertyId::ViewTimelineInset, u8"auto, 5px 10px");
    CHECK(Serialised(insets) == "auto, 5px 10px");
    CHECK(Serialised(css::computed::ViewTimelineInsets {css::keywords::Auto {}}) == "auto");
    CHECK(Serialised(css::computed::ProgressTimelineAxes {css::keywords::Block {}}) == "block");
  }

  TEST_CASE_METHOD(BuilderFixture, "Style animation-range", "[Style][Values][ScrollAnimations]")
  {
    auto cover =
      Convert<css::computed::SingleAnimationRangeStart>(PropertyId::AnimationRangeStart, u8"cover 10%");
    CHECK(cover.GetName() == css::computed::SingleAnimationRangeName::Cover);
    CHECK(Serialised(cover) == "cover 10%");
    // The default offset (0% for a start, 100% for an end) is omitted.
    CHECK(Serialised(
            Convert<css::computed::SingleAnimationRangeStart>(PropertyId::AnimationRangeStart, u8"entry 0%"))
          == "entry");
    CHECK(Serialised(
            Convert<css::computed::SingleAnimationRangeEnd>(PropertyId::AnimationRangeEnd, u8"exit 100%"))
          == "exit");
    CHECK(
      Serialised(Convert<css::computed::SingleAnimationRangeEnd>(PropertyId::AnimationRangeEnd, u8"exit 0%"))
      == "exit 0%");
    CHECK(
      Serialised(Convert<css::computed::SingleAnimationRangeStart>(PropertyId::AnimationRangeStart, u8"20px"))
      == "20px");
    CHECK(
      Convert<css::computed::SingleAnimationRangeEnd>(PropertyId::AnimationRangeEnd, u8"normal").IsNormal());

    auto viewDefault = css::computed::SingleAnimationRange::DefaultForViewTimeline();
    CHECK(viewDefault.Start.GetName() == css::computed::SingleAnimationRangeName::Cover);
    CHECK(viewDefault.End.HasDefaultOffset());
    CHECK(
      css::computed::SingleAnimationRange {css::keywords::Normal {}, css::keywords::Normal {}}.IsDefault());

    CHECK(ConvertSingleAnimationRangeNameToValueId(css::computed::SingleAnimationRangeName::EntryCrossing)
          == css::ValueId::EntryCrossing);
    CHECK(ConvertValueIdToSingleAnimationRangeName(css::ValueId::Exit)
          == css::computed::SingleAnimationRangeName::Exit);
    CHECK(ConvertRangeStringToSingleTimelineRangeName(u8"contain")
          == css::computed::SingleAnimationRangeName::Contain);
    CHECK(ConvertSingleAnimationRangeNameToRangeString(css::computed::SingleAnimationRangeName::ExitCrossing)
          == u8"exit-crossing");

    auto deprecated = DeprecatedConvertCSSValueToStyle<css::computed::SingleAnimationRangeStart>(
      nullptr, *Parse(PropertyId::AnimationRangeStart, u8"contain 25%"));
    REQUIRE(deprecated);
    CHECK(deprecated->GetName() == css::computed::SingleAnimationRangeName::Contain);
  }
}
