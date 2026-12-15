#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Flexbox/Computed/FlexBasis.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/AspectRatio.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/BoxSizing.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/ContainIntrinsicSize.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/MaximumSize.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/MinimumSize.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/PreferredSize.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/CSS/Values/Keywords/PlatformKeywords.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;
  using namespace css::literals;

  TEST_CASE_METHOD(BuilderFixture, "Style sizes", "[Style][Values][Sizing]")
  {
    SECTION("Preferred sizes")
    {
      CHECK(Convert<css::computed::PreferredSize, PropertyId::Width>(u8"auto").IsAuto());
      CHECK(Convert<css::computed::PreferredSize, PropertyId::Width>(u8"min-content").IsMinContent());
      CHECK(Convert<css::computed::PreferredSize, PropertyId::Width>(u8"fit-content").IsFitContent());
      CHECK(Convert<css::computed::PreferredSize, PropertyId::Width>(u8"10px")
            == css::computed::PreferredSize {10_css_px});
      CHECK(Convert<css::computed::PreferredSize, PropertyId::Height>(u8"50%")
            == css::computed::PreferredSize {50_css_percentage});
      CHECK(Serialised(Convert<css::computed::PreferredSize, PropertyId::Width>(u8"max-content"))
            == "max-content");
    }

    SECTION("Minimum and maximum sizes")
    {
      CHECK(Convert<css::computed::MinimumSize, PropertyId::MinWidth>(u8"auto").IsAuto());
      CHECK(Convert<css::computed::MinimumSize, PropertyId::MinWidth>(u8"1px")
            == css::computed::MinimumSize {1_css_px});
      CHECK(Convert<css::computed::MaximumSize, PropertyId::MaxWidth>(u8"none").IsNone());
      CHECK(Convert<css::computed::MaximumSize, PropertyId::MaxHeight>(u8"max-content").IsMaxContent());
    }

    SECTION("Conversions between the size types")
    {
      auto size = Convert<css::computed::PreferredSize, PropertyId::Width>(u8"20px");
      CHECK(size.AsMinimumSize() == css::computed::MinimumSize {20_css_px});
      CHECK(size.AsFlexBasis() == css::computed::FlexBasis {20_css_px});
      CHECK(css::computed::PreferredSize {css::keywords::Auto {}}.AsMinimumSize().IsAuto());
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style AspectRatio", "[Style][Values][Sizing]")
  {
    CHECK(Convert<css::computed::AspectRatio, PropertyId::AspectRatio>(u8"auto").IsAuto());

    auto ratio = Convert<css::computed::AspectRatio, PropertyId::AspectRatio>(u8"16 / 9");
    REQUIRE(ratio.IsRatio());
    CHECK(ratio.Width() == 16);
    CHECK(ratio.Height() == 9);
    CHECK(Serialised(ratio) == "16 / 9");

    auto autoAndRatio = Convert<css::computed::AspectRatio, PropertyId::AspectRatio>(u8"auto 2 / 1");
    CHECK(autoAndRatio.IsAutoAndRatio());
    CHECK(autoAndRatio.HasRatio());
    CHECK(Serialised(autoAndRatio) == "auto 2 / 1");

    CHECK(Convert<css::computed::AspectRatio, PropertyId::AspectRatio>(u8"0 / 1").IsAutoZero());
    CHECK_FALSE(IsInvalid());

    SECTION("Blending interpolates the logical ratio")
    {
      ComputedStyle aStyle {ComputedStyle::Create()};
      aStyle.SetAspectRatio(css::computed::Ratio {1, 1});
      ComputedStyle bStyle {ComputedStyle::Create()};
      bStyle.SetAspectRatio(css::computed::Ratio {4, 1});
      CHECK(aStyle.LogicalAspectRatio() == 1);
      CHECK(bStyle.LogicalAspectRatio() == 4);

      // Vertical writing modes swap the ratio.
      bStyle.SetWritingMode(StyleWritingMode::VerticalRl);
      CHECK(bStyle.LogicalAspectRatio() == 0.25);
      bStyle.SetWritingMode(StyleWritingMode::HorizontalTb);

      CHECK(css::CanBlend(css::computed::AspectRatio {css::computed::Ratio {1, 1}},
                          css::computed::AspectRatio {css::computed::Ratio {4, 1}}));
      CHECK_FALSE(
        css::CanBlend(css::computed::AspectRatio {css::computed::Ratio {1, 1}},
                      css::computed::AspectRatio {css::keywords::Auto {}, css::computed::Ratio {4, 1}}));
      auto blended = css::Blend(css::computed::AspectRatio {css::computed::Ratio {1, 1}},
                                css::computed::AspectRatio {css::computed::Ratio {4, 1}},
                                css::lerp::Context {aStyle, bStyle, 0.5});
      CHECK(blended.Width() == 2);
      CHECK(blended.Height() == 1);
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style ContainIntrinsicSize", "[Style][Values][Sizing]")
  {
    CHECK(Convert<css::computed::ContainIntrinsicSize, PropertyId::ContainIntrinsicWidth>(u8"none").IsNone());

    auto length = Convert<css::computed::ContainIntrinsicSize, PropertyId::ContainIntrinsicWidth>(u8"10px");
    CHECK(length.HasLength());
    CHECK(length.TryLength() == css::computed::ContainIntrinsicSize::Length {10});
    CHECK(Serialised(length) == "10px");

    auto autoLength =
      Convert<css::computed::ContainIntrinsicSize, PropertyId::ContainIntrinsicWidth>(u8"auto 20px");
    CHECK(autoLength.HasAuto());
    CHECK(autoLength.HasLength());
    CHECK(Serialised(autoLength) == "auto 20px");

    auto autoNone =
      Convert<css::computed::ContainIntrinsicSize, PropertyId::ContainIntrinsicWidth>(u8"auto none");
    CHECK(autoNone.IsAutoAndNone());
    CHECK(Serialised(autoNone) == "auto none");
    CHECK(length.AddingAuto()
          == css::computed::ContainIntrinsicSize {css::keywords::Auto {},
                                                  css::computed::ContainIntrinsicSize::Length {10}});
    CHECK_FALSE(IsInvalid());

    auto blended = css::Blend(length, css::computed::ContainIntrinsicSize {30_css_px}, BlendingContext {0.5});
    CHECK(blended.TryLength() == css::computed::ContainIntrinsicSize::Length {20});
  }

  TEST_CASE_METHOD(BuilderFixture, "Style box-sizing", "[Style][Values][Sizing]")
  {
    using css::computed::BoxSizing;

    CHECK(Convert<computed::BoxSizing, PropertyId::BoxSizing>(u8"border-box")
          == computed::BoxSizing::BorderBox);
    CHECK(css::FromKeywordId<computed::BoxSizing>(css::ToKeywordId(computed::BoxSizing::ContentBox))
          == computed::BoxSizing::ContentBox);
    CHECK(Serialised(computed::BoxSizing::BorderBox) == "border-box");
  }
}
