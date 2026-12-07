#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/Color.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/Opacity.hpp"
#include "Krystal.Web/Css/Modules/ColorHDR/Computed/DynamicRangeLimit.hpp"
#include "Krystal.Web/Css/Modules/ColorHDR/Specified/DynamicRangeLimit.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Url.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "SpecifiedConversion: colours", "[Style][SpecifiedConversion][Color]")
  {
    SECTION("Colours")
    {
      CHECK(Convert<css::computed::Color, PropertyId::Color>(u8"red") == css::computed::Color {Colour::red});
      CHECK(Convert<css::computed::Color, PropertyId::Color>(u8"#00ff00")
            == css::computed::Color {SRGBA<uint8> {0, 255, 0}});
      CHECK(Convert<css::computed::Color, PropertyId::Color>(u8"currentcolor").IsCurrentColor());
      CHECK_FALSE(IsInvalid());
    }

    SECTION("Keywords")
    {
      CHECK(Convert<css::computed::Color, PropertyId::BackgroundColor>(u8"transparent")
            == css::computed::Color {Colour::transparentBlack});
    }

    SECTION("Creation resolves currentcolor")
    {
      Style.SetColor(Colour::blue);
      CHECK(Serialised(css::computed::Color {css::computed::CurrentColor {}}) == "rgb(0, 0, 255)");
      CHECK(Serialised(css::computed::Color {Colour::red}) == "rgb(255, 0, 0)");
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "SpecifiedConversion: dynamic range limits",
                   "[Style][SpecifiedConversion]")
  {
    // `dynamic-range-limit` is behind a setting that's off without settings, so the values are built
    // directly.
    CHECK(ConvertSpecified<css::computed::DynamicRangeLimit>(
            *State, css::specified::DynamicRangeLimit {css::keywords::Standard {}})
          == css::computed::DynamicRangeLimit {css::keywords::Standard {}});
    CHECK(ConvertSpecified<css::computed::DynamicRangeLimit>(
            *State, css::specified::DynamicRangeLimit {css::keywords::Constrained {}})
          == css::computed::DynamicRangeLimit {css::keywords::Constrained {}});
    CHECK(Serialised(css::computed::DynamicRangeLimit {css::keywords::NoLimit {}}) == "no-limit");
    CHECK_FALSE(IsInvalid());
  }

  TEST_CASE_METHOD(BuilderFixture, "SpecifiedConversion: opacity", "[Style][SpecifiedConversion]")
  {
    CHECK(Convert<css::computed::Opacity, PropertyId::Opacity>(u8"0.25") == css::computed::Opacity {0.25f});
    CHECK(Convert<css::computed::Opacity, PropertyId::Opacity>(u8"50%") == css::computed::Opacity {0.5f});
    CHECK(Convert<css::computed::Opacity, PropertyId::Opacity>(u8"2") == css::computed::Opacity {1.f});
    CHECK(Convert<css::computed::Opacity, PropertyId::Opacity>(u8"-1") == css::computed::Opacity {0.f});
    CHECK_FALSE(IsInvalid());
  }
}
