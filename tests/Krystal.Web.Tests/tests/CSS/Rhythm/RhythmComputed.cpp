#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/Rhythm/Computed/BlockStepSize.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeywordConversion.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style block-step-size", "[Style][Values][Rhythm]")
  {
    CHECK(Convert<css::computed::BlockStepSize, PropertyId::BlockStepSize>(u8"none").IsNone());
    CHECK(Convert<css::computed::BlockStepSize, PropertyId::BlockStepSize>(u8"10px").TryLength()
          == css::computed::BlockStepSize::Length {10});
  }
}
