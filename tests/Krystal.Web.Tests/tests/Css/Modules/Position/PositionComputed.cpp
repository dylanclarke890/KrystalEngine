#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Position/Computed/Inset.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;
  using namespace css::literals;

  TEST_CASE_METHOD(BuilderFixture, "Style Inset", "[Style][Values][Position]")
  {
    CHECK(Convert<css::computed::InsetEdge>(PropertyId::Top, u8"auto").IsAuto());
    CHECK(Convert<css::computed::InsetEdge>(PropertyId::Top, u8"-1em")
          == css::computed::InsetEdge {-16_css_px});
    CHECK(Serialised(css::computed::InsetBox {
            css::computed::InsetEdge {css::keywords::Auto {}}, css::computed::InsetEdge {1_css_px},
            css::computed::InsetEdge {css::keywords::Auto {}}, css::computed::InsetEdge {1_css_px}})
          == "auto 1px");
  }
}
