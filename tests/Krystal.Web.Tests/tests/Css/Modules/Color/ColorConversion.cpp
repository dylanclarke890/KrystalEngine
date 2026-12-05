#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/Color.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/Opacity.hpp"
#include "Krystal.Web/Css/Modules/ColorHDR/Computed/DynamicRangeLimit.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "CSSValueConversion: colours", "[Style][CSSValueConversion][Color]")
  {
    SECTION("Colours")
    {
      CHECK(Convert<css::computed::Color>(PropertyId::Color, u8"red") == css::computed::Color {Colour::red});
      CHECK(Convert<css::computed::Color>(PropertyId::Color, u8"#00ff00")
            == css::computed::Color {SRGBA<uint8> {0, 255, 0}});
      CHECK(Convert<css::computed::Color>(PropertyId::Color, u8"currentcolor").IsCurrentColor());
      CHECK_FALSE(IsInvalid());
    }

    SECTION("Keywords")
    {
      CHECK(Convert<css::computed::Color>(PropertyId::BackgroundColor, u8"transparent")
            == css::computed::Color {Colour::transparentBlack});
    }

    SECTION("A non-colour value is invalid at computed-value time")
    {
      CHECK(ConvertCSSValueToStyle<css::computed::Color>(*State, *css::PrimitiveValue::Create(3))
            == css::computed::Color {Colour {}});
      CHECK(IsInvalid());
    }

    SECTION("Creation resolves currentcolor")
    {
      Style.SetColor(Colour::blue);
      CHECK(Created(css::computed::Color {css::computed::CurrentColor {}}) == "rgb(0, 0, 255)");
      CHECK(Created(css::computed::Color {Colour::red}) == "rgb(255, 0, 0)");
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "CSSValueConversion: dynamic range limits", "[Style][CSSValueConversion]")
  {
    // `dynamic-range-limit` is behind a setting that's off without settings, so the values are built
    // directly.
    CHECK(ConvertCSSValueToStyle<css::computed::DynamicRangeLimit>(
            *State, *css::PrimitiveValue::Create(css::ValueId::Standard))
          == css::computed::DynamicRangeLimit {css::keywords::Standard {}});
    CHECK(ConvertCSSValueToStyle<css::computed::DynamicRangeLimit>(
            *State, *css::PrimitiveValue::Create(css::ValueId::Constrained))
          == css::computed::DynamicRangeLimit {css::keywords::Constrained {}});
    CHECK(Created(css::computed::DynamicRangeLimit {css::keywords::NoLimit {}}) == "no-limit");
    CHECK_FALSE(IsInvalid());

    CHECK(ConvertCSSValueToStyle<css::computed::DynamicRangeLimit>(
            *State, *css::PrimitiveValue::Create(css::ValueId::Auto))
          == css::computed::DynamicRangeLimit {css::keywords::NoLimit {}});
    CHECK(IsInvalid());
  }

  TEST_CASE_METHOD(BuilderFixture, "CSSValueConversion: opacity", "[Style][CSSValueConversion]")
  {
    CHECK(Convert<css::computed::Opacity>(PropertyId::Opacity, u8"0.25") == css::computed::Opacity {0.25f});
    CHECK(Convert<css::computed::Opacity>(PropertyId::Opacity, u8"50%") == css::computed::Opacity {0.5f});
    CHECK(Convert<css::computed::Opacity>(PropertyId::Opacity, u8"2") == css::computed::Opacity {1.f});
    CHECK(Convert<css::computed::Opacity>(PropertyId::Opacity, u8"-1") == css::computed::Opacity {0.f});
    CHECK_FALSE(IsInvalid());

    CHECK(ConvertCSSValueToStyle<css::computed::Opacity>(*State, *css::ValueList::CreateSpaceSeparated({}))
          == css::computed::Opacity {1.f});
    CHECK(IsInvalid());
  }
}
