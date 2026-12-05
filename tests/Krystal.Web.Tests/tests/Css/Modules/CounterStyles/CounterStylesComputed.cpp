#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/CounterStyles/Computed/CounterStyle.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::ValueId;

  TEST_CASE_METHOD(BuilderFixture, "Style counter styles", "[Style][Values][CounterStyles]")
  {
    auto counter = ConvertCSSValueToStyle<css::computed::CounterStyle>(
      *State, *css::PrimitiveValue::Create(ValueId::Decimal));
    CHECK(counter == ValueId::Decimal);
  }
}
