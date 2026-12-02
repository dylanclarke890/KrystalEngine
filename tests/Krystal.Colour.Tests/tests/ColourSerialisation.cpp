#include "Krystal.Colour/ColourSerialisation.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Colour/ColourInterpolationMethod.hpp"
#include "Krystal.Core/Strings/TextStream.hpp"
#include <limits>

namespace krys::tests
{
  namespace
  {
    constexpr auto NoneComponent = std::numeric_limits<float>::quiet_NaN();
    constexpr auto infinity = std::numeric_limits<float>::infinity();
  }

  TEST_CASE("ColourSerialisation: sRGB bytes for CSS", "[Colour][Serialisation]")
  {
    CHECK(SerialisationForCss(Colour::red) == u8"rgb(255, 0, 0)");
    CHECK(SerialisationForCss(SRGBA<uint8> {1, 2, 3, 0}) == u8"rgba(1, 2, 3, 0)");
    CHECK(SerialisationForCss(SRGBA<uint8> {255, 0, 0, 128}) == u8"rgba(255, 0, 0, 0.5)");
    CHECK(SerialisationForCss(SRGBA<uint8> {255, 0, 0, 127}) == u8"rgba(255, 0, 0, 0.498)");
    CHECK(SerialisationForCss(SRGBA<uint8> {255, 0, 0, 64}) == u8"rgba(255, 0, 0, 0.25)");
    CHECK(SerialisationForCss(SRGBA<uint8> {255, 0, 0, 204}) == u8"rgba(255, 0, 0, 0.8)");
    CHECK(SerialisationForCss(SRGBA<uint8> {255, 0, 0, 1}) == u8"rgba(255, 0, 0, 0.004)");
    CHECK(SerialisationForCss(SRGBA<uint8> {255, 0, 0, 254}) == u8"rgba(255, 0, 0, 0.996)");
  }

  TEST_CASE("ColourSerialisation: sRGB alpha fractions round trip", "[Colour][Serialisation]")
  {
    // The shortest fraction that parses back to the same byte is chosen.
    for (uint32 alpha = 1; alpha < 255; ++alpha)
    {
      INFO(alpha);
      auto serialised = SerialisationForCss(SRGBA<uint8> {0, 0, 0, static_cast<uint8>(alpha)});
      auto start = serialised.rfind(u8", ") + 2;
      auto fraction =
        std::stod(std::string(serialised.begin() + static_cast<ptrdiff_t>(start), serialised.end() - 1));
      CHECK(std::lround(fraction * 255) == static_cast<long>(alpha));
    }
  }

  TEST_CASE("ColourSerialisation: sRGB bytes for HTML and render tree", "[Colour][Serialisation]")
  {
    CHECK(SerialisationForHtml(SRGBA<uint8> {255, 0, 171}) == u8"#ff00ab");
    CHECK(SerialisationForHtml(SRGBA<uint8> {255, 0, 171, 128}) == u8"rgba(255, 0, 171, 0.5)");

    CHECK(SerialisationForRenderTreeAsText(SRGBA<uint8> {255, 0, 171}) == u8"#FF00AB");
    CHECK(SerialisationForRenderTreeAsText(SRGBA<uint8> {255, 0, 171, 128}) == u8"#FF00AB80");
  }

  TEST_CASE("ColourSerialisation: a text stream writes colours as the render tree does",
            "[Colour][Serialisation]")
  {
    TextStream ts;
    ts << Colour(SRGBA<uint8> {255, 0, 16, 128}) << ' ' << Colour(DisplayP3<float> {1, 0, 0, 1});
    CHECK(ts.Release() == u8"#FF001080 color(display-p3 1 0 0)");
  }

  TEST_CASE("ColourSerialisation: invalid color", "[Colour][Serialisation]")
  {
    CHECK(SerialisationForCss(Colour {}) == u8"rgba(0, 0, 0, 0)");
  }

  TEST_CASE("ColourSerialisation: color() function", "[Colour][Serialisation]")
  {
    CHECK(SerialisationForCss(DisplayP3<float> {1, 0.5f, 0.25f, 1}) == u8"color(display-p3 1 0.5 0.25)");
    CHECK(SerialisationForCss(DisplayP3<float> {1, 0.5f, 0.25f, 0.5f})
          == u8"color(display-p3 1 0.5 0.25 / 0.5)");
    CHECK(SerialisationForCss(LinearSRGBA<float> {0.1f, 0.2f, 0.3f, 1})
          == u8"color(srgb-linear 0.1 0.2 0.3)");
    CHECK(SerialisationForCss(A98RGB<float> {0, 0, 0, 1}) == u8"color(a98-rgb 0 0 0)");
    CHECK(SerialisationForCss(ProPhotoRGB<float> {0, 0, 0, 1}) == u8"color(prophoto-rgb 0 0 0)");
    CHECK(SerialisationForCss(Rec2020<float> {0, 0, 0, 1}) == u8"color(rec2020 0 0 0)");
    CHECK(SerialisationForCss(LinearDisplayP3<float> {0, 0, 0, 1}) == u8"color(display-p3-linear 0 0 0)");
    CHECK(SerialisationForCss(XYZA<float, WhitePoint::D50> {0.1f, 0.2f, 0.3f, 1})
          == u8"color(xyz-d50 0.1 0.2 0.3)");
    CHECK(SerialisationForCss(XYZA<float, WhitePoint::D65> {0.1f, 0.2f, 0.3f, 1})
          == u8"color(xyz-d65 0.1 0.2 0.3)");

    // Extended types share their bounded counterpart's name.
    CHECK(SerialisationForCss(ExtendedSRGBA<float> {1.5f, -0.5f, 0, 1}) == u8"color(srgb 1.5 -0.5 0)");
    CHECK(SerialisationForCss(ExtendedDisplayP3<float> {0, 0, 0, 1}) == u8"color(display-p3 0 0 0)");

    // Missing and non-finite components.
    CHECK(SerialisationForCss(ExtendedSRGBA<float> {NoneComponent, 0, 0, NoneComponent})
          == u8"color(srgb none 0 0 / none)");
    CHECK(SerialisationForCss(ExtendedSRGBA<float> {infinity, -infinity, 0, 1})
          == u8"color(srgb calc(infinity) calc(-infinity) 0)");

    // These are used in every context.
    CHECK(SerialisationForHtml(DisplayP3<float> {1, 0, 0, 1}) == u8"color(display-p3 1 0 0)");
    CHECK(SerialisationForRenderTreeAsText(DisplayP3<float> {1, 0, 0, 1}) == u8"color(display-p3 1 0 0)");
  }

  TEST_CASE("ColourSerialisation: sRGB floats", "[Colour][Serialisation]")
  {
    CHECK(SerialisationForCss(SRGBA<float> {1, 0, 0, 1}) == u8"rgb(255, 0, 0)");
    CHECK(SerialisationForHtml(SRGBA<float> {1, 0, 0, 1}) == u8"#ff0000");
    CHECK(SerialisationForRenderTreeAsText(SRGBA<float> {1, 0, 0, 1}) == u8"rgb(255, 0, 0)");

    Colour colorFunction {SRGBA<float> {1, 0, 0, 1}, ColourFlag::UseColorFunctionSerialisation};
    CHECK(SerialisationForCss(colorFunction) == u8"color(srgb 1 0 0)");
    CHECK(SerialisationForHtml(colorFunction) == u8"color(srgb 1 0 0)");
    CHECK(SerialisationForRenderTreeAsText(colorFunction) == u8"color(srgb 1 0 0)");

    Colour bytesColorFunction {SRGBA<uint8> {255, 0, 0, 255}, ColourFlag::UseColorFunctionSerialisation};
    CHECK(SerialisationForCss(bytesColorFunction) == u8"color(srgb 1 0 0)");
  }

  TEST_CASE("ColourSerialisation: HSL and HWB", "[Colour][Serialisation]")
  {
    CHECK(SerialisationForCss(HSLA<float> {120, 100, 50, 1}) == u8"rgb(0, 255, 0)");
    CHECK(SerialisationForCss(HWBA<float> {240, 0, 0, 0.5f}) == u8"rgba(0, 0, 255, 0.5)");
    CHECK(SerialisationForHtml(HSLA<float> {0, 100, 50, 1}) == u8"#ff0000");
    CHECK(SerialisationForRenderTreeAsText(HSLA<float> {0, 100, 50, 1}) == u8"#FF0000");

    // With color() serialisation, missing components are carried forward into sRGB.
    Colour hsl {HSLA<float> {0, 0, 100, 1}, ColourFlag::UseColorFunctionSerialisation};
    CHECK(SerialisationForCss(hsl) == u8"color(srgb 1 1 1)");
  }

  TEST_CASE("ColourSerialisation: Lab-like and LCH-like", "[Colour][Serialisation]")
  {
    CHECK(SerialisationForCss(Lab<float> {50, 20, -30, 1}) == u8"lab(50 20 -30)");
    CHECK(SerialisationForCss(Lab<float> {50, 20, -30, 0.5f}) == u8"lab(50 20 -30 / 0.5)");
    CHECK(SerialisationForCss(OKLab<float> {0.5f, 0.25f, -0.125f, 1}) == u8"oklab(0.5 0.25 -0.125)");

    // (Hues are in [0, 360], normalised as they're parsed.)
    CHECK(SerialisationForCss(LCHA<float> {50, 30, 40, 1}) == u8"lch(50 30 40)");
    CHECK(SerialisationForCss(OKLCHA<float> {0.5f, 0.125f, 270, 1}) == u8"oklch(0.5 0.125 270)");
    CHECK(SerialisationForCss(OKLCHA<float> {0.5f, 0.125f, NoneComponent, 1}) == u8"oklch(0.5 0.125 none)");

    // HTML and the render tree use the CSS serialisation.
    CHECK(SerialisationForHtml(Lab<float> {50, 20, -30, 1}) == u8"lab(50 20 -30)");
    CHECK(SerialisationForRenderTreeAsText(LCHA<float> {50, 30, 40, 1}) == u8"lch(50 30 40)");
  }

  TEST_CASE("ColourSerialisation: color space names", "[Colour][Serialisation]")
  {
    CHECK(CssName(ColourSpace::SRGB) == u8"srgb");
    CHECK(CssName(ColourSpace::ExtendedSRGB) == u8"srgb");
    CHECK(CssName(ColourSpace::LinearSRGB) == u8"srgb-linear");
    CHECK(CssName(ColourSpace::ExtendedLinearSRGB) == u8"srgb-linear");
    CHECK(CssName(ColourSpace::DisplayP3) == u8"display-p3");
    CHECK(CssName(ColourSpace::LinearDisplayP3) == u8"display-p3-linear");
    CHECK(CssName(ColourSpace::A98RGB) == u8"a98-rgb");
    CHECK(CssName(ColourSpace::ProPhotoRGB) == u8"prophoto-rgb");
    CHECK(CssName(ColourSpace::Rec2020) == u8"rec2020");
    CHECK(CssName(ColourSpace::HSL) == u8"hsl");
    CHECK(CssName(ColourSpace::HWB) == u8"hwb");
    CHECK(CssName(ColourSpace::Lab) == u8"lab");
    CHECK(CssName(ColourSpace::LCH) == u8"lch");
    CHECK(CssName(ColourSpace::OKLab) == u8"oklab");
    CHECK(CssName(ColourSpace::OKLCH) == u8"oklch");
    CHECK(CssName(ColourSpace::XYZ_D50) == u8"xyz-d50");
    CHECK(CssName(ColourSpace::XYZ_D65) == u8"xyz-d65");
  }

  TEST_CASE("ColourInterpolationMethod: serialisation", "[Colour][Serialisation]")
  {
    CHECK(CssName(ColourInterpolationColourSpace::SRGBLinear) == u8"srgb-linear");
    CHECK(CssName(ColourInterpolationColourSpace::XYZD65) == u8"xyz-d65");

    auto serialise = [](const ColourInterpolationMethod &method)
    {
      return SerialisationForCss(method);
    };
    CHECK(serialise({ColourInterpolationMethod::OKLab {}, AlphaPremultiplication::Premultiplied})
          == u8"oklab");
    CHECK(serialise({ColourInterpolationMethod::HSL {}, AlphaPremultiplication::Premultiplied}) == u8"hsl");
    CHECK(serialise({ColourInterpolationMethod::HSL {HueInterpolationMethod::Longer},
                     AlphaPremultiplication::Premultiplied})
          == u8"hsl longer hue");
    CHECK(serialise({ColourInterpolationMethod::OKLCH {HueInterpolationMethod::Increasing},
                     AlphaPremultiplication::Unpremultiplied})
          == u8"oklch increasing hue");
    CHECK(serialise({ColourInterpolationMethod::LCH {HueInterpolationMethod::Decreasing},
                     AlphaPremultiplication::Premultiplied})
          == u8"lch decreasing hue");
    CHECK(serialise({ColourInterpolationMethod::DisplayP3Linear {}, AlphaPremultiplication::Premultiplied})
          == u8"display-p3-linear");
  }
}
