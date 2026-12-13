#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Borders/Computed/BorderImage.hpp"
#include "Krystal.Web/Css/Borders/Computed/BorderRadius.hpp"
#include "Krystal.Web/Css/Borders/Computed/BorderSide.hpp"
#include "Krystal.Web/Css/Borders/Computed/BoxShadow.hpp"
#include "Krystal.Web/Css/Borders/Computed/CornerShapeValue.hpp"
#include "Krystal.Web/Css/Borders/Computed/LineWidth.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Computed/Storage/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/Css/Values/Generic/ListOrNoneConversion.hpp"
#include "Krystal.Web/Css/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;
  using namespace css::literals;

  TEST_CASE_METHOD(BuilderFixture, "Style border radius", "[Style][Values][Borders]")
  {
    auto circle = Convert<css::computed::BorderRadiusValue, PropertyId::BorderTopLeftRadius>(u8"10px");
    CHECK(Serialised(circle) == "10px");
    auto ellipse = Convert<css::computed::BorderRadiusValue, PropertyId::BorderTopLeftRadius>(u8"10px 50%");
    CHECK(Serialised(ellipse) == "10px 50%");

    css::computed::BorderRadius radius {ellipse, circle, circle, circle};
    auto radii = css::ToUsed<RoundedRect::Radii>(radius, SizeF {100, 40}, ZoomFactor {1.0f, 1.0f});
    CHECK(radii.TopLeft() == SizeF {10, 20});
    CHECK(radii.TopRight() == SizeF {10, 10});

    auto layoutRadii =
      css::ToUsed<LayoutRoundedRect::Radii>(radius, LayoutSize {100, 40}, ZoomFactor {1.0f, 1.0f});
    CHECK(layoutRadii.TopLeft() == LayoutSize {10, 20});
  }

  TEST_CASE_METHOD(BuilderFixture, "Style box-shadow", "[Style][Values][Borders]")
  {
    CHECK(Convert<css::computed::BoxShadow, PropertyId::BoxShadow>(u8"none").IsNone());

    auto shadows =
      Convert<css::computed::BoxShadow, PropertyId::BoxShadow>(u8"1px 2px 3px 4px red, inset 0 0 5px blue");
    REQUIRE_FALSE(shadows.IsNone());
    CHECK(Serialised(shadows) == "rgb(255, 0, 0) 1px 2px 3px 4px, rgb(0, 0, 255) 0px 0px 5px 0px inset");

    // An unspecified colour is the current colour, which the computed value resolves against `color`.
    CHECK(Serialised(Convert<css::computed::BoxShadow, PropertyId::BoxShadow>(u8"1px 1px"))
          == "rgb(0, 0, 0) 1px 1px 0px 0px");

    // Painting extents: the outset shadow reaches beyond the box by its offset, blur and spread.
    auto extent = ShadowOutsetExtent(shadows, ZoomFactor {1, 1});
    CHECK(extent.Right() > 0);
    CHECK(extent.Left() < 0);

    SECTION("blending")
    {
      auto from = Convert<css::computed::BoxShadow, PropertyId::BoxShadow>(u8"0 0 0 0 black");
      auto to = Convert<css::computed::BoxShadow, PropertyId::BoxShadow>(u8"10px 20px 4px 2px black");
      CHECK(css::CanBlend(from, to, BlendingContext {}));
      CHECK(Serialised(css::Blend(from, to, css::lerp::Context {Style, Style, 0.5}))
            == "rgb(0, 0, 0) 5px 10px 2px 1px");
      // Inset and outset shadows don't blend.
      CHECK_FALSE(css::CanBlend(from,
                                Convert<css::computed::BoxShadow, PropertyId::BoxShadow>(u8"inset 0 0 black"),
                                BlendingContext {}));
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style corner-shape", "[Style][Values][Borders]")
  {
    CHECK(Serialised(Convert<css::computed::CornerShapeValue, PropertyId::CornerTopLeftShape>(u8"round"))
          == "round");
    CHECK(Serialised(
            Convert<css::computed::CornerShapeValue, PropertyId::CornerTopLeftShape>(u8"superellipse(4)"))
          == "squircle");
    CHECK(Serialised(
            Convert<css::computed::CornerShapeValue, PropertyId::CornerTopLeftShape>(u8"superellipse(3)"))
          == "superellipse(3)");
    CHECK(Serialised(Convert<css::computed::CornerShapeValue, PropertyId::CornerTopLeftShape>(
            u8"superellipse(infinity)"))
          == "straight");
    CHECK(Convert<css::computed::CornerShapeValue, PropertyId::CornerTopLeftShape>(u8"bevel")
          == css::computed::CornerShapeValue {css::keywords::Bevel {}});

    // Interpolation happens in a normalised space, so bevel (1) and round (2) meet between them.
    auto blended =
      css::Blend(css::computed::CornerShapeValue {css::keywords::Bevel {}},
                 css::computed::CornerShapeValue {css::keywords::Round {}}, BlendingContext {0.5});
    CHECK(blended.Superellipse->Value > 1);
    CHECK(blended.Superellipse->Value < 2);
  }

  TEST_CASE_METHOD(BuilderFixture, "Style border image", "[Style][Values][Borders]")
  {
    css::computed::BorderImage initial;
    CHECK(initial.Source.IsNone());
    CHECK(Serialised(initial.Slice) == "100%");
    CHECK(Serialised(initial.Width) == "1");
    CHECK(Serialised(initial.Outset) == "0");
    CHECK(Serialised(initial.Repeat) == "stretch");
    CHECK(Serialised(initial) == "none");

    auto source = Convert<css::computed::BorderImageSource, PropertyId::BorderImageSource>(
      u8"url(https://example.com/a.png)");
    CHECK(source.IsImage());

    auto slice = Convert<css::computed::BorderImageSlice, PropertyId::BorderImageSlice>(u8"10 20% fill");
    CHECK(slice.Fill);
    CHECK(Serialised(slice) == "10 20% fill");

    auto width = Convert<css::computed::BorderImageWidth, PropertyId::BorderImageWidth>(u8"1px auto 2");
    // The left edge repeats the right one, so it's omitted.
    CHECK(Serialised(width) == "1px auto 2");

    auto outset = Convert<css::computed::BorderImageOutset, PropertyId::BorderImageOutset>(u8"2px 3");
    CHECK(Serialised(outset) == "2px 3");
    CHECK_FALSE(outset.IsZero());
    CHECK(Convert<css::computed::BorderImageOutset, PropertyId::BorderImageOutset>(u8"0").IsZero());

    auto repeat = Convert<css::computed::BorderImageRepeat, PropertyId::BorderImageRepeat>(u8"round space");
    CHECK(Serialised(repeat) == "round space");

    css::computed::BorderImage image {krys::move(source), krys::move(slice), krys::move(width),
                                      krys::move(outset), krys::move(repeat)};
    CHECK(Serialised(image)
          == "url(\"https://example.com/a.png\") 10 20% fill / 1px auto 2 / 2px 3 round space");

    SECTION("blending")
    {
      auto from = Convert<css::computed::BorderImageOutset, PropertyId::BorderImageOutset>(u8"0px 2");
      auto to = Convert<css::computed::BorderImageOutset, PropertyId::BorderImageOutset>(u8"10px 4");
      CHECK(css::CanBlend(from, to));
      CHECK(Serialised(css::Blend(from, to, BlendingContext {0.5})) == "5px 3");
      // Lengths and numbers don't blend.
      CHECK_FALSE(css::CanBlend(
        from, Convert<css::computed::BorderImageOutset, PropertyId::BorderImageOutset>(u8"1 2")));
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style LineWidth", "[Style][Values][Borders]")
  {
    CHECK(Convert<css::computed::LineWidth, PropertyId::BorderTopWidth>(u8"thin").Value == 1_css_px);
    CHECK(Convert<css::computed::LineWidth, PropertyId::BorderTopWidth>(u8"medium").Value == 3_css_px);
    CHECK(Convert<css::computed::LineWidth, PropertyId::BorderTopWidth>(u8"thick").Value == 5_css_px);
    // The computed width isn't snapped: how many device pixels it is depends on the zoom.
    auto fractional = Convert<css::computed::LineWidth, PropertyId::BorderTopWidth>(u8"2.7px");
    CHECK(fractional.Value.UnresolvedValue() == Catch::Approx(2.7));
    CHECK(Convert<css::computed::LineWidth, PropertyId::BorderTopWidth>(u8"0").IsZero());
    CHECK(Serialised(Convert<css::computed::LineWidth, PropertyId::BorderTopWidth>(u8"thick")) == "5px");
    // It's serialised as it's used, without the zoom.
    CHECK(Serialised(fractional) == "2px");
    CHECK(Serialised(Convert<css::computed::LineWidth, PropertyId::BorderTopWidth>(u8"0.2px")) == "1px");

    SECTION("used widths")
    {
      auto width = [](float px)
      {
        return css::computed::LineWidth {css::computed::LineWidth::Length {px}};
      };
      // Snapped once the zoom applies, so a fractional width can make a whole one.
      CHECK(css::UsedLineWidth(width(1.5f), css::ZoomFactor {2.0f, 1.0f}) == 3);
      CHECK(css::UsedLineWidth(width(2.7f), css::ZoomFactor {1.0f, 1.0f}) == 2);
      // Widths below a device pixel round up to one, so borders don't vanish.
      CHECK(css::UsedLineWidth(width(0.2f), css::ZoomFactor {1.0f, 1.0f}) == 1);
      CHECK(css::UsedLineWidth(width(0.0f), css::ZoomFactor {2.0f, 1.0f}) == 0);
      // A device pixel on a 2x display is half a CSS pixel.
      CHECK(css::UsedLineWidth(width(1.0f), css::ZoomFactor {0.5f, 2.0f}) == 0.5f);
      CHECK(css::UsedLineWidth(width(1.3f), css::ZoomFactor {1.0f, 2.0f}) == 1);
      CHECK(css::UsedLineWidth(width(0.1f), css::ZoomFactor {1.0f, 2.0f}) == 0.5f);
    }
  }

  TEST_CASE("Border sides", "[Rendering][Style]")
  {
    css::computed::BorderSide initial;
    CHECK(initial.Color == css::computed::Color::GetCurrentColor());
    CHECK(static_cast<css::computed::BorderStyle>(initial.Style) == css::computed::BorderStyle::None);
    // A `none` border has no width to paint.
    CHECK_FALSE(initial.NonZero());
    CHECK_FALSE(initial.IsVisible());
    CHECK_FALSE(initial.HasVisibleStyle());
    CHECK(initial.ComputedWidth() == css::computed::LineWidth {0.0f});

    css::computed::BorderSide solid;
    solid.Style = static_cast<uint8>(css::computed::BorderStyle::Solid);
    solid.Color = css::computed::Color {Colour {Colour::black}};
    CHECK(solid.NonZero());
    CHECK(solid.HasVisibleStyle());
    CHECK(solid.IsVisible());
    CHECK(solid.ComputedWidth() == solid.Width);
    CHECK_FALSE(solid == initial);

    // Transparent and hidden borders aren't visible.
    auto transparent = solid;
    transparent.Color = css::computed::Color {Colour {Colour::transparentBlack}};
    CHECK(transparent.IsTransparent());
    CHECK_FALSE(transparent.IsVisible());

    auto hidden = solid;
    hidden.Style = static_cast<uint8>(css::computed::BorderStyle::Hidden);
    CHECK(hidden.HasHiddenStyle());
    CHECK_FALSE(hidden.IsVisible());

    // An unresolved (current) colour isn't known to be transparent.
    CHECK_FALSE(initial.IsTransparent());
  }

  TEST_CASE("Line widths named by keywords", "[Style][Values][Borders]")
  {
    CHECK(computed::LineWidth {keywords::Thin {}} == computed::LineWidth {1_css_px});
    CHECK(computed::LineWidth {keywords::Medium {}} == computed::LineWidth {3_css_px});
    CHECK(computed::LineWidth {keywords::Thick {}} == computed::LineWidth {5_css_px});
  }
}
