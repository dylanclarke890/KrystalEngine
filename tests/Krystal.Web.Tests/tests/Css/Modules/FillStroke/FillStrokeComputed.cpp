#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/FillStroke/Computed/StrokeMiterlimit.hpp"
#include "Krystal.Web/Css/Modules/FillStroke/Computed/StrokeWidth.hpp"
#include "Krystal.Web/Style/Values/Primitives/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style stroke-width converts numbers to pixels",
                   "[Style][Values][FillStroke]")
  {
    CHECK(Serialised(Convert<css::computed::StrokeWidth>(PropertyId::StrokeWidth, u8"2")) == "2px");
    CHECK(Serialised(Convert<css::computed::StrokeWidth>(PropertyId::StrokeWidth, u8"5%")) == "5%");
    CHECK(Convert<css::computed::StrokeMiterlimit>(PropertyId::StrokeMiterlimit, u8"6").Value.Value == 6.f);
  }
}
