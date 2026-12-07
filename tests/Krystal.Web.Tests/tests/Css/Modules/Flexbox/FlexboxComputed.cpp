#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Flexbox/Computed/FlexBasis.hpp"
#include "Krystal.Web/Css/Modules/Flexbox/Computed/FlexGrow.hpp"
#include "Krystal.Web/Css/Modules/Flexbox/Computed/FlexShrink.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Computed/PreferredSize.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperSpecifiedConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSpecifiedConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSpecifiedConversion.hpp"

namespace krys::web::style::tests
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
