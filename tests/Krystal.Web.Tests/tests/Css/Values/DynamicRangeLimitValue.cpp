#include "Krystal.Web/Css/Values/DynamicRangeLimitValue.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/ColorHDR/Specified/DynamicRangeLimitMix.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    css::specified::DynamicRangeLimit Mix()
    {
      css::specified::DynamicRangeLimitMixParameters parameters;
      parameters.Value.emplace_back(css::specified::DynamicRangeLimitMixComponent {
        css::specified::DynamicRangeLimit {keywords::Standard {}},
        css::specified::DynamicRangeLimitMixPercentage {40_css_percentage}});
      parameters.Value.emplace_back(css::specified::DynamicRangeLimitMixComponent {
        css::specified::DynamicRangeLimit {keywords::NoLimit {}},
        css::specified::DynamicRangeLimitMixPercentage {60_css_percentage}});
      return css::specified::DynamicRangeLimit {css::specified::DynamicRangeLimitMixFunction {
        css::specified::DynamicRangeLimitMixFunctionValue {krys::move(parameters)}}};
    }
  }

  TEST_CASE_METHOD(ValueFixture, "DynamicRangeLimitValue::Create", "[CSS][Values][DynamicRangeLimitValue]")
  {
    auto value = DynamicRangeLimitValue::Create(css::specified::DynamicRangeLimit {keywords::Standard {}});
    CHECK(Is<DynamicRangeLimitValue>(*value));
    CHECK(value->GetDynamicRangeLimit() == css::specified::DynamicRangeLimit {keywords::Standard {}});
  }

  TEST_CASE_METHOD(ValueFixture, "DynamicRangeLimitValue serialisation",
                   "[CSS][Values][DynamicRangeLimitValue]")
  {
    CHECK(CssText(*DynamicRangeLimitValue::Create(css::specified::DynamicRangeLimit {keywords::Standard {}}))
          == "standard");
    CHECK(CssText(*DynamicRangeLimitValue::Create(css::specified::DynamicRangeLimit {keywords::NoLimit {}}))
          == "no-limit");
    CHECK(CssText(*DynamicRangeLimitValue::Create(Mix()))
          == "dynamic-range-limit-mix(standard 40%, no-limit 60%)");
  }

  TEST_CASE_METHOD(ValueFixture, "DynamicRangeLimitValue equality and hashing",
                   "[CSS][Values][DynamicRangeLimitValue]")
  {
    auto standard = DynamicRangeLimitValue::Create(css::specified::DynamicRangeLimit {keywords::Standard {}});
    CHECK(*standard
          == *DynamicRangeLimitValue::Create(css::specified::DynamicRangeLimit {keywords::Standard {}}));
    CHECK_FALSE(*standard
                == *DynamicRangeLimitValue::Create(css::specified::DynamicRangeLimit {keywords::NoLimit {}}));
    CHECK_FALSE(*standard == *DynamicRangeLimitValue::Create(Mix()));
    CHECK(*DynamicRangeLimitValue::Create(Mix()) == *DynamicRangeLimitValue::Create(Mix()));

    // `DynamicRangeLimitValue` has no hash of its own.
    size_t seed = 0uz;
    CHECK_FALSE(standard->AddHash(seed));
  }

  TEST_CASE_METHOD(ValueFixture, "DynamicRangeLimitValue visitation", "[CSS][Values][DynamicRangeLimitValue]")
  {
    CHECK(Children(*DynamicRangeLimitValue::Create(Mix())).empty());
  }
}
