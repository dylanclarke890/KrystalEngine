#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/Flexbox/Computed/FlexBasis.hpp"
#include "Krystal.Web/CSS/Flexbox/Computed/FlexGrow.hpp"
#include "Krystal.Web/CSS/Flexbox/Computed/FlexShrink.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/PreferredSize.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;
  using namespace css::literals;

  TEST_CASE_METHOD(BuilderFixture, "Style flex values", "[Style][Values][Flexbox]")
  {
    CHECK(Convert<css::computed::FlexBasis, PropertyId::FlexBasis>(u8"content").IsContent());
    CHECK_FALSE(Convert<css::computed::FlexBasis, PropertyId::FlexBasis>(u8"content").TryPreferredSize());
    CHECK(Convert<css::computed::FlexBasis, PropertyId::FlexBasis>(u8"auto").IsAuto());
    CHECK(Convert<css::computed::FlexBasis, PropertyId::FlexBasis>(u8"10px").TryPreferredSize()
          == css::computed::PreferredSize {10_css_px});
    CHECK(Convert<css::computed::FlexGrow, PropertyId::FlexGrow>(u8"2.5").Value == 2.5f);
    CHECK(Convert<css::computed::FlexShrink, PropertyId::FlexShrink>(u8"0").Value == 0.f);
  }
}
