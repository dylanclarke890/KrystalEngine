#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Image/ImageOrientation.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ResolverTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Images/Computed/Gradient.hpp"
#include "Krystal.Web/Css/Modules/Images/Computed/ImageOrientation.hpp"
#include "Krystal.Web/Css/Modules/Images/Computed/ImageOrNone.hpp"
#include "Krystal.Web/Css/Modules/Images/Computed/ObjectPosition.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListRecorder.hpp"
#include "Krystal.Web/Graphics/Gradient.hpp"
#include "Krystal.Web/Html/EventLoop/EventLoop.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Rendering/Style/StyleCachedImage.hpp"
#include "Krystal.Web/Rendering/Style/StyleCrossfadeImage.hpp"
#include "Krystal.Web/Rendering/Style/StyleFilterImage.hpp"
#include "Krystal.Web/Rendering/Style/StyleGradientImage.hpp"
#include "Krystal.Web/Rendering/Style/StyleImageSet.hpp"
#include "Krystal.Web/Rendering/Style/StyleInvalidImage.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  using Catch::Approx;
  using css::PropertyId;

  namespace
  {
    KRYS_NODISCARD RefPtr<StyleImage> ImageOf(const css::computed::ImageOrNone &value) noexcept
    {
      return value.TryStyleImage();
    }

    KRYS_NODISCARD css::computed::GradientLinearColorStop
      Stop(Colour color, Maybe<float> percentage = std::nullopt) noexcept
    {
      css::computed::GradientLinearColorStop stop {
        Markable<css::computed::Color> {css::computed::Color {krys::move(color)}}, std::nullopt};
      if (percentage)
      {
        stop.Position =
          css::computed::LengthPercentage<> {css::computed::LengthPercentage<>::Percentage {*percentage}};
      }
      return stop;
    }

    KRYS_NODISCARD css::computed::GradientColorInterpolationMethod SRGBInterpolation() noexcept
    {
      return css::computed::GradientColorInterpolationMethod::LegacyMethod(
        AlphaPremultiplication::Premultiplied);
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style ImageOrNone", "[Style][Values][Images]")
  {
    CHECK(Convert<css::computed::ImageOrNone>(PropertyId::ListStyleImage, u8"none").IsNone());
    CHECK(Serialised(Convert<css::computed::ImageOrNone>(PropertyId::ListStyleImage, u8"none")) == "none");

    auto url =
      Convert<css::computed::ImageOrNone>(PropertyId::ListStyleImage, u8"url(https://example.com/a.png)");
    REQUIRE(url.IsImage());
    auto cached = ImageOf(url);
    CHECK(cached->IsCachedImage());
    CHECK(cached->HasCachedImage());
    // Nothing loads the image yet.
    CHECK(cached->IsPending());
    CHECK_FALSE(cached->UsesDataProtocol());
    CHECK(cached->ImageScaleFactor() == 1);
    CHECK(Serialised(url) == "url(\"https://example.com/a.png\")");
    CHECK(Created(url) == "url(\"https://example.com/a.png\")");

    CHECK(ImageOf(Convert<css::computed::ImageOrNone>(PropertyId::ListStyleImage,
                                                      u8"url(data:image/png;base64,AAAA)"))
            ->UsesDataProtocol());

    // Equal URLs make equal images.
    CHECK((url
           == Convert<css::computed::ImageOrNone>(PropertyId::ListStyleImage,
                                                  u8"url(https://example.com/a.png)")));
    CHECK_FALSE((url
                 == Convert<css::computed::ImageOrNone>(PropertyId::ListStyleImage,
                                                        u8"url(https://example.com/b.png)")));

    SECTION("generated images")
    {
      auto gradient =
        Convert<css::computed::ImageOrNone>(PropertyId::ListStyleImage, u8"linear-gradient(red, blue)");
      REQUIRE(gradient.IsImage());
      CHECK(ImageOf(gradient)->IsGradientImage());
      CHECK(ImageOf(gradient)->IsGeneratedImage());
      CHECK_FALSE(ImageOf(gradient)->IsPending());
      CHECK(ImageOf(gradient)->ImageHasRelativeWidth());
      CHECK(ImageOf(gradient)->Data() == ImageOf(gradient).get());
      CHECK(Serialised(gradient) == "linear-gradient(rgb(255, 0, 0), rgb(0, 0, 255))");

      auto crossfade = Convert<css::computed::ImageOrNone>(
        PropertyId::ListStyleImage,
        u8"cross-fade(url(https://example.com/a.png), url(https://example.com/b.png) 25%)");
      REQUIRE(crossfade.IsImage());
      CHECK(ImageOf(crossfade)->IsCrossfadeImage());
      // The input image is pending.
      CHECK(ImageOf(crossfade)->IsPending());
      CHECK_FALSE(ImageOf(crossfade)->ImageHasRelativeWidth());
      // The missing weight is what the other leaves, and both serialise.
      CHECK(Serialised(crossfade)
            == "cross-fade(url(\"https://example.com/a.png\") 75%, url(\"https://example.com/b.png\") 25%)");

      auto filter = Convert<css::computed::ImageOrNone>(
        PropertyId::ListStyleImage, u8"filter(url(https://example.com/a.png), blur(2px))");
      REQUIRE(filter.IsImage());
      CHECK(ImageOf(filter)->IsFilterImage());
      CHECK(Serialised(filter) == "filter(url(\"https://example.com/a.png\"), blur(2px))");
    }

    SECTION("image sets")
    {
      auto set = Convert<css::computed::ImageOrNone>(
        PropertyId::ListStyleImage, u8"image-set(url(https://example.com/b.png) 2x, "
                                    u8"url(https://example.com/a.png) 1x type(\"image/png\"))");
      REQUIRE(set.IsImage());
      auto image = ImageOf(set);
      REQUIRE(image->IsImageSet());
      CHECK(Serialised(set)
            == "image-set(url(\"https://example.com/b.png\") 2dppx, url(\"https://example.com/a.png\") 1dppx "
               "type(\"image/png\"))");

      // Nothing is selected until the set loads.
      CHECK(image->IsPending());
      CHECK(image->SelectedImage() == nullptr);

      // The lowest resolution at or above the device scale factor (1) wins.
      auto best = Downcast<StyleImageSet>(*image).SelectBestFitImage(*Document);
      CHECK(best.ScaleFactor == 1);
      CHECK(best.Image->Url().Resolved.String() == u8"https://example.com/a.png");

      // Unsupported types are skipped.
      auto unsupported = ImageOf(Convert<css::computed::ImageOrNone>(
        PropertyId::ListStyleImage, u8"image-set(url(https://example.com/a.png) 1x type(\"image/unknown\"), "
                                    u8"url(https://example.com/b.png) 3x)"));
      auto bestSupported = Downcast<StyleImageSet>(*unsupported).SelectBestFitImage(*Document);
      CHECK(bestSupported.ScaleFactor == 3);
    }

    SECTION("equality")
    {
      // Each style resolution makes its own style image of a gradient, equal to the others.
      auto value = Parse(PropertyId::ListStyleImage, u8"linear-gradient(red, blue)");
      auto a = State->CreateStyleImage(*value);
      auto b = State->CreateStyleImage(*value);
      REQUIRE(a);
      REQUIRE(b);
      CHECK(a != b);
      CHECK(a->Equals(*b));
    }

    SECTION("blending")
    {
      auto a =
        Convert<css::computed::ImageOrNone>(PropertyId::ListStyleImage, u8"url(https://example.com/a.png)");
      auto b =
        Convert<css::computed::ImageOrNone>(PropertyId::ListStyleImage, u8"url(https://example.com/b.png)");
      CHECK(Blending<css::computed::ImageOrNone> {}.CanBlend(a, b));
      CHECK_FALSE(Blending<css::computed::ImageOrNone> {}.CanBlend(
        a, css::computed::ImageOrNone {css::keywords::None {}}));
      CHECK((Blending<css::computed::ImageOrNone> {}.Blend(a, b, BlendingContext {0}) == a));
      CHECK((Blending<css::computed::ImageOrNone> {}.Blend(a, b, BlendingContext {1}) == b));
      // Cross-fading needs both images loaded; until then, the destination image is used.
      CHECK((Blending<css::computed::ImageOrNone> {}.Blend(a, b, BlendingContext {0.25}) == b));
      CHECK((Blending<css::computed::ImageOrNone> {}.Blend(a, b, BlendingContext {0.75}) == b));
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style Gradient", "[Style][Values][Images]")
  {
    auto styleRed = Colour {SRGBA<uint8> {255, 0, 0}};
    auto styleBlue = Colour {SRGBA<uint8> {0, 0, 255}};

    SECTION("linear")
    {
      css::computed::LinearGradient linear {
        SRGBInterpolation(), css::computed::Vertical {css::keywords::Bottom {}},
        css::computed::GradientLinearColorStopList {{Stop(styleRed), Stop(styleBlue)}}};
      css::computed::Gradient gradient {
        css::FunctionNotation<css::ValueId::LinearGradient, css::computed::LinearGradient> {linear}};
      CHECK(StopsAreCacheable(gradient));
      CHECK(IsOpaque(gradient, Style));

      auto platform = CreatePlatformGradient(gradient, {100, 50}, Style);
      const auto &data = std::get<krys::LinearGradient>(platform->Get().Shape);
      CHECK(data.Point0 == PointF {0, 0});
      CHECK(data.Point1 == PointF {0, 50});
      REQUIRE(platform->Get().Stops.size() == 2);
      CHECK(platform->Get().Stops[0].Offset == 0);
      CHECK(platform->Get().Stops[0].Colour == ToGradientStop(0, styleRed).Colour);
      CHECK(platform->Get().Stops[1].Offset == 1);
      CHECK(platform->Get().Spread == GradientSpreadMethod::Pad);
    }

    SECTION("stop positions")
    {
      // Unpositioned stops are spread evenly between their neighbours, and stops never go backwards.
      css::computed::LinearGradient linear {
        SRGBInterpolation(), css::computed::Vertical {css::keywords::Bottom {}},
        css::computed::GradientLinearColorStopList {
          {Stop(styleRed), Stop(styleBlue), Stop(styleRed, 80.0f), Stop(styleBlue, 40.0f)}}};
      css::computed::Gradient gradient {
        css::FunctionNotation<css::ValueId::LinearGradient, css::computed::LinearGradient> {linear}};
      auto platform = CreatePlatformGradient(gradient, {100, 100}, Style);
      REQUIRE(platform->Get().Stops.size() == 4);
      CHECK(platform->Get().Stops[0].Offset == 0);
      CHECK(platform->Get().Stops[1].Offset == Approx(0.4));
      CHECK(platform->Get().Stops[2].Offset == Approx(0.8));
      CHECK(platform->Get().Stops[3].Offset == Approx(0.8));
    }

    SECTION("repeating")
    {
      css::computed::LinearGradient linear {
        SRGBInterpolation(), css::computed::Vertical {css::keywords::Bottom {}},
        css::computed::GradientLinearColorStopList {{Stop(styleRed, 0.0f), Stop(styleBlue, 50.0f)}}};
      css::computed::Gradient gradient {
        css::FunctionNotation<css::ValueId::RepeatingLinearGradient, css::computed::LinearGradient> {linear}};
      auto platform = CreatePlatformGradient(gradient, {100, 100}, Style);
      // The stops repeat to fill the gradient line.
      REQUIRE(platform->Get().Stops.size() > 2);
      CHECK(platform->Get().Stops.back().Offset >= 1);
    }

    SECTION("current colour")
    {
      css::computed::LinearGradient linear {
        SRGBInterpolation(), css::computed::Vertical {css::keywords::Bottom {}},
        css::computed::GradientLinearColorStopList {
          {css::computed::GradientLinearColorStop {
             Markable<css::computed::Color> {css::computed::Color {css::keywords::Currentcolor {}}},
             std::nullopt},
           Stop(styleBlue)}}};
      css::computed::Gradient gradient {
        css::FunctionNotation<css::ValueId::LinearGradient, css::computed::LinearGradient> {linear}};
      CHECK_FALSE(StopsAreCacheable(gradient));
      Style.SetColor(Colour {styleRed});
      auto platform = CreatePlatformGradient(gradient, {10, 10}, Style);
      CHECK(platform->Get().Stops[0].Colour == ToGradientStop(0, styleRed).Colour);
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style ImageOrientation", "[Style][Values][Images]")
  {
    CHECK(Convert<css::computed::ImageOrientation>(PropertyId::ImageOrientation, u8"none")
          == css::computed::ImageOrientation::None);
    CHECK(Convert<css::computed::ImageOrientation>(PropertyId::ImageOrientation, u8"from-image")
          == css::computed::ImageOrientation::FromImage);
    CHECK(Serialised(css::computed::ImageOrientation::FromImage) == "from-image");
    CHECK(ConvertToPlatform(css::computed::ImageOrientation::None)
          == img::ImageOrientation::Orientation::None);
    CHECK(ConvertToPlatform(css::computed::ImageOrientation::FromImage)
          == img::ImageOrientation::Orientation::FromImage);
  }

  TEST_CASE("Style images", "[Style][Values][Images]")
  {
    auto invalid = StyleInvalidImage::Create();
    CHECK(invalid->IsInvalidImage());
    // An invalid image is never equal, even to itself.
    CHECK_FALSE((*invalid == *invalid));
  }

  TEST_CASE("Style gradient images are kept per size while they're painted", "[Style][Values][Images]")
  {
    using namespace std::chrono_literals;
    ResolverFixture fixture {u8R"html(<!DOCTYPE html>
      <div id=fixed style="list-style-image: linear-gradient(red, blue)"></div>
      <div id=current style="color: green; list-style-image: linear-gradient(currentcolor, blue)"></div>)html"};
    fixture.Document->UpdateStyleIfNeeded();
    DisplayListRecorder context(SizeF(10, 10));
    auto imageFor = [&](DOMStringView id, SizeF size)
    {
      auto *renderer = fixture.ById(id).Renderer();
      REQUIRE(renderer);
      auto styleImage = renderer->Style().ListStyleImage().TryStyleImage();
      REQUIRE(styleImage);
      return styleImage->GetImage(renderer, size, context, false);
    };
    auto advance = [](MonotonicTime::duration delta)
    {
      auto &loop = html::EventLoop::Current();
      loop.Run(loop.Now() + delta);
    };

    auto first = imageFor(u8"fixed", SizeF(20, 10));
    CHECK(imageFor(u8"fixed", SizeF(20, 10)) == first);
    CHECK(imageFor(u8"fixed", SizeF(30, 10)) != first);

    // Each use keeps it for another three seconds.
    advance(2s);
    CHECK(imageFor(u8"fixed", SizeF(20, 10)) == first);
    advance(2s);
    CHECK(imageFor(u8"fixed", SizeF(20, 10)) == first);
    advance(3s);
    CHECK(imageFor(u8"fixed", SizeF(20, 10)) != first);

    // A stop that depends on the style isn't kept.
    CHECK(imageFor(u8"current", SizeF(20, 10)) != imageFor(u8"current", SizeF(20, 10)));
  }
}
