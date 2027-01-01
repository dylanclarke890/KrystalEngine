#include "Krystal.Web/CSS/Values/Interpolation/Interpolation.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web/Animation/WebAnimationTypes.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Extractor/ComputedStyleExtractor.hpp"
#include "Krystal.Web/CSS/Transitions/ChangedAnimatableProperties.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Interpolation/InterpolationClient.hpp"
#include "Krystal.Web/CSS/Variables/Computed/CustomProperty.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    struct TestClient final : css::lerp::Client
    {
      web::Document *TestDocument;
      const ComputedStyle *Style;

      KRYS_NODISCARD web::Document *Document() const noexcept override
      {
        return TestDocument;
      }

      KRYS_NODISCARD RenderElement *Renderer() const noexcept override
      {
        return nullptr;
      }

      KRYS_NODISCARD LayoutSize BoxSize() const noexcept override
      {
        return {};
      }

      KRYS_NODISCARD const ComputedStyle &CurrentStyle() const noexcept override
      {
        return *Style;
      }

      KRYS_NODISCARD Maybe<uint32> TransformFunctionListPrefix() const noexcept override
      {
        return null;
      }
    };

    /// @brief Resolves #a and #b, and serialises @p property interpolated from #a's value to #b's at @p
    /// progress.
    struct InterpolationFixture : ResolverFixture
    {
      UniquePtr<ComputedStyle> From;
      UniquePtr<ComputedStyle> To;

      explicit InterpolationFixture(const utf8_string &styles) noexcept
          : ResolverFixture(u8"<!DOCTYPE html><style>" + styles
                            + u8"</style><div id=a></div><div id=b></div>"),
            From(Resolve(ById(u8"a")).Style), To(Resolve(ById(u8"b")).Style)
      {
      }

      KRYS_NODISCARD std::string Value(const ComputedStyle &style, css::PropertyId property) noexcept
      {
        ComputedStyleExtractor extractor(&ById(u8"a"));
        return css::tests::ToNarrow(extractor.PropertyValueSerialisationInStyle(style, property));
      }

      KRYS_NODISCARD UniquePtr<ComputedStyle>
        Interpolated(const AnimatableCSSProperty &property, double progress,
                     CompositeOperation operation = CompositeOperation::Replace) noexcept
      {
        auto destination = ComputedStyle::ClonePtr(*From);
        TestClient client;
        client.TestDocument = Document.get();
        client.Style = From.get();
        css::lerp::Interpolate(property, *destination, *From, *To, progress, operation, client);
        return destination;
      }

      KRYS_NODISCARD std::string Blended(css::PropertyId property, double progress) noexcept
      {
        return Value(*Interpolated(property, progress), property);
      }
    };
  }

  TEST_CASE("Interpolation: numbers, lengths, colours and transforms blend", "[Style][Interpolation]")
  {
    InterpolationFixture fixture(u8R"(
      #a { opacity: 0.2; width: 10px; color: rgb(0, 0, 0); transform: translateX(0px); font-weight: 100;
           z-index: 1 }
      #b { opacity: 0.6; width: 30px; color: rgb(200, 100, 50); transform: translateX(100px); font-weight: 900;
           z-index: 10 }
    )");

    CHECK(fixture.Blended(css::PropertyId::Opacity, 0.5) == "0.4");
    CHECK(fixture.Blended(css::PropertyId::Width, 0.5) == "20px");
    CHECK(fixture.Blended(css::PropertyId::Width, 1.5) == "40px");
    CHECK(fixture.Blended(css::PropertyId::Color, 0.5) == "rgb(100, 50, 25)");
    // Without a renderer, the extractor serialises transforms as `none`: check the computed value.
    auto transformed = fixture.Interpolated(css::PropertyId::Transform, 0.25);
    CHECK(ResolverFixture::Serialised(*transformed, transformed->Transform()) == "translateX(25px)");
    CHECK(fixture.Blended(css::PropertyId::FontWeight, 0.5) == "500");
    CHECK(fixture.Blended(css::PropertyId::ZIndex, 0.5) == "6");

    // The ends are the values themselves.
    CHECK(fixture.Blended(css::PropertyId::Opacity, 0) == "0.2");
    CHECK(fixture.Blended(css::PropertyId::Opacity, 1) == "0.6");
  }

  TEST_CASE("Interpolation: discrete properties swap at 50%, display and visibility at the ends",
            "[Style][Interpolation]")
  {
    InterpolationFixture fixture(u8R"(
      #a { text-align: left; display: none; visibility: hidden; width: auto }
      #b { text-align: right; display: inline; visibility: visible; width: 10px }
    )");

    CHECK(fixture.Blended(css::PropertyId::TextAlign, 0.4) == "left");
    CHECK(fixture.Blended(css::PropertyId::TextAlign, 0.6) == "right");

    // Between none and another value, display takes the other value except at the very start.
    CHECK(fixture.Blended(css::PropertyId::Display, 0) == "none");
    CHECK(fixture.Blended(css::PropertyId::Display, 0.1) == "inline");
    CHECK(fixture.Blended(css::PropertyId::Display, 1) == "inline");

    // Visibility is visible as soon as the progress isn't 0.
    CHECK(fixture.Blended(css::PropertyId::Visibility, 0) == "hidden");
    CHECK(fixture.Blended(css::PropertyId::Visibility, 0.1) == "visible");

    // `auto` and a length can't be interpolated, so they swap too.
    TestClient client;
    CHECK_FALSE(
      css::lerp::CanInterpolate(css::PropertyId::Width, *fixture.From, *fixture.To, *fixture.Document));
    CHECK(fixture.Blended(css::PropertyId::Width, 0.4) == "auto");
    CHECK(fixture.Blended(css::PropertyId::Width, 0.6) == "10px");
  }

  TEST_CASE("Interpolation: lists, shorthands and custom properties", "[Style][Interpolation]")
  {
    InterpolationFixture fixture(u8R"(
      @property --length { syntax: '<length>'; inherits: false; initial-value: 0px }
      #a { background-image: linear-gradient(red, red), linear-gradient(red, red);
           background-position: 0px 0px, 10px 10px; padding: 0px; --length: 0px; --tokens: a;
           box-shadow: 0px 0px 0px black }
      #b { background-image: linear-gradient(red, red), linear-gradient(red, red);
           background-position: 20px 20px, 30px 30px; padding: 10px 20px; --length: 20px; --tokens: b;
           box-shadow: 10px 20px 0px black }
    )");

    CHECK(fixture.Blended(css::PropertyId::BackgroundPositionX, 0.5) == "10px, 20px");
    CHECK(fixture.Blended(css::PropertyId::BoxShadow, 0.5) == "rgb(0, 0, 0) 5px 10px 0px 0px");

    // A shorthand interpolates its longhands.
    auto padding = fixture.Interpolated(css::PropertyId::Padding, 0.5);
    CHECK(fixture.Value(*padding, css::PropertyId::PaddingTop) == "5px");
    CHECK(fixture.Value(*padding, css::PropertyId::PaddingLeft) == "10px");

    // Registered custom properties interpolate by their syntax; the others swap.
    const CSSOMStringAtom lengthName {u8"--length"};
    auto length = fixture.Interpolated(lengthName, 0.25);
    const auto *lengthValue = length->CustomPropertyValue(lengthName);
    REQUIRE(lengthValue);
    REQUIRE(std::holds_alternative<css::computed::CustomPropertyValue>(lengthValue->GetValue()));
    const auto &syntaxValue = std::get<css::computed::CustomPropertyValue>(lengthValue->GetValue());
    REQUIRE(syntaxValue.HoldsAlternative<css::computed::Length<>>());
    CHECK(get<css::computed::Length<>>(syntaxValue).UnresolvedValue() == 5);

    const CSSOMStringAtom tokensName {u8"--tokens"};
    auto tokens = fixture.Interpolated(tokensName, 0.6);
    CHECK(tokens->CustomPropertyValue(tokensName) == fixture.To->CustomPropertyValue(tokensName));
  }

  TEST_CASE("Interpolation: layer lists of different lengths", "[Style][Interpolation]")
  {
    auto equals = [](InterpolationFixture &fixture, css::PropertyId property)
    {
      return css::lerp::Equals(property, *fixture.From, *fixture.To, *fixture.Document);
    };
    auto canInterpolate = [](InterpolationFixture &fixture, css::PropertyId property)
    {
      return css::lerp::CanInterpolate(property, *fixture.From, *fixture.To, *fixture.Document);
    };

    SECTION("Another layer is a difference")
    {
      InterpolationFixture fixture(u8R"(
        #a { background-image: linear-gradient(red, red), linear-gradient(blue, blue);
             background-size: 10px, 30px; background-clip: border-box }
        #b { background-image: linear-gradient(red, red); background-size: 10px;
             background-clip: border-box, border-box }
      )");
      CHECK_FALSE(equals(fixture, css::PropertyId::BackgroundImage));
      CHECK_FALSE(equals(fixture, css::PropertyId::BackgroundSize));
      // Lists that repeat to the same values have nothing to animate.
      CHECK(equals(fixture, css::PropertyId::BackgroundClip));
      CHECK(equals(fixture, css::PropertyId::BackgroundPositionX));

      // The number of layers can't be interpolated, so the images are swapped, all of them.
      CHECK_FALSE(canInterpolate(fixture, css::PropertyId::BackgroundImage));
      CHECK(fixture.Blended(css::PropertyId::BackgroundImage, 0.4)
            == fixture.Value(*fixture.From, css::PropertyId::BackgroundImage));
      CHECK(fixture.Blended(css::PropertyId::BackgroundImage, 0.6)
            == fixture.Value(*fixture.To, css::PropertyId::BackgroundImage));

      // The other lists repeat until they're as long as each other.
      CHECK(canInterpolate(fixture, css::PropertyId::BackgroundSize));
      CHECK(fixture.Blended(css::PropertyId::BackgroundSize, 0.5) == "10px auto, 20px auto");
    }

    SECTION("A list that the other starts with is a difference")
    {
      InterpolationFixture fixture(u8R"(
        #a { background-image: linear-gradient(red, red); background-size: 10px }
        #b { background-image: linear-gradient(red, red), linear-gradient(blue, blue);
             background-size: 10px, 30px }
      )");
      CHECK_FALSE(equals(fixture, css::PropertyId::BackgroundImage));
      CHECK_FALSE(equals(fixture, css::PropertyId::BackgroundSize));
    }

    SECTION("Lists repeat to their least common multiple")
    {
      InterpolationFixture fixture(u8R"(
        div { background-image: linear-gradient(red, red), linear-gradient(red, red),
                                linear-gradient(red, red), linear-gradient(red, red),
                                linear-gradient(red, red), linear-gradient(red, red) }
        #a { background-position-x: 0px, 10px }
        #b { background-position-x: 0px, 30px, 60px }
      )");
      CHECK(fixture.Blended(css::PropertyId::BackgroundPositionX, 0.5) == "0px, 20px, 30px, 5px, 15px, 35px");
    }

    SECTION("Other properties don't decide whether one can be interpolated")
    {
      InterpolationFixture fixture(u8R"(
        div { background-image: linear-gradient(red, red) }
        #a { background-position-x: 0px; background-size: cover }
        #b { background-position-x: 10px; background-size: 20px }
      )");
      CHECK(canInterpolate(fixture, css::PropertyId::BackgroundPositionX));
      CHECK_FALSE(canInterpolate(fixture, css::PropertyId::BackgroundSize));
      CHECK(fixture.Blended(css::PropertyId::BackgroundPositionX, 0.5) == "5px");
    }
  }

  TEST_CASE("Interpolation: caret-color", "[Style][Interpolation]")
  {
    SECTION("Colours blend")
    {
      InterpolationFixture fixture(
        u8"#a { caret-color: rgb(0, 0, 0) } #b { caret-color: rgb(200, 100, 50) }");
      CHECK(fixture.Blended(css::PropertyId::CaretColor, 0.5) == "rgb(100, 50, 25)");
    }

    SECTION("auto swaps halfway")
    {
      InterpolationFixture fixture(u8"#b { caret-color: rgb(200, 100, 50) }");
      CHECK(fixture.Interpolated(css::PropertyId::CaretColor, 0.4)->CaretColor().IsAuto());
      CHECK(fixture.Blended(css::PropertyId::CaretColor, 0.6) == "rgb(200, 100, 50)");
    }
  }

  TEST_CASE("Interpolation: counters", "[Style][Interpolation]")
  {
    InterpolationFixture fixture(u8R"(
      #a { counter-reset: z 1 a 2; counter-increment: y }
      #b { counter-reset: m 3 b 4 k 5; counter-increment: y }
    )");
    auto equals = [&](css::PropertyId property)
    {
      return css::lerp::Equals(property, *fixture.From, *fixture.To, *fixture.Document);
    };
    CHECK_FALSE(equals(css::PropertyId::CounterReset));
    // The counters that other properties name don't matter.
    CHECK(equals(css::PropertyId::CounterIncrement));

    CHECK(fixture.Blended(css::PropertyId::CounterReset, 0.4) == "z 1 a 2");
    CHECK(fixture.Blended(css::PropertyId::CounterReset, 0.6) == "m 3 b 4 k 5");
    CHECK(fixture.Value(*fixture.Interpolated(css::PropertyId::CounterReset, 0.6),
                        css::PropertyId::CounterIncrement)
          == "y 1");
  }

  TEST_CASE("Interpolation: what can be interpolated and added", "[Style][Interpolation]")
  {
    CHECK(css::lerp::CanInterpolate(css::PropertyId::Opacity));
    CHECK(css::lerp::CanInterpolate(css::PropertyId::Display));
    CHECK(css::lerp::CanInterpolate(css::PropertyId::Margin));
    CHECK_FALSE(css::lerp::CanInterpolate(css::PropertyId::Direction));
    CHECK_FALSE(css::lerp::CanInterpolate(css::PropertyId::AnimationName));
    CHECK(css::lerp::CanInterpolate(u8"--anything"));

    CHECK(css::lerp::IsAdditiveOrCumulative(css::PropertyId::Opacity));
    CHECK_FALSE(css::lerp::IsAdditiveOrCumulative(css::PropertyId::StrokeDasharray));
  }

  TEST_CASE("Interpolation: dynamic-range-limit's computed values", "[Style][Interpolation]")
  {
    InterpolationFixture fixture(u8R"(
      #a { dynamic-range-limit: standard }
      #b { dynamic-range-limit: dynamic-range-limit-mix(standard 10%, constrained 30%) }
    )");

    CHECK(fixture.Value(*fixture.From, css::PropertyId::DynamicRangeLimit) == "standard");
    CHECK(fixture.Value(*fixture.To, css::PropertyId::DynamicRangeLimit)
          == "dynamic-range-limit-mix(standard 25%, constrained 75%)");
  }

  TEST_CASE("Interpolation: dynamic-range-limit blends by dynamic-range-limit-mix()",
            "[Style][Interpolation]")
  {
    InterpolationFixture fixture(u8R"(
      #a { dynamic-range-limit: standard }
      #b { dynamic-range-limit: no-limit }
    )");

    CHECK(css::lerp::CanInterpolate(css::PropertyId::DynamicRangeLimit));
    CHECK(css::lerp::CanInterpolate(css::PropertyId::DynamicRangeLimit, *fixture.From, *fixture.To,
                                    *fixture.Document));
    CHECK_FALSE(
      css::lerp::Equals(css::PropertyId::DynamicRangeLimit, *fixture.From, *fixture.To, *fixture.Document));
    CHECK(fixture.Blended(css::PropertyId::DynamicRangeLimit, 0) == "standard");
    CHECK(fixture.Blended(css::PropertyId::DynamicRangeLimit, 0.25)
          == "dynamic-range-limit-mix(standard 75%, no-limit 25%)");
    CHECK(fixture.Blended(css::PropertyId::DynamicRangeLimit, 1) == "no-limit");
  }

  TEST_CASE("Interpolation: border-spacing blends both lengths", "[Style][Interpolation]")
  {
    InterpolationFixture fixture(u8R"(
      #a { border-spacing: 0px }
      #b { border-spacing: 10px 20px }
    )");

    CHECK(css::lerp::CanInterpolate(css::PropertyId::BorderSpacing));
    CHECK_FALSE(
      css::lerp::Equals(css::PropertyId::BorderSpacing, *fixture.From, *fixture.To, *fixture.Document));
    CHECK(fixture.Blended(css::PropertyId::BorderSpacing, 0) == "0px");
    CHECK(fixture.Blended(css::PropertyId::BorderSpacing, 0.5) == "5px 10px");
    CHECK(fixture.Blended(css::PropertyId::BorderSpacing, 1) == "10px 20px");
  }

  TEST_CASE("Interpolation: equality and the changed animatable properties", "[Style][Interpolation]")
  {
    InterpolationFixture fixture(u8R"(
      #a { opacity: 0.2; width: 10px; color: red }
      #b { opacity: 0.6; width: 10px; color: red }
    )");

    CHECK_FALSE(css::lerp::Equals(css::PropertyId::Opacity, *fixture.From, *fixture.To, *fixture.Document));
    CHECK(css::lerp::Equals(css::PropertyId::Width, *fixture.From, *fixture.To, *fixture.Document));

    CSSPropertiesBitSet changed;
    ConservativelyCollectChangedAnimatableProperties(*fixture.From, *fixture.To, changed);
    CHECK(changed.Get(css::PropertyId::Opacity));
    CHECK_FALSE(changed.Get(css::PropertyId::Width));
    CHECK_FALSE(changed.Get(css::PropertyId::Color));
  }
}
