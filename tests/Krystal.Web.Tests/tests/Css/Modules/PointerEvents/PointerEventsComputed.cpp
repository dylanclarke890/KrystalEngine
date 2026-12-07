#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/PointerEvents/Computed/TouchAction.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSpecifiedConversion.hpp"
#include "Krystal.Web/Style/Values/SpecifiedConversion.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style touch-action", "[Style][Values][PointerEvents]")
  {
    CHECK(Convert<css::computed::TouchAction, PropertyId::TouchAction>(u8"auto").IsAuto());
    CHECK(Convert<css::computed::TouchAction, PropertyId::TouchAction>(u8"manipulation").IsManipulation());
    auto pans = Convert<css::computed::TouchAction, PropertyId::TouchAction>(u8"pan-x pinch-zoom");
    REQUIRE(pans.IsEnumSet());
    CHECK(Serialised(pans) == "pan-x pinch-zoom");
    CHECK(ConvertToPlatform(pans)
          == EnumSet<web::TouchAction> {web::TouchAction::PanX, web::TouchAction::PinchZoom});
    CHECK(ConvertToPlatform(css::computed::TouchAction {css::keywords::None {}})
          == EnumSet<web::TouchAction> {web::TouchAction::None});
  }
}
