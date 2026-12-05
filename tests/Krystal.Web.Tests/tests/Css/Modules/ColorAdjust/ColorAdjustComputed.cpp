#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/ColorAdjust/Computed/ColorScheme.hpp"
#include "Krystal.Web/Css/Modules/ColorAdjust/Computed/PrintColorAdjust.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style color-scheme", "[Style][Values][ColorAdjust]")
  {
    CHECK(Convert<css::computed::ColorScheme>(PropertyId::ColorScheme, u8"normal").IsNormal());
    auto scheme = Convert<css::computed::ColorScheme>(PropertyId::ColorScheme, u8"light dark");
    CHECK(scheme.GetColorScheme()
          == EnumSet<web::ColorScheme> {web::ColorScheme::Light, web::ColorScheme::Dark});
    CHECK(Serialised(scheme) == "light dark");
    auto only = Convert<css::computed::ColorScheme>(PropertyId::ColorScheme, u8"dark only");
    CHECK(only.Only);
    CHECK(only.GetColorScheme() == EnumSet<web::ColorScheme> {web::ColorScheme::Dark});
    CHECK(Serialised(only) == "dark only");
    CHECK(Created(only) == "dark only");
    CHECK(Serialised(css::computed::ColorScheme {css::keywords::Normal {}}) == "normal");
  }

  TEST_CASE_METHOD(BuilderFixture, "Style print-color-adjust", "[Style][Values][ColorAdjust]")
  {
    using css::computed::PrintColorAdjust;

    CHECK(Convert<PrintColorAdjust>(PropertyId::PrintColorAdjust, u8"exact") == PrintColorAdjust::Exact);
    CHECK(FromValueId<PrintColorAdjust>(ToValueId(PrintColorAdjust::Economy)) == PrintColorAdjust::Economy);
    CHECK(Serialised(PrintColorAdjust::Exact) == "exact");
  }
}
