#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Borders/Computed/BorderImage.hpp"
#include "Krystal.Web/Css/Modules/Borders/Computed/BorderRadius.hpp"
#include "Krystal.Web/Css/Modules/Borders/Computed/BoxShadow.hpp"
#include "Krystal.Web/Css/Modules/Borders/Computed/CornerShapeValue.hpp"
#include "Krystal.Web/Css/Modules/Borders/Computed/LineWidth.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;
  using namespace css::literals;

  TEST_CASE_METHOD(BuilderFixture, "Style border radius", "[Style][Values][Borders]")
  {
    auto circle = Convert<css::computed::BorderRadiusValue>(PropertyId::BorderTopLeftRadius, u8"10px");
    CHECK(Serialised(circle) == "10px");
    auto ellipse = Convert<css::computed::BorderRadiusValue>(PropertyId::BorderTopLeftRadius, u8"10px 50%");
    CHECK(Serialised(ellipse) == "10px 50%");
    CHECK(Created(ellipse) == "10px 50%");

    css::computed::BorderRadius radius {ellipse, circle, circle, circle};
    auto radii = Evaluate<RoundedRect::Radii>(radius, SizeF {100, 40}, ZoomNeeded {});
    CHECK(radii.TopLeft() == SizeF {10, 20});
    CHECK(radii.TopRight() == SizeF {10, 10});

    auto layoutRadii = Evaluate<LayoutRoundedRect::Radii>(radius, LayoutSize {100, 40}, ZoomNeeded {});
    CHECK(layoutRadii.TopLeft() == LayoutSize {10, 20});
  }

  TEST_CASE_METHOD(BuilderFixture, "Style box-shadow", "[Style][Values][Borders]")
  {
    CHECK(Convert<css::computed::BoxShadows>(PropertyId::BoxShadow, u8"none").IsNone());

    auto shadows =
      Convert<css::computed::BoxShadows>(PropertyId::BoxShadow, u8"1px 2px 3px 4px red, inset 0 0 5px blue");
    REQUIRE_FALSE(shadows.IsNone());
    CHECK(Serialised(shadows) == "rgb(255, 0, 0) 1px 2px 3px 4px, rgb(0, 0, 255) 0px 0px 5px 0px inset");
    CHECK(Created(shadows) == "rgb(255, 0, 0) 1px 2px 3px 4px, rgb(0, 0, 255) 0px 0px 5px 0px inset");

    // An unspecified colour is the current colour, which the computed value resolves against `color`.
    CHECK(Serialised(Convert<css::computed::BoxShadows>(PropertyId::BoxShadow, u8"1px 1px"))
          == "rgb(0, 0, 0) 1px 1px 0px 0px");

    // Painting extents: the outset shadow reaches beyond the box by its offset, blur and spread.
    auto extent = ShadowOutsetExtent(shadows, ZoomFactor {1, 1});
    CHECK(extent.Right() > 0);
    CHECK(extent.Left() < 0);

    SECTION("blending")
    {
      auto from = Convert<css::computed::BoxShadows>(PropertyId::BoxShadow, u8"0 0 0 0 black");
      auto to = Convert<css::computed::BoxShadows>(PropertyId::BoxShadow, u8"10px 20px 4px 2px black");
      CHECK(Blending<css::computed::BoxShadows> {}.CanBlend(from, to, CompositeOperation::Replace));
      CHECK(Serialised(
              Blending<css::computed::BoxShadows> {}.Blend(from, to, Style, Style, BlendingContext {0.5}))
            == "rgb(0, 0, 0) 5px 10px 2px 1px");
      // Inset and outset shadows don't blend.
      CHECK_FALSE(Blending<css::computed::BoxShadows> {}.CanBlend(
        from, Convert<css::computed::BoxShadows>(PropertyId::BoxShadow, u8"inset 0 0 black"),
        CompositeOperation::Replace));
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style corner-shape", "[Style][Values][Borders]")
  {
    CHECK(Serialised(Convert<css::computed::CornerShapeValue>(PropertyId::CornerTopLeftShape, u8"round"))
          == "round");
    CHECK(Serialised(
            Convert<css::computed::CornerShapeValue>(PropertyId::CornerTopLeftShape, u8"superellipse(4)"))
          == "squircle");
    CHECK(Serialised(
            Convert<css::computed::CornerShapeValue>(PropertyId::CornerTopLeftShape, u8"superellipse(3)"))
          == "superellipse(3)");
    CHECK(Serialised(Convert<css::computed::CornerShapeValue>(PropertyId::CornerTopLeftShape,
                                                              u8"superellipse(infinity)"))
          == "straight");
    CHECK(Convert<css::computed::CornerShapeValue>(PropertyId::CornerTopLeftShape, u8"bevel")
          == css::computed::CornerShapeValue {css::keywords::Bevel {}});

    // Interpolation happens in a normalised space, so bevel (1) and round (2) meet between them.
    auto blended = Blending<css::computed::CornerShapeValue> {}.Blend(
      css::computed::CornerShapeValue {css::keywords::Bevel {}},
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

    auto source = Convert<css::computed::BorderImageSource>(PropertyId::BorderImageSource,
                                                            u8"url(https://example.com/a.png)");
    CHECK(source.IsImage());

    auto slice = Convert<css::computed::BorderImageSlice>(PropertyId::BorderImageSlice, u8"10 20% fill");
    CHECK(slice.Fill);
    CHECK(Serialised(slice) == "10 20% fill");
    CHECK(Created(slice) == "10 20% fill");

    auto width = Convert<css::computed::BorderImageWidth>(PropertyId::BorderImageWidth, u8"1px auto 2");
    // The left edge repeats the right one, so it's omitted.
    CHECK(Serialised(width) == "1px auto 2");

    auto outset = Convert<css::computed::BorderImageOutset>(PropertyId::BorderImageOutset, u8"2px 3");
    CHECK(Serialised(outset) == "2px 3");
    CHECK_FALSE(outset.IsZero());
    CHECK(Convert<css::computed::BorderImageOutset>(PropertyId::BorderImageOutset, u8"0").IsZero());

    auto repeat = Convert<css::computed::BorderImageRepeat>(PropertyId::BorderImageRepeat, u8"round space");
    CHECK(Serialised(repeat) == "round space");

    css::computed::BorderImage image {krys::move(source), krys::move(slice), krys::move(width),
                                      krys::move(outset), krys::move(repeat)};
    CHECK(Serialised(image)
          == "url(\"https://example.com/a.png\") 10 20% fill / 1px auto 2 / 2px 3 round space");

    SECTION("blending")
    {
      auto from = Convert<css::computed::BorderImageOutset>(PropertyId::BorderImageOutset, u8"0px 2");
      auto to = Convert<css::computed::BorderImageOutset>(PropertyId::BorderImageOutset, u8"10px 4");
      CHECK(Blending<css::computed::BorderImageOutset> {}.CanBlend(from, to));
      CHECK(Serialised(Blending<css::computed::BorderImageOutset> {}.Blend(from, to, BlendingContext {0.5}))
            == "5px 3");
      // Lengths and numbers don't blend.
      CHECK_FALSE(Blending<css::computed::BorderImageOutset> {}.CanBlend(
        from, Convert<css::computed::BorderImageOutset>(PropertyId::BorderImageOutset, u8"1 2")));
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style LineWidth", "[Style][Values][Borders]")
  {
    CHECK(Convert<css::computed::LineWidth>(PropertyId::BorderTopWidth, u8"thin").Value == 1_css_px);
    CHECK(Convert<css::computed::LineWidth>(PropertyId::BorderTopWidth, u8"medium").Value == 3_css_px);
    CHECK(Convert<css::computed::LineWidth>(PropertyId::BorderTopWidth, u8"thick").Value == 5_css_px);
    CHECK(Convert<css::computed::LineWidth>(PropertyId::BorderTopWidth, u8"2.7px").Value == 2_css_px);
    // Widths below a device pixel round up to one, so borders don't vanish.
    CHECK(Convert<css::computed::LineWidth>(PropertyId::BorderTopWidth, u8"0.2px").Value == 1_css_px);
    CHECK(Convert<css::computed::LineWidth>(PropertyId::BorderTopWidth, u8"0").IsZero());
    CHECK(Serialised(Convert<css::computed::LineWidth>(PropertyId::BorderTopWidth, u8"thick")) == "5px");
  }
}
