#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/Gaps/Computed/GapGutter.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeywordConversion.hpp"

namespace krys::web::css::tests
{
  TEST_CASE_METHOD(BuilderFixture, "Style gap values", "[Style][Values][Gaps]")
  {
    CHECK(Convert<css::computed::GapGutter, css::PropertyId::ColumnGap>(u8"normal").IsNormal());
    CHECK(Serialised(Convert<css::computed::GapGutter, css::PropertyId::RowGap>(u8"12px")) == "12px");
    CHECK(Serialised(Convert<css::computed::GapGutter, css::PropertyId::RowGap>(u8"10%")) == "10%");
  }
}
