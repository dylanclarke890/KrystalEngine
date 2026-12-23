#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/Backgrounds/Computed/BackgroundLayers.hpp"
#include "Krystal.Web/CSS/Backgrounds/Computed/RepeatStyle.hpp"
#include "Krystal.Web/CSS/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;
  using namespace css::literals;

  TEST_CASE("The boxes that a CSS box has for an SVG element's", "[Style][Values][css-box:typedef-coord-box]")
  {
    using css::computed::FillBox;
    CHECK(ToVisualBox(FillBox::FillBox) == FillBox::ContentBox);
    CHECK(ToVisualBox(FillBox::StrokeBox) == FillBox::BorderBox);
    CHECK(ToVisualBox(FillBox::ViewBox) == FillBox::BorderBox);
    for (auto box : {FillBox::BorderBox, FillBox::PaddingBox, FillBox::ContentBox, FillBox::NoClip})
    {
      CHECK(ToVisualBox(box) == box);
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style background layer values", "[Style][Values][Backgrounds]")
  {
    SECTION("background-size")
    {
      auto cover = ConvertFirstItem<css::computed::BackgroundSize, PropertyId::BackgroundSize>(u8"cover");
      CHECK(cover.IsCover());
      CHECK(Serialised(cover) == "cover");

      auto size = ConvertFirstItem<css::computed::BackgroundSize, PropertyId::BackgroundSize>(u8"10px auto");
      CHECK(size.IsLengthSize());
      // The second value is kept even when it's `auto`.
      CHECK(Serialised(size) == "10px auto");

      auto both = ConvertFirstItem<css::computed::BackgroundSize, PropertyId::BackgroundSize>(u8"50% 0");
      CHECK(Serialised(both) == "50% 0px");
      CHECK(both.IsEmpty());

      // `auto` only blends with `auto`.
      CHECK_FALSE(css::CanBlend(size, both));
      CHECK(css::CanBlend(
        ConvertFirstItem<css::computed::BackgroundSize, PropertyId::BackgroundSize>(u8"10px 20px"), both));
      CHECK_FALSE(css::CanBlend(size, cover));
    }

    SECTION("background-clip")
    {
      using css::computed::FillBox;
      CHECK(ConvertFirstItem<FillBox, PropertyId::BackgroundClip>(u8"content-box") == FillBox::ContentBox);
      CHECK(ConvertFirstItem<FillBox, PropertyId::BackgroundClip>(u8"border-area") == FillBox::BorderArea);
      CHECK(ConvertFirstItem<FillBox, PropertyId::BackgroundClip>(u8"text") == FillBox::Text);

      auto both = ConvertFirstItem<FillBox, PropertyId::BackgroundClip>(u8"text border-area");
      CHECK(both == FillBox::BorderAreaText);
      CHECK(Serialised(both) == "border-area text");
      CHECK(css::computed::ClipsToText(both));
    }

    SECTION("background-repeat")
    {
      auto repeatX = ConvertFirstItem<css::computed::RepeatStyle, PropertyId::BackgroundRepeat>(u8"repeat-x");
      CHECK(repeatX.X() == css::computed::FillRepeat::Repeat);
      CHECK(repeatX.Y() == css::computed::FillRepeat::NoRepeat);
      CHECK(Serialised(repeatX) == "repeat-x");

      CHECK(Serialised(
              ConvertFirstItem<css::computed::RepeatStyle, PropertyId::BackgroundRepeat>(u8"space round"))
            == "space round");
      CHECK(Serialised(
              ConvertFirstItem<css::computed::RepeatStyle, PropertyId::BackgroundRepeat>(u8"round round"))
            == "round");
    }

    SECTION("layers")
    {
      css::computed::BackgroundLayer layer;
      CHECK(layer.IsInitial());
      CHECK_FALSE(layer.HasImage());
      CHECK(layer.GetClip() == css::computed::FillBox::BorderBox);
      CHECK(layer.GetOrigin() == css::computed::FillBox::PaddingBox);
      CHECK(layer.GetAttachment() == css::computed::FillAttachment::ScrollBackground);
      CHECK(layer.HasRepeatXY());
      CHECK(layer.IsSizeUnset());

      layer.SetClip(css::computed::FillBox::ContentBox);
      CHECK(layer.IsClipSet());
      CHECK_FALSE((layer == css::computed::BackgroundLayer {}));

      auto image = ConvertFirstItem<css::computed::ImageOrNone, PropertyId::BackgroundImage>(
        u8"url(https://example.com/a.png), none");
      css::computed::BackgroundLayers layers {css::computed::BackgroundLayer {krys::move(image)},
                                              css::computed::BackgroundLayer {css::keywords::None {}}};
      layers[0].SetClip(css::computed::FillBox::PaddingBox);
      layers[0].SetAttachment(css::computed::FillAttachment::FixedBackground);
      layers[1].SetClip(css::computed::FillBox::BorderBox);
      layers.PrepareForUse();

      CHECK(HasImageInAnyLayer(layers));
      CHECK(HasImageWithAttachment(layers, css::computed::FillAttachment::FixedBackground));
      CHECK_FALSE(HasAnyBackgroundClipText(layers));
      CHECK_FALSE(HasEntirelyFixedBackground(layers));
      CHECK(FindLayerImage(layers, layers[0].GetImage().TryStyleImage()->Data())
            == layers[0].GetImage().TryStyleImage());
      CHECK_FALSE(FindLayerImage(layers, &layers));

      // The initial values are css-backgrounds-3's, and a blend mode is part of a layer's value.
      css::computed::BackgroundLayer blended;
      CHECK(blended.GetBlendMode() == css::computed::MixBlendMode::Normal);
      blended.SetBlendMode(css::computed::MixBlendMode::Multiply);
      CHECK(blended.IsBlendModeSet());
      CHECK_FALSE((blended == css::computed::BackgroundLayer {}));

      // The shorthand position is the two longhands.
      css::computed::BackgroundLayer positioned;
      positioned.SetPosition(css::computed::Position {css::computed::PositionX {10_css_px},
                                                      css::computed::PositionY {20_css_percentage}});
      CHECK(positioned.IsPositionSet());
      CHECK(positioned.GetPositionX() == css::computed::PositionX {10_css_px});
    }
  }
}
