#include "Krystal.Colour/Colour.hpp"
#include "catch2/catch_test_macros.hpp"
#include "catch2/matchers/catch_matchers_floating_point.hpp"
#include "Krystal.Colour/ColourLuminance.hpp"

// Ported from WebKit's Tools/TestWebKitAPI/Tests/WebCore/ColorTests.cpp, plus regression tests.

namespace krys::tests
{
  using Catch::Matchers::WithinULP;

  namespace
  {
    void CheckRGBToHSL(const Colour &color, float hue, float saturation, float lightness)
    {
      auto hslaColor = color.ToColourTypeLossy<HSLA<float>>().Resolved();

      CHECK_THAT(hslaColor.Hue, WithinULP(hue, 4));
      CHECK_THAT(hslaColor.Saturation, WithinULP(saturation, 4));
      CHECK_THAT(hslaColor.Lightness, WithinULP(lightness, 4));

      CHECK_THAT(static_cast<float>(color.Lightness() * 100), WithinULP(hslaColor.Lightness, 4));

      auto roundTrippedColor = ConvertColour<SRGBA<uint8>>(hslaColor);
      CHECK(color == Colour {roundTrippedColor});
    }

    void CheckDisplayP3Components(const Colour &color)
    {
      auto [colorSpace, components] = color.ColourSpaceAndResolvedColourComponents();
      auto [r, g, b, alpha] = components;

      CHECK(colorSpace == ColourSpace::DisplayP3);
      CHECK_THAT(r, WithinULP(1.0f, 4));
      CHECK_THAT(g, WithinULP(0.5f, 4));
      CHECK_THAT(b, WithinULP(0.25f, 4));
      CHECK_THAT(alpha, WithinULP(1.0f, 4));
    }

    Colour MakeColor()
    {
      return Colour {DisplayP3<float> {1.0f, 0.5f, 0.25f, 1.0f}};
    }

    template <typename T>
    // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward): a self-move needs the reference.
    void SelfMove(T &a, T &&b)
    {
      a = krys::move(b);
    }
  }

  TEST_CASE("Colour: RGB to HSL", "[Colour]")
  {
    CheckRGBToHSL(Colour::white, 0, 0, 100);
    CheckRGBToHSL(Colour::black, 0, 0, 0);
    CheckRGBToHSL(Colour::red, 0, 100, 50);
    CheckRGBToHSL(Colour::green, 120, 100, 50);
    CheckRGBToHSL(Colour::blue, 240, 100, 50);
    CheckRGBToHSL(Colour::darkGray, 0, 0, 50.196083f);
    CheckRGBToHSL(Colour::gray, 0, 0, 62.745102f);
    CheckRGBToHSL(Colour::lightGray, 0, 0, 75.294121f);
  }

  TEST_CASE("Colour: validity", "[Colour]")
  {
    Colour invalidColor;
    CHECK_FALSE(invalidColor.IsValid());

    Colour otherInvalidColor = invalidColor;
    CHECK_FALSE(otherInvalidColor.IsValid());

    Colour validColor = Colour::red;
    CHECK(validColor.IsValid());

    Colour otherValidColor = validColor;
    CHECK(otherValidColor.IsValid());

    validColor = SRGBA<uint8> {1, 2, 3, 4};
    CHECK(validColor.IsValid());
    auto validColorComponents = validColor.ToColourTypeLossy<SRGBA<uint8>>().Resolved();
    CHECK(validColorComponents.Red == 1);
    CHECK(validColorComponents.Green == 2);
    CHECK(validColorComponents.Blue == 3);
    CHECK(validColorComponents.Alpha == 4);

    Colour yetAnotherValidColor(krys::move(validColor));
    CHECK(yetAnotherValidColor.IsValid());
    auto yetAnotherValidColorComponents = yetAnotherValidColor.ToColourTypeLossy<SRGBA<uint8>>().Resolved();
    CHECK(yetAnotherValidColorComponents.Red == 1);
    CHECK(yetAnotherValidColorComponents.Green == 2);
    CHECK(yetAnotherValidColorComponents.Blue == 3);
    CHECK(yetAnotherValidColorComponents.Alpha == 4);

    otherValidColor = krys::move(yetAnotherValidColor);
    CHECK(otherValidColor.IsValid());
    auto otherValidColorComponents = otherValidColor.ToColourTypeLossy<SRGBA<uint8>>().Resolved();
    CHECK(otherValidColorComponents.Red == 1);
    CHECK(otherValidColorComponents.Green == 2);
    CHECK(otherValidColorComponents.Blue == 3);
    CHECK(otherValidColorComponents.Alpha == 4);
  }

  TEST_CASE("Colour: luminance, lightened and darkened", "[Colour]")
  {
    CHECK_THAT(static_cast<float>(RelativeLuminance(Colour(Colour::black))), WithinULP(0.0f, 4));
    CHECK_THAT(static_cast<float>(RelativeLuminance(Colour(Colour::white))), WithinULP(1.0f, 4));

    auto cComponents = SRGBA<uint8> {85, 90, 160}.Resolved();
    CHECK_THAT(static_cast<float>(RelativeLuminance(Colour(cComponents))), WithinULP(0.11781455f, 4));

    CHECK(cComponents.Red == 85);
    CHECK(cComponents.Green == 90);
    CHECK(cComponents.Blue == 160);

    auto cLightened = Colour(cComponents).Lightened().ToColourTypeLossy<SRGBA<uint8>>().Resolved();
    CHECK_THAT(static_cast<float>(RelativeLuminance(Colour(cLightened))), WithinULP(0.291682f, 4));
    CHECK(cLightened.Red == 130);
    CHECK(cLightened.Green == 137);
    CHECK(cLightened.Blue == 244);

    auto cDarkened = Colour(cComponents).Darkened().ToColourTypeLossy<SRGBA<uint8>>().Resolved();
    CHECK_THAT(static_cast<float>(RelativeLuminance(Colour(cDarkened))), WithinULP(0.027006242f, 4));
    CHECK(cDarkened.Red == 40);
    CHECK(cDarkened.Green == 43);
    CHECK(cDarkened.Blue == 76);
  }

  TEST_CASE("Colour: construction, copy and assignment", "[Colour]")
  {
    Colour c1 {DisplayP3<float> {1.0f, 0.5f, 0.25f, 1.0f}};
    CheckDisplayP3Components(c1);

    const Colour &c2(c1);
    CheckDisplayP3Components(c2);

    Colour c3 = c1;
    CheckDisplayP3Components(c3);

    CheckDisplayP3Components(MakeColor());
  }

  TEST_CASE("Colour: equality", "[Colour]")
  {
    {
      Colour c1 {DisplayP3<float> {1.0f, 0.5f, 0.25f, 1.0f}};
      Colour c2 {DisplayP3<float> {1.0f, 0.5f, 0.25f, 1.0f}};
      CHECK(c1 == c2);
    }

    {
      Colour c1 {DisplayP3<float> {1.0f, 0.5f, 0.25f, 1.0f}};
      Colour c2 {SRGBA<float> {1.0f, 0.5f, 0.25f, 1.0f}};
      CHECK(c1 != c2);
    }

    auto componentBytes = SRGBA<uint8> {255, 128, 63, 127};
    Colour rgb1 {ConvertColour<SRGBA<float>>(componentBytes)};
    Colour rgb2 {componentBytes};
    CHECK(rgb1 != rgb2);
    CHECK(rgb2 != rgb1);
  }

  TEST_CASE("Colour: hash", "[Colour]")
  {
    auto hash = [](const Colour &color)
    {
      return FastHash<Colour> {}(color);
    };

    {
      Colour c1 {DisplayP3<float> {1.0f, 0.5f, 0.25f, 1.0f}};
      Colour c2 {DisplayP3<float> {1.0f, 0.5f, 0.25f, 1.0f}};
      CHECK(hash(c1) == hash(c2));
    }

    {
      Colour c1 {DisplayP3<float> {1.0f, 0.5f, 0.25f, 1.0f}};
      Colour c2 {SRGBA<float> {1.0f, 0.5f, 0.25f, 1.0f}};
      CHECK(hash(c1) != hash(c2));
    }

    auto componentBytes = SRGBA<uint8> {255, 128, 63, 127};
    Colour rgb1 {ConvertColour<SRGBA<float>>(componentBytes)};
    Colour rgb2 {componentBytes};
    CHECK(hash(rgb1) != hash(rgb2));
  }

  TEST_CASE("Colour: move construction", "[Colour]")
  {
    Colour c1 {DisplayP3<float> {1.0f, 0.5f, 0.25f, 1.0f}};
    Colour c2(krys::move(c1));

    // We should have moved the out of line color pointer into c2,
    // and set c1 to invalid so that it doesn't cause deletion.
    CHECK_FALSE(c1.IsValid()); // NOLINT(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
    CheckDisplayP3Components(c2);
  }

  TEST_CASE("Colour: move assignment", "[Colour]")
  {
    Colour c1 {DisplayP3<float> {1.0f, 0.5f, 0.25f, 1.0f}};
    Colour c2;
    c2 = krys::move(c1);

    CHECK(c2.IsValid());

    // We should have moved the out of line color pointer into c2,
    // and set c1 to invalid so that it doesn't cause deletion.
    CHECK_FALSE(c1.IsValid()); // NOLINT(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
    CheckDisplayP3Components(c2);

    // The API contract is that move invalidates. We should mark the source as invalid even if the
    // colors are the same.
    Colour c3 {DisplayP3<float> {1.0f, 0.5f, 0.25f, 1.0f}};
    CHECK(c2 == c3);
    c2 = krys::move(c3);
    CHECK_FALSE(c3.IsValid()); // NOLINT(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
    CHECK(c2.IsValid());
    CheckDisplayP3Components(c2);

    // Moving into itself works.
    SelfMove(c2, krys::move(c2));
    CHECK(c2.IsValid());
    CheckDisplayP3Components(c2);
    SelfMove(c1, krys::move(c1));
    CHECK_FALSE(c1.IsValid());
  }

  TEST_CASE("Colour: P3 conversion to sRGB", "[Colour]")
  {
    Colour p3Color {DisplayP3<float> {1.0f, 0.5f, 0.25f, 0.75f}};
    auto sRGBAColor = p3Color.ToColourTypeLossy<SRGBA<float>>().Resolved();
    CHECK_THAT(sRGBAColor.Red, WithinULP(1.0f, 4));
    CHECK_THAT(sRGBAColor.Green, WithinULP(0.46253288f, 4));
    CHECK_THAT(sRGBAColor.Blue, WithinULP(0.14912745f, 4));
    CHECK_THAT(sRGBAColor.Alpha, WithinULP(0.75f, 4));
  }

  TEST_CASE("Colour: P3 conversion to extended sRGB", "[Colour]")
  {
    Colour p3Color {DisplayP3<float> {1.0f, 0.5f, 0.25f, 0.75f}};
    auto sRGBAColor = p3Color.ToColourTypeLossy<ExtendedSRGBA<float>>().Resolved();
    CHECK_THAT(sRGBAColor.Red, WithinULP(1.0740442f, 4));
    CHECK_THAT(sRGBAColor.Green, WithinULP(0.46253282f, 4));
    CHECK_THAT(sRGBAColor.Blue, WithinULP(0.14912748f, 4));
    CHECK_THAT(sRGBAColor.Alpha, WithinULP(0.75f, 4));
  }

  TEST_CASE("Colour: linear sRGB conversion to sRGB", "[Colour]")
  {
    Colour linearSRGBAColor {LinearSRGBA<float> {1.0f, 0.5f, 0.25f, 0.75f}};
    auto sRGBAColor = linearSRGBAColor.ToColourTypeLossy<SRGBA<float>>().Resolved();
    CHECK_THAT(sRGBAColor.Red, WithinULP(1.0f, 4));
    CHECK_THAT(sRGBAColor.Green, WithinULP(0.735356927f, 4));
    CHECK_THAT(sRGBAColor.Blue, WithinULP(0.537098706f, 4));
    CHECK_THAT(sRGBAColor.Alpha, WithinULP(0.75f, 4));
  }

  TEST_CASE("Colour: ColourWithAlphaMultipliedBy", "[Colour]")
  {
    Colour color {SRGBA<float> {0.0f, 0.0f, 1.0f, 0.6f}};

    {
      Colour colorWithAlphaMultipliedBy = color.ColourWithAlphaMultipliedBy(1.0f);
      CHECK(color == colorWithAlphaMultipliedBy);
    }

    for (auto [multiplier, expectedAlpha] : {std::pair {0.5f, 0.3f}, std::pair {0.0f, 0.0f}})
    {
      Colour colorWithAlphaMultipliedBy = color.ColourWithAlphaMultipliedBy(multiplier);
      auto [colorSpace, components] = colorWithAlphaMultipliedBy.ColourSpaceAndResolvedColourComponents();
      CHECK(colorSpace == ColourSpace::SRGB);
      auto [r, g, b, a] = components;
      CHECK_THAT(r, WithinULP(0.0f, 4));
      CHECK_THAT(g, WithinULP(0.0f, 4));
      CHECK_THAT(b, WithinULP(1.0f, 4));
      CHECK_THAT(a, WithinULP(expectedAlpha, 4));
    }
  }

  TEST_CASE("Colour: alpha of inline colors", "[Colour]")
  {
    // Regression: ConvertByteAlphaTo<float> returned the byte unscaled and ConvertFloatAlphaTo<uint8>
    // divided by 255, so inline alphas were reported as 0-255 and ColourWithAlpha zeroed them.
    CHECK(Colour(Colour::red).AlphaAsFloat() == 1.0f);
    CHECK(Colour(Colour::red).AlphaByte() == 255);
    CHECK(Colour(SRGBA<uint8> {0, 0, 0, 51}).AlphaAsFloat() == 0.2f);

    auto halfRed = Colour(Colour::red).ColourWithAlpha(0.5f);
    CHECK(halfRed.TryGetAsSRGBABytes().has_value());
    CHECK(halfRed.AlphaByte() == 128);

    auto outOfLine = Colour(SRGBA<float> {1, 0, 0, 1}).ColourWithAlpha(0.25f);
    CHECK(outOfLine.AlphaAsFloat() == 0.25f);
    CHECK(outOfLine.AlphaByte() == 64);

    CHECK(Colour(SRGBA<float> {1, 0, 0, 1}).ColourWithAlpha(2.0f).AlphaAsFloat() == 1.0f);
    CHECK(Colour(Colour::red).OpaqueColour().IsOpaque());
    CHECK_FALSE(Colour(Colour::red).ColourWithAlpha(0.0f).IsVisible());
  }

  TEST_CASE("Colour: semantic flag", "[Colour]")
  {
    Colour inlineColor {Colour::red};
    Colour inlineSemantic = inlineColor.SemanticColour();
    CHECK(inlineSemantic.IsSemantic());
    CHECK(inlineSemantic != inlineColor);

    // Regression: the Semantic flag was subtracted arithmetically rather than masked out, so a semantic and a
    // non-semantic color never compared equal.
    CHECK(EqualIgnoringSemanticColour(inlineSemantic, inlineColor));
    CHECK(EqualIgnoringSemanticColour(inlineColor, inlineColor));
    CHECK_FALSE(EqualIgnoringSemanticColour(inlineColor,
                                            Colour {Colour::red, ColourFlag::UseColorFunctionSerialisation}));

    Colour outOfLine {SRGBA<float> {1, 0, 0, 1}};
    Colour outOfLineSemantic = outOfLine.SemanticColour();
    CHECK(outOfLineSemantic.IsSemantic());
    CHECK(outOfLineSemantic != outOfLine);
    CHECK(EqualIgnoringSemanticColour(outOfLineSemantic, outOfLine));
    CHECK(EqualIgnoringSemanticColour(outOfLine, outOfLine));
    CHECK(OutOfLineComponentsEqualIgnoringSemanticColour(outOfLineSemantic, outOfLine));
    CHECK_FALSE(EqualIgnoringSemanticColour(outOfLine, inlineColor));

    CHECK(outOfLineSemantic.ColourWithAlpha(0.5f).IsSemantic());
  }

  TEST_CASE("Colour: inline and out of line storage", "[Colour]")
  {
    Colour inlineColor {SRGBA<uint8> {1, 2, 3, 4}};
    CHECK(inlineColor.Space() == ColourSpace::SRGB);
    REQUIRE(inlineColor.TryGetAsPackedInline().has_value());
    CHECK(inlineColor.TryGetAsPackedInline()->Value == 0x01'02'03'04u);

    Colour outOfLine {Lab<float> {50, 10, 20, 1}};
    CHECK(outOfLine.Space() == ColourSpace::Lab);
    CHECK_FALSE(outOfLine.TryGetAsPackedInline().has_value());
    CHECK_FALSE(outOfLine.TryGetAsSRGBABytes().has_value());

    CHECK_FALSE(Colour(Maybe<SRGBA<uint8>> {}).IsValid());
    CHECK(Colour(Maybe<SRGBA<uint8>> {Colour::red}).IsValid());
    CHECK_FALSE(Colour(Maybe<Lab<float>> {}).IsValid());
    CHECK(Colour(Maybe<Lab<float>> {Lab<float> {}}).IsValid());
  }

  TEST_CASE("Colour: AnyComponentIsNone", "[Colour]")
  {
    constexpr auto none = std::numeric_limits<float>::quiet_NaN();

    CHECK_FALSE(Colour(Colour::red).AnyComponentIsNone());
    CHECK_FALSE(Colour(SRGBA<float> {1, 0, 0, 1}).AnyComponentIsNone());
    CHECK(Colour(SRGBA<float> {1, none, 0, 1}).AnyComponentIsNone());
    CHECK(Colour(OKLCHA<float> {0.5f, 0.1f, none, 1}).AnyComponentIsNone());
  }

  TEST_CASE("Colour: black and white", "[Colour]")
  {
    CHECK(IsBlack(Colour::black));
    CHECK_FALSE(IsBlack(Colour::white));
    CHECK(IsBlack(Colour {Lab<float> {0, 0, 0, 1}}));
    CHECK(IsBlack(Colour {HWBA<float> {0, 0, 100, 1}}));
    CHECK_FALSE(IsBlack(Colour {SRGBA<uint8> {0, 0, 0, 128}}));

    CHECK(IsWhite(Colour::white));
    CHECK_FALSE(IsWhite(Colour::black));
    CHECK(IsWhite(Colour {OKLab<float> {1, 0, 0, 1}}));
    CHECK(IsWhite(Colour {SRGBA<float> {1, 1, 1, 1}}));
  }

  TEST_CASE("Colour: InvertedColourWithAlpha", "[Colour]")
  {
    CHECK(Colour(Colour::red).InvertedColourWithAlpha(1.0f) == Colour {Colour::cyan});

    auto inverted = Colour(SRGBA<float> {1, 0.25f, 0, 1}).InvertedColourWithAlpha(0.5f);
    auto [r, g, b, a] = inverted.ToColourTypeLossy<SRGBA<float>>().Resolved();
    CHECK_THAT(r, WithinULP(0.0f, 4));
    CHECK_THAT(g, WithinULP(0.75f, 4));
    CHECK_THAT(b, WithinULP(1.0f, 4));
    CHECK_THAT(a, WithinULP(0.5f, 4));

    // Non-invertible types are inverted in sRGB.
    auto invertedLab = Colour(Lab<float> {100, 0, 0, 1}).InvertedColourWithAlpha(Maybe<float> {1.0f});
    CHECK(invertedLab.Space() == ColourSpace::SRGB);
    CHECK(Colour(Colour::red).InvertedColourWithAlpha(Maybe<float> {}) == Colour {Colour::red});
  }

  TEST_CASE("Colour: ToResolvedColourComponentsInColourSpace", "[Colour]")
  {
    auto [r, g, b, a] =
      Colour(Colour::white).ToResolvedColourComponentsInColourSpace(ColourSpace::LinearSRGB);
    CHECK_THAT(r, WithinULP(1.0f, 4));
    CHECK_THAT(g, WithinULP(1.0f, 4));
    CHECK_THAT(b, WithinULP(1.0f, 4));
    CHECK_THAT(a, WithinULP(1.0f, 4));

    constexpr auto none = std::numeric_limits<float>::quiet_NaN();
    auto [colorSpace, components] =
      Colour(SRGBA<float> {none, 0.5f, 0, none}).ColourSpaceAndResolvedColourComponents();
    CHECK(colorSpace == ColourSpace::SRGB);
    CHECK(components == ColourComponents<float, 4> {0.0f, 0.5f, 0.0f, 0.0f});
  }

  TEST_CASE("Colour: debug output", "[Colour]")
  {
    auto debug = Colour(SRGBA<float> {1, 0, 0, 0.5f}).DebugRGBA();
    CHECK(debug.Red == 255);
    CHECK(debug.Green == 0);
    CHECK(debug.Blue == 0);
    CHECK(debug.Alpha == 128);
  }
}
