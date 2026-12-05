#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Values/Backgrounds/BackgroundLayers.hpp"
#include "Krystal.Web/Style/Values/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesSerialisation.hpp"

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
      auto cover = ConvertFirstLayer<BackgroundSize>(*this, PropertyId::BackgroundSize, u8"cover");
      CHECK(cover.IsCover());
      CHECK(Serialised(cover) == "cover");

      auto size = ConvertFirstLayer<BackgroundSize>(*this, PropertyId::BackgroundSize, u8"10px auto");
      CHECK(size.IsLengthSize());
      // The second value is kept even when it's `auto`.
      CHECK(Serialised(size) == "10px auto");
      CHECK(Created(size) == "10px auto");

      auto both = ConvertFirstLayer<BackgroundSize>(*this, PropertyId::BackgroundSize, u8"50% 0");
      CHECK(Serialised(both) == "50% 0px");
      CHECK(both.IsEmpty());

      // `auto` only blends with `auto`.
      CHECK_FALSE(Blending<BackgroundSize> {}.CanBlend(size, both));
      CHECK(Blending<BackgroundSize> {}.CanBlend(
        ConvertFirstLayer<BackgroundSize>(*this, PropertyId::BackgroundSize, u8"10px 20px"), both));
      CHECK_FALSE(Blending<BackgroundSize> {}.CanBlend(size, cover));
    }

    SECTION("background-repeat")
    {
      auto repeatX = ConvertFirstLayer<RepeatStyle>(*this, PropertyId::BackgroundRepeat, u8"repeat-x");
      CHECK(repeatX.X() == FillRepeat::Repeat);
      CHECK(repeatX.Y() == FillRepeat::NoRepeat);
      CHECK(Serialised(repeatX) == "repeat-x");

      CHECK(Serialised(ConvertFirstLayer<RepeatStyle>(*this, PropertyId::BackgroundRepeat, u8"space round"))
            == "space round");
      CHECK(Serialised(ConvertFirstLayer<RepeatStyle>(*this, PropertyId::BackgroundRepeat, u8"round round"))
            == "round");
    }

    SECTION("layers")
    {
      BackgroundLayer layer;
      CHECK(layer.IsInitial());
      CHECK_FALSE(layer.HasImage());
      CHECK(layer.GetClip() == FillBox::BorderBox);
      CHECK(layer.GetOrigin() == FillBox::PaddingBox);
      CHECK(layer.GetAttachment() == FillAttachment::ScrollBackground);
      CHECK(layer.HasRepeatXY());
      CHECK(layer.IsSizeUnset());

      layer.SetClip(FillBox::ContentBox);
      CHECK(layer.IsClipSet());
      CHECK_FALSE((layer == BackgroundLayer {}));

      auto image = ConvertFirstLayer<css::computed::ImageOrNone>(*this, PropertyId::BackgroundImage,
                                                                 u8"url(https://example.com/a.png), none");
      BackgroundLayers layers {BackgroundLayer {krys::move(image)}, BackgroundLayer {css::keywords::None {}}};
      layers[0].SetClip(FillBox::PaddingBox);
      layers[0].SetAttachment(FillAttachment::FixedBackground);
      layers[1].SetClip(FillBox::BorderBox);
      layers.PrepareForUse();

      CHECK(HasImageInAnyLayer(layers));
      CHECK(HasImageWithAttachment(layers, FillAttachment::FixedBackground));
      CHECK_FALSE(HasAnyBackgroundClipText(layers));

      // Each layer's clip max is the widest clip from it to the bottom layer.
      ComputeClipMax(layers);
      CHECK_FALSE(layers[0].ClipOccludesNextLayers());
      CHECK(layers[1].ClipOccludesNextLayers());

      // The shorthand position is the two longhands.
      BackgroundLayer positioned;
      positioned.SetPosition(Position {PositionX {10_css_px}, PositionY {20_css_percentage}});
      CHECK(positioned.IsPositionSet());
      CHECK(positioned.GetPositionX() == PositionX {10_css_px});
    }
  }
}
