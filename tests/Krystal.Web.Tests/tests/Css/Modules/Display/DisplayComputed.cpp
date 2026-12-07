#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Display/Computed/Display.hpp"
#include "Krystal.Web/Css/Modules/Display/Computed/Order.hpp"
#include "Krystal.Web/Css/Modules/Display/Computed/Visibility.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSpecifiedConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSpecifiedConversion.hpp"
#include "Krystal.Web/Style/Values/SpecifiedConversion.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style display values", "[Style][Values][Display]")
  {
    namespace computed = css::computed;

    SECTION("display")
    {
      CHECK(Convert<computed::Display, PropertyId::Display>(u8"inline-flex")
            == computed::Display::InlineFlex);
      CHECK(FromValueId<computed::Display>(ToValueId(computed::Display::FlowRoot))
            == computed::Display::FlowRoot);
      CHECK(Serialised(computed::Display::TableRowGroup) == "table-row-group");
    }

    SECTION("visibility")
    {
      CHECK(Convert<computed::Visibility, PropertyId::Visibility>(u8"collapse")
            == computed::Visibility::Collapse);
      CHECK(Serialised(computed::Visibility::Hidden) == "hidden");
    }

    SECTION("order")
    {
      CHECK(Convert<computed::Order, PropertyId::Order>(u8"-2").Value == -2);
    }
  }
}
