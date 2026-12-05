#include "Krystal.Web/Css/Values/RatioValue.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"

namespace krys::web::css::tests
{
  TEST_CASE_METHOD(ValueFixture, "RatioValue::Create", "[CSS][Values][RatioValue]")
  {
    auto ratio = RatioValue::Create(css::specified::Ratio {16_css_number, 9_css_number});
    CHECK(Is<RatioValue>(*ratio));
    CHECK(ratio->GetRatio() == css::specified::Ratio {16_css_number, 9_css_number});
    CHECK(CssText(*ratio) == "16 / 9");
  }

  TEST_CASE_METHOD(ValueFixture, "RatioValue serialisation", "[CSS][Values][RatioValue]")
  {
    CHECK(CssText(*RatioValue::Create(css::specified::Ratio {1.5_css_number, 0.5_css_number}))
          == "1.5 / 0.5");
    // The denominator is always serialised, even when it was omitted.
    CHECK(CssText(*RatioValue::Create(css::specified::Ratio {2_css_number})) == "2 / 1");
  }

  TEST_CASE_METHOD(ValueFixture, "RatioValue equality", "[CSS][Values][RatioValue]")
  {
    auto a = RatioValue::Create(css::specified::Ratio {16_css_number, 9_css_number});
    CHECK(*a == *RatioValue::Create(css::specified::Ratio {16_css_number, 9_css_number}));
    CHECK(*RatioValue::Create(css::specified::Ratio {2_css_number})
          == *RatioValue::Create(css::specified::Ratio {2_css_number, 1_css_number}));
    CHECK_FALSE(*a == *RatioValue::Create(css::specified::Ratio {4_css_number, 9_css_number}));
    CHECK_FALSE(*a == *RatioValue::Create(css::specified::Ratio {16_css_number, 10_css_number}));
  }

  TEST_CASE_METHOD(ValueFixture, "RatioValue has no child values without calc", "[CSS][Values][RatioValue]")
  {
    CHECK(Children(*RatioValue::Create(css::specified::Ratio {16_css_number, 9_css_number})).empty());
  }
}
