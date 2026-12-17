#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/MathML/Computed/MathDepth.hpp"
#include "Krystal.Web/CSS/MathML/Computed/MathStyle.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeywordConversion.hpp"

namespace krys::web::css::tests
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
    CHECK(Convert<css::computed::MathDepth, PropertyId::MathDepth>(u8"add(2147483647)")
          == css::computed::MathDepth {2'147'483'647});
  }
}
