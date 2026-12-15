#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/ColorAdjust/Computed/ColorScheme.hpp"
#include "Krystal.Web/CSS/ColorAdjust/Computed/PrintColorAdjust.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeywordConversion.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style color-scheme", "[Style][Values][ColorAdjust]")
  {
    CHECK(Convert<css::computed::ColorScheme, PropertyId::ColorScheme>(u8"normal").IsNormal());
    auto scheme = Convert<css::computed::ColorScheme, PropertyId::ColorScheme>(u8"light dark");
    CHECK(scheme.GetColorScheme()
          == EnumSet<css::computed::ColorSchemeValue> {css::computed::ColorSchemeValue::Light,
                                                       css::computed::ColorSchemeValue::Dark});
    CHECK(Serialised(scheme) == "light dark");
    auto only = Convert<css::computed::ColorScheme, PropertyId::ColorScheme>(u8"dark only");
    CHECK(only.Only);
    CHECK(only.GetColorScheme()
          == EnumSet<css::computed::ColorSchemeValue> {css::computed::ColorSchemeValue::Dark});
    CHECK(Serialised(only) == "dark only");
    CHECK(Serialised(css::computed::ColorScheme {css::keywords::Normal {}}) == "normal");
  }

  TEST_CASE_METHOD(BuilderFixture, "Style print-color-adjust", "[Style][Values][ColorAdjust]")
  {
    using css::computed::PrintColorAdjust;

    CHECK(Convert<computed::PrintColorAdjust, PropertyId::PrintColorAdjust>(u8"exact")
          == computed::PrintColorAdjust::Exact);
    CHECK(
      css::FromKeywordId<computed::PrintColorAdjust>(css::ToKeywordId(computed::PrintColorAdjust::Economy))
      == computed::PrintColorAdjust::Economy);
    CHECK(Serialised(computed::PrintColorAdjust::Exact) == "exact");
  }
}
