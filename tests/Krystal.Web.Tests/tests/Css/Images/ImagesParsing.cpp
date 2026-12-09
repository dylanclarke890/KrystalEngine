#include "Krystal.Web/Css/Images/ImagesParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Images/Specified/ImageOrNone.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ConsumeToText;
  using css::tests::ContextWithBaseUrl;
  using css::tests::ParseToText;

  namespace
  {
    template <AllowedImageType Allowed>
    constexpr auto ImageAllowing = [](TokenRange &tokens, PropertyParserState &state)
    {
      return ConsumeImage(tokens, state, Allowed);
    };
  }

  TEST_CASE("<image>: parsing linear-gradient", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(red, blue)") == "linear-gradient(red, blue)");
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(red)") == "linear-gradient(red)");
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(90deg, red, blue)")
          == "linear-gradient(90deg, red, blue)");
    CHECK(ParseToText<specified::Image>(u8"repeating-linear-gradient(45deg, red, blue 10px)")
          == "repeating-linear-gradient(45deg, red, blue 10px)");

    // The default direction is dropped; unitless zero is an angle here.
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(to bottom, red, blue)")
          == "linear-gradient(red, blue)");
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(180deg, red, blue)")
          == "linear-gradient(red, blue)");
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(0, red, blue)")
          == "linear-gradient(0deg, red, blue)");

    // Sides and corners, in either order.
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(to left, red, blue)")
          == "linear-gradient(to left, red, blue)");
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(to top right, red, blue)")
          == "linear-gradient(to right top, red, blue)");
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(to right top, red, blue)")
          == "linear-gradient(to right top, red, blue)");

    // Colour stops: hints, and two positions sharing a colour.
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(red 10%, 50%, blue)")
          == "linear-gradient(red 10%, 50%, blue)");
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(red 10% 20%, blue)")
          == "linear-gradient(red 10%, red 20%, blue)");

    CHECK(ParseToText<specified::Image>(u8"linear-gradient()") == "<null>");
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(10%, red)") == "<null>");
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(red, 10%)") == "<null>");
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(red, 10%, 20%, blue)") == "<null>");
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(90deg red, blue)") == "<null>");
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(to, red, blue)") == "<null>");
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(to left left, red, blue)") == "<null>");
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(red, blue,)") == "<null>");
  }

  TEST_CASE("<image>: parsing gradient colour interpolation", "[CSS][Properties][Consumers]")
  {
    // Legacy (8-bit sRGB) stops default to sRGB, others to OKLab; the default isn't serialised.
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(in srgb, red, blue)")
          == "linear-gradient(red, blue)");
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(in oklab, red, blue)")
          == "linear-gradient(in oklab, red, blue)");
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(lab(50 0 0), blue)")
          == "linear-gradient(lab(50 0 0), blue)");
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(in srgb, lab(50 0 0), blue)")
          == "linear-gradient(in srgb, lab(50 0 0), blue)");

    // The method may come before or after the direction.
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(90deg in hsl longer hue, red, blue)")
          == "linear-gradient(90deg in hsl longer hue, red, blue)");
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(in hsl longer hue 90deg, red, blue)")
          == "linear-gradient(90deg in hsl longer hue, red, blue)");

    CHECK(ParseToText<specified::Image>(u8"linear-gradient(in, red, blue)") == "<null>");
    CHECK(ParseToText<specified::Image>(u8"linear-gradient(in srgb 90deg in srgb, red, blue)") == "<null>");
  }

  TEST_CASE("<image>: parsing radial-gradient", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::Image>(u8"radial-gradient(red, blue)") == "radial-gradient(red, blue)");
    CHECK(ParseToText<specified::Image>(u8"radial-gradient(ellipse farthest-corner, red, blue)")
          == "radial-gradient(red, blue)");
    CHECK(ParseToText<specified::Image>(u8"radial-gradient(circle, red, blue)")
          == "radial-gradient(circle, red, blue)");
    CHECK(ParseToText<specified::Image>(u8"radial-gradient(closest-side, red, blue)")
          == "radial-gradient(closest-side, red, blue)");
    CHECK(ParseToText<specified::Image>(u8"radial-gradient(closest-side circle at left top, red, blue)")
          == "radial-gradient(circle closest-side at left top, red, blue)");
    CHECK(ParseToText<specified::Image>(u8"radial-gradient(at left top, red, blue)")
          == "radial-gradient(at left top, red, blue)");
    CHECK(ParseToText<specified::Image>(u8"repeating-radial-gradient(circle in srgb, red, blue)")
          == "repeating-radial-gradient(circle, red, blue)");

    // A single length is a circle; two length-percentages are an ellipse.
    CHECK(ParseToText<specified::Image>(u8"radial-gradient(10px, red, blue)")
          == "radial-gradient(10px, red, blue)");
    CHECK(ParseToText<specified::Image>(u8"radial-gradient(circle 10px, red, blue)")
          == "radial-gradient(10px, red, blue)");
    CHECK(ParseToText<specified::Image>(u8"radial-gradient(10px 20%, red, blue)")
          == "radial-gradient(10px 20%, red, blue)");
    CHECK(ParseToText<specified::Image>(u8"radial-gradient(ellipse 10px 20%, red, blue)")
          == "radial-gradient(10px 20%, red, blue)");

    CHECK(ParseToText<specified::Image>(u8"radial-gradient(circle 10px 20px, red, blue)") == "<null>");
    CHECK(ParseToText<specified::Image>(u8"radial-gradient(ellipse 10px, red, blue)") == "<null>");
    CHECK(ParseToText<specified::Image>(u8"radial-gradient(10%, red, blue)") == "<null>");
    CHECK(ParseToText<specified::Image>(u8"radial-gradient(-10px, red, blue)") == "<null>");
    CHECK(ParseToText<specified::Image>(u8"radial-gradient(circle circle, red, blue)") == "<null>");
    CHECK(ParseToText<specified::Image>(u8"radial-gradient(closest-side 10px, red, blue)") == "<null>");
    CHECK(ParseToText<specified::Image>(u8"radial-gradient(contain, red, blue)") == "<null>");
    CHECK(ParseToText<specified::Image>(u8"radial-gradient(at, red, blue)") == "<null>");
  }

  TEST_CASE("<image>: parsing conic-gradient", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::Image>(u8"conic-gradient(red, blue)") == "conic-gradient(red, blue)");
    CHECK(ParseToText<specified::Image>(u8"conic-gradient(from 90deg, red, blue)")
          == "conic-gradient(from 90deg, red, blue)");
    CHECK(ParseToText<specified::Image>(u8"conic-gradient(from 0, red, blue)")
          == "conic-gradient(red, blue)");
    CHECK(ParseToText<specified::Image>(u8"conic-gradient(from 90deg at left top in srgb, red, blue)")
          == "conic-gradient(from 90deg at left top, red, blue)");
    CHECK(ParseToText<specified::Image>(u8"repeating-conic-gradient(red 0, blue 50%)")
          == "repeating-conic-gradient(red 0deg, blue 50%)");

    CHECK(ParseToText<specified::Image>(u8"conic-gradient(red 10px, blue)") == "<null>");
    CHECK(ParseToText<specified::Image>(u8"conic-gradient(from, red, blue)") == "<null>");
    CHECK(ParseToText<specified::Image>(u8"conic-gradient(at left top from 90deg, red, blue)") == "<null>");
  }

  TEST_CASE("<image>: parsing url and image-set", "[CSS][Properties][Consumers]")
  {
    auto context = ContextWithBaseUrl();

    CHECK(ParseToText<specified::Image>(u8"url(a.png)", context) == "url(\"a.png\")");
    CHECK(ParseToText<specified::Image>(u8"\"a.png\"", context) == "<null>");
    CHECK(ParseToText<specified::Image>(u8"none", context) == "<null>");
    CHECK(ParseToText<specified::ImageOrNone>(u8"none", context) == "none");
    CHECK(ConsumeToText(u8"\"a.png\"", ImageAllowing<AllowedImageType::RawStringAsUrl>, context)
          == "url(\"a.png\")");

    CHECK(ParseToText<specified::Image>(u8"image-set(\"a.png\" 1x, url(b.png) 2x)", context)
          == "image-set(url(\"a.png\") 1x, url(\"b.png\") 2x)");
    CHECK(ParseToText<specified::Image>(u8"-webkit-image-set(url(a.png) 2dppx)", context) == "<null>");
    CHECK(ParseToText<specified::Image>(u8"image-set(url(a.png) type(\"image/png\") 2x)", context)
          == "image-set(url(\"a.png\") 2x type(\"image/png\"))");
    CHECK(ParseToText<specified::Image>(u8"image-set(linear-gradient(red, blue) 1x)", context)
          == "image-set(linear-gradient(red, blue) 1x)");

    CHECK(ParseToText<specified::Image>(u8"image-set(url(a.png) 1x 2x)", context) == "<null>");
    CHECK(ParseToText<specified::Image>(u8"image-set(url(a.png) type(\"a\") type(\"b\"))", context)
          == "<null>");
    CHECK(ParseToText<specified::Image>(u8"image-set(url(a.png) type(a))", context) == "<null>");
    CHECK(ParseToText<specified::Image>(u8"image-set(image-set(url(a.png)))", context) == "<null>");
    CHECK(ParseToText<specified::Image>(u8"image-set()", context) == "<null>");
  }

  TEST_CASE("<image>: parsing allowed types", "[CSS][Properties][Consumers]")
  {
    auto context = ContextWithBaseUrl();
    constexpr auto urlOnly = ImageAllowing<AllowedImageType::UrlFunction>;

    CHECK(ConsumeToText(u8"url(a.png)", urlOnly, context) == "url(\"a.png\")");
    CHECK(ConsumeToText(u8"linear-gradient(red, blue)", urlOnly, context) == "<null>");
    CHECK(ConsumeToText(u8"image-set(url(a.png))", urlOnly, context) == "<null>");
    CHECK(ConsumeToText(u8"url(a.png)", ImageAllowing<AllowedImageType::GeneratedImage>, context)
          == "<null>");
  }

  TEST_CASE("<image>: parsing generated images", "[CSS][Properties][Consumers]")
  {
    auto context = ContextWithBaseUrl();

    // Images or colours, each with an optional percentage, which serialises after it.
    CHECK(ParseToText<specified::Image>(u8"cross-fade(url(a.png), url(b.png))", context)
          == "cross-fade(url(\"a.png\"), url(\"b.png\"))");
    CHECK(ParseToText<specified::Image>(u8"cross-fade(25% url(a.png), url(b.png) 75%)", context)
          == "cross-fade(url(\"a.png\") 25%, url(\"b.png\") 75%)");
    CHECK(ParseToText<specified::Image>(u8"cross-fade(url(a.png), red 50%)", context)
          == "cross-fade(url(\"a.png\"), red 50%)");
    CHECK(ParseToText<specified::Image>(u8"cross-fade(url(a.png))", context) == "cross-fade(url(\"a.png\"))");
    // Not the legacy form, nor none, nor percentages beyond 100%.
    CHECK(ParseToText<specified::Image>(u8"cross-fade(url(a.png), url(b.png), 50%)", context) == "<null>");
    CHECK(ParseToText<specified::Image>(u8"cross-fade(none, url(b.png))", context) == "<null>");
    CHECK(ParseToText<specified::Image>(u8"cross-fade(url(a.png) 150%)", context) == "<null>");

    // The prefixed generators are gone.
    CHECK(ParseToText<specified::Image>(u8"-webkit-canvas(foo)", context) == "<null>");
    CHECK(ParseToText<specified::Image>(u8"-webkit-named-image(apple-pay-logo-black)", context) == "<null>");

    CHECK(ParseToText<specified::Image>(u8"filter(url(a.png), blur(2px))", context)
          == "filter(url(\"a.png\"), blur(2px))");
    // A string names an image; neither part is none.
    CHECK(ParseToText<specified::Image>(u8"filter(\"a.png\", sepia())", context)
          == "filter(url(\"a.png\"), sepia())");
    CHECK(ParseToText<specified::Image>(u8"filter(none, sepia())", context) == "<null>");
    CHECK(ParseToText<specified::Image>(u8"filter(url(a.png), none)", context) == "<null>");
    CHECK(ParseToText<specified::Image>(u8"filter(url(a.png))", context) == "<null>");

    // There's no CSS Painting API.
    CHECK(ParseToText<specified::Image>(u8"paint(foo)", context) == "<null>");
  }
}
