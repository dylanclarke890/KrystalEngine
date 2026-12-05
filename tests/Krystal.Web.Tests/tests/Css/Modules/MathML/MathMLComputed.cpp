#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/MathML/Computed/MathDepth.hpp"
#include "Krystal.Web/Css/Modules/MathML/Computed/MathStyle.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style math-depth", "[Style][Values][MathML]")
  {
    CHECK(Convert<css::computed::MathDepth>(PropertyId::MathDepth, u8"4") == css::computed::MathDepth {4});

    ParentStyle.SetMathDepth(css::computed::MathDepth {2});
    CHECK(Convert<css::computed::MathDepth>(PropertyId::MathDepth, u8"auto-add")
          == css::computed::MathDepth {2});
    ParentStyle.SetMathStyle(css::computed::MathStyle::Compact);
    CHECK(Convert<css::computed::MathDepth>(PropertyId::MathDepth, u8"auto-add")
          == css::computed::MathDepth {3});
    CHECK(Convert<css::computed::MathDepth>(PropertyId::MathDepth, u8"add(3)")
          == css::computed::MathDepth {5});
  }
}
