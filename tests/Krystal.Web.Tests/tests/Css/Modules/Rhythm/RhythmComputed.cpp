#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Rhythm/Computed/BlockStepSize.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperSpecifiedConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSpecifiedConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSpecifiedConversion.hpp"
#include "Krystal.Web/Style/Values/SpecifiedConversion.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style block-step-size", "[Style][Values][Rhythm]")
  {
    CHECK(Convert<css::computed::BlockStepSize, PropertyId::BlockStepSize>(u8"none").IsNone());
    CHECK(Convert<css::computed::BlockStepSize, PropertyId::BlockStepSize>(u8"10px").TryLength()
          == css::computed::BlockStepSize::Length {10});
  }
}
