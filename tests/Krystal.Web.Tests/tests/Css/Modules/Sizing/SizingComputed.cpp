#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Computed/AspectRatio.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Computed/BoxSizing.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Computed/ContainIntrinsicSize.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Computed/MaximumSize.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Computed/MinimumSize.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Computed/PreferredSize.hpp"
#include "Krystal.Web/Css/Values/RatioValue.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"
#include "Krystal.Web/Style/Values/Flexbox/FlexBasis.hpp"
#include "Krystal.Web/Style/Values/Flexbox/FlexGrow.hpp"
#include "Krystal.Web/Style/Values/Flexbox/FlexShrink.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Style/Values/Primitives/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;
  using namespace css::literals;

  TEST_CASE_METHOD(BuilderFixture, "Style sizes", "[Style][Values][Sizing]")
  {
    SECTION("Preferred sizes")
    {
      CHECK(Convert<css::computed::PreferredSize>(PropertyId::Width, u8"auto").IsAuto());
      CHECK(Convert<css::computed::PreferredSize>(PropertyId::Width, u8"min-content").IsMinContent());
      CHECK(Convert<css::computed::PreferredSize>(PropertyId::Width, u8"fit-content").IsFitContent());
      CHECK(Convert<css::computed::PreferredSize>(PropertyId::Width, u8"10px")
            == css::computed::PreferredSize {10_css_px});
      CHECK(Convert<css::computed::PreferredSize>(PropertyId::Height, u8"50%")
            == css::computed::PreferredSize {50_css_percentage});
      CHECK(Serialised(Convert<css::computed::PreferredSize>(PropertyId::Width, u8"max-content"))
            == "max-content");
    }

    SECTION("Minimum and maximum sizes")
    {
      CHECK(Convert<css::computed::MinimumSize>(PropertyId::MinWidth, u8"auto").IsAuto());
      CHECK(Convert<css::computed::MinimumSize>(PropertyId::MinWidth, u8"1px")
            == css::computed::MinimumSize {1_css_px});
      CHECK(Convert<css::computed::MaximumSize>(PropertyId::MaxWidth, u8"none").IsNone());
      CHECK(Convert<css::computed::MaximumSize>(PropertyId::MaxHeight, u8"max-content").IsMaxContent());
    }

    SECTION("Conversions between the size types")
    {
      auto size = Convert<css::computed::PreferredSize>(PropertyId::Width, u8"20px");
      CHECK(size.AsMinimumSize() == css::computed::MinimumSize {20_css_px});
      CHECK(size.AsFlexBasis() == FlexBasis {20_css_px});
      CHECK(css::computed::PreferredSize {css::keywords::Auto {}}.AsMinimumSize().IsAuto());
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style AspectRatio", "[Style][Values][Sizing]")
  {
    CHECK(Convert<css::computed::AspectRatio>(PropertyId::AspectRatio, u8"auto").IsAuto());

    auto ratio = Convert<css::computed::AspectRatio>(PropertyId::AspectRatio, u8"16 / 9");
    REQUIRE(ratio.IsRatio());
    CHECK(ratio.Width() == 16);
    CHECK(ratio.Height() == 9);
    CHECK(Serialised(ratio) == "16 / 9");

    auto autoAndRatio = Convert<css::computed::AspectRatio>(PropertyId::AspectRatio, u8"auto 2 / 1");
    CHECK(autoAndRatio.IsAutoAndRatio());
    CHECK(autoAndRatio.HasRatio());
    CHECK(Serialised(autoAndRatio) == "auto 2 / 1");

    CHECK(Convert<css::computed::AspectRatio>(PropertyId::AspectRatio, u8"0 / 1").IsAutoZero());
    CHECK_FALSE(IsInvalid());

    SECTION("Blending interpolates the logical ratio")
    {
      RenderStyle aStyle {RenderStyle::Create()};
      aStyle.SetAspectRatio(Ratio {1, 1});
      RenderStyle bStyle {RenderStyle::Create()};
      bStyle.SetAspectRatio(Ratio {4, 1});
      CHECK(aStyle.LogicalAspectRatio() == 1);
      CHECK(bStyle.LogicalAspectRatio() == 4);

      // Vertical writing modes swap the ratio.
      bStyle.SetWritingMode(StyleWritingMode::VerticalRl);
      CHECK(bStyle.LogicalAspectRatio() == 0.25);
      bStyle.SetWritingMode(StyleWritingMode::HorizontalTb);

      CHECK(CanBlend(css::computed::AspectRatio {Ratio {1, 1}}, css::computed::AspectRatio {Ratio {4, 1}}));
      CHECK_FALSE(CanBlend(css::computed::AspectRatio {Ratio {1, 1}},
                           css::computed::AspectRatio {css::keywords::Auto {}, Ratio {4, 1}}));
      auto blended = Blending<css::computed::AspectRatio> {}.Blend(css::computed::AspectRatio {Ratio {1, 1}},
                                                                   css::computed::AspectRatio {Ratio {4, 1}},
                                                                   aStyle, bStyle, BlendingContext {0.5});
      CHECK(blended.Width() == 2);
      CHECK(blended.Height() == 1);
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style ContainIntrinsicSize", "[Style][Values][Sizing]")
  {
    CHECK(Convert<css::computed::ContainIntrinsicSize>(PropertyId::ContainIntrinsicWidth, u8"none").IsNone());

    auto length = Convert<css::computed::ContainIntrinsicSize>(PropertyId::ContainIntrinsicWidth, u8"10px");
    CHECK(length.HasLength());
    CHECK(length.TryLength() == css::computed::ContainIntrinsicSize::Length {10});
    CHECK(Serialised(length) == "10px");

    auto autoLength =
      Convert<css::computed::ContainIntrinsicSize>(PropertyId::ContainIntrinsicWidth, u8"auto 20px");
    CHECK(autoLength.HasAuto());
    CHECK(autoLength.HasLength());
    CHECK(Serialised(autoLength) == "auto 20px");

    auto autoNone =
      Convert<css::computed::ContainIntrinsicSize>(PropertyId::ContainIntrinsicWidth, u8"auto none");
    CHECK(autoNone.IsAutoAndNone());
    CHECK(Serialised(autoNone) == "auto none");
    CHECK(length.AddingAuto()
          == css::computed::ContainIntrinsicSize {css::keywords::Auto {},
                                                  css::computed::ContainIntrinsicSize::Length {10}});
    CHECK_FALSE(IsInvalid());

    auto blended = Blending<css::computed::ContainIntrinsicSize> {}.Blend(
      length, css::computed::ContainIntrinsicSize {30_css_px}, BlendingContext {0.5});
    CHECK(blended.TryLength() == css::computed::ContainIntrinsicSize::Length {20});
  }

  TEST_CASE_METHOD(BuilderFixture, "Style box-sizing", "[Style][Values][Sizing]")
  {
    using css::computed::BoxSizing;

    CHECK(Convert<BoxSizing>(PropertyId::BoxSizing, u8"border-box") == BoxSizing::BorderBox);
    CHECK(FromValueId<BoxSizing>(ToValueId(BoxSizing::ContentBox)) == BoxSizing::ContentBox);
    CHECK(Serialised(BoxSizing::BorderBox) == "border-box");
  }

  TEST_CASE_METHOD(BuilderFixture, "Style flex values", "[Style][Values][Flexbox]")
  {
    CHECK(Convert<FlexBasis>(PropertyId::FlexBasis, u8"content").IsContent());
    CHECK_FALSE(Convert<FlexBasis>(PropertyId::FlexBasis, u8"content").TryPreferredSize());
    CHECK(Convert<FlexBasis>(PropertyId::FlexBasis, u8"auto").IsAuto());
    CHECK(Convert<FlexBasis>(PropertyId::FlexBasis, u8"10px").TryPreferredSize()
          == css::computed::PreferredSize {10_css_px});
    CHECK(Convert<FlexGrow>(PropertyId::FlexGrow, u8"2.5").Value == 2.5f);
    CHECK(Convert<FlexShrink>(PropertyId::FlexShrink, u8"0").Value == 0.f);
  }
}
