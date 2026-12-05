#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/ProgressTimelineAxes.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/ProgressTimelineName.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/ViewTimelineInsets.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Style/Values/Primitives/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesSerialisation.hpp"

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
}
