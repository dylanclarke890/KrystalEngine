#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Computed/BackgroundLayers.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;
  using namespace css::literals;

  namespace
  {
    /// @brief Converts the first layer of a parsed layered property.
    template <typename T>
    KRYS_NODISCARD T ConvertFirstLayer(BuilderFixture &fixture, PropertyId property,
                                       utf8_stringview value) noexcept
    {
      auto parsed = fixture.Parse(property, value);
      fixture.ResetState();
      const auto *list = DynamicDowncast<css::ValueList>(*parsed);
      const auto &layer = list ? (*list)[0] : *parsed;
      return ConvertCSSValueToStyle<T>(*fixture.State, layer);
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style background layer values", "[Style][Values][Backgrounds]")
  {
    SECTION("background-size")
    {
      auto cover =
        ConvertFirstLayer<css::computed::BackgroundSize>(*this, PropertyId::BackgroundSize, u8"cover");
      CHECK(cover.IsCover());
      CHECK(Serialised(cover) == "cover");

      auto size =
        ConvertFirstLayer<css::computed::BackgroundSize>(*this, PropertyId::BackgroundSize, u8"10px auto");
      CHECK(size.IsLengthSize());
      // The second value is kept even when it's `auto`.
      CHECK(Serialised(size) == "10px auto");
      CHECK(Created(size) == "10px auto");

      auto both =
        ConvertFirstLayer<css::computed::BackgroundSize>(*this, PropertyId::BackgroundSize, u8"50% 0");
      CHECK(Serialised(both) == "50% 0px");
      CHECK(both.IsEmpty());

      // `auto` only blends with `auto`.
      CHECK_FALSE(Blending<css::computed::BackgroundSize> {}.CanBlend(size, both));
      CHECK(Blending<css::computed::BackgroundSize> {}.CanBlend(
        ConvertFirstLayer<css::computed::BackgroundSize>(*this, PropertyId::BackgroundSize, u8"10px 20px"),
        both));
      CHECK_FALSE(Blending<css::computed::BackgroundSize> {}.CanBlend(size, cover));
    }

    SECTION("background-repeat")
    {
      auto repeatX =
        ConvertFirstLayer<css::computed::RepeatStyle>(*this, PropertyId::BackgroundRepeat, u8"repeat-x");
      CHECK(repeatX.X() == FillRepeat::Repeat);
      CHECK(repeatX.Y() == FillRepeat::NoRepeat);
      CHECK(Serialised(repeatX) == "repeat-x");

      CHECK(Serialised(ConvertFirstLayer<css::computed::RepeatStyle>(*this, PropertyId::BackgroundRepeat,
                                                                     u8"space round"))
            == "space round");
      CHECK(Serialised(ConvertFirstLayer<css::computed::RepeatStyle>(*this, PropertyId::BackgroundRepeat,
                                                                     u8"round round"))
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

      auto image = ConvertFirstLayer<css::computed::ImageOrNone>(*this, PropertyId::BackgroundImage,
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

      // Each layer's clip max is the widest clip from it to the bottom layer.
      ComputeClipMax(layers);
      CHECK_FALSE(layers[0].ClipOccludesNextLayers());
      CHECK(layers[1].ClipOccludesNextLayers());

      // The shorthand position is the two longhands.
      css::computed::BackgroundLayer positioned;
      positioned.SetPosition(css::computed::Position {css::computed::PositionX {10_css_px},
                                                      css::computed::PositionY {20_css_percentage}});
      CHECK(positioned.IsPositionSet());
      CHECK(positioned.GetPositionX() == css::computed::PositionX {10_css_px});
    }
  }
}
