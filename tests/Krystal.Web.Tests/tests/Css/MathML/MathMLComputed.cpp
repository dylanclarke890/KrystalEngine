#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/MathML/Computed/MathDepth.hpp"
#include "Krystal.Web/Css/MathML/Computed/MathStyle.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordConversion.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordSerialisation.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueOrKeywordConversion.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style math-depth", "[Style][Values][MathML]")
  {
    CHECK(Convert<css::computed::MathDepth, PropertyId::MathDepth>(u8"4") == css::computed::MathDepth {4});

    ParentStyle.SetMathDepth(css::computed::MathDepth {2});
    CHECK(Convert<css::computed::MathDepth, PropertyId::MathDepth>(u8"auto-add")
          == css::computed::MathDepth {2});
    ParentStyle.SetMathStyle(css::computed::MathStyle::Compact);
    CHECK(Convert<css::computed::MathDepth, PropertyId::MathDepth>(u8"auto-add")
          == css::computed::MathDepth {3});
    CHECK(Convert<css::computed::MathDepth, PropertyId::MathDepth>(u8"add(3)")
          == css::computed::MathDepth {5});
  }
}
