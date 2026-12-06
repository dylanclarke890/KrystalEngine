#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Ratio.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using TypedRatio = TypedValue<css::specified::Ratio>;
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<Ratio>::Create", "[CSS][Values][TypedValue]")
  {
    auto ratio = TypedRatio::Create(css::specified::Ratio {16_css_number, 9_css_number});
    CHECK(Is<TypedRatio>(*ratio));
    CHECK(ratio->Get() == css::specified::Ratio {16_css_number, 9_css_number});
    CHECK(CssText(*ratio) == "16 / 9");
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<Ratio> serialisation", "[CSS][Values][TypedValue]")
  {
    CHECK(CssText(*TypedRatio::Create(css::specified::Ratio {1.5_css_number, 0.5_css_number}))
          == "1.5 / 0.5");
    // The denominator is always serialised, even when it was omitted.
    CHECK(CssText(*TypedRatio::Create(css::specified::Ratio {2_css_number})) == "2 / 1");
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<Ratio> equality", "[CSS][Values][TypedValue]")
  {
    auto a = TypedRatio::Create(css::specified::Ratio {16_css_number, 9_css_number});
    CHECK(*a == *TypedRatio::Create(css::specified::Ratio {16_css_number, 9_css_number}));
    CHECK(*TypedRatio::Create(css::specified::Ratio {2_css_number})
          == *TypedRatio::Create(css::specified::Ratio {2_css_number, 1_css_number}));
    CHECK_FALSE(*a == *TypedRatio::Create(css::specified::Ratio {4_css_number, 9_css_number}));
    CHECK_FALSE(*a == *TypedRatio::Create(css::specified::Ratio {16_css_number, 10_css_number}));
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<Ratio> has no child values without calc",
                   "[CSS][Values][TypedValue]")
  {
    CHECK(Children(*TypedRatio::Create(css::specified::Ratio {16_css_number, 9_css_number})).empty());
  }
}
